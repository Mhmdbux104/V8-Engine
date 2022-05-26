// Copyright 2010 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/diagnostics/system-jit-win.h"

#include <atomic>

#include "include/v8-callbacks.h"
#include "include/v8-isolate.h"
#include "include/v8-local-handle.h"
#include "include/v8-primitive.h"
#include "include/v8-script.h"
#include "src/api/api-inl.h"
#include "src/base/lazy-instance.h"
#include "src/base/logging.h"
#include "src/base/platform/platform.h"
#include "src/diagnostics/system-jit-metadata-win.h"
#include "src/libplatform/tracing/recorder.h"
#include "src/objects/shared-function-info.h"
#include "src/tasks/cancelable-task.h"
#include "src/tasks/task-utils.h"

#if !defined(V8_ENABLE_SYSTEM_INSTRUMENTATION)
#error "This file is only compiled if v8_enable_system_instrumentation"
#endif

#if defined(__clang__)
#pragma clang diagnostic ignored "-Wc++98-compat-extra-semi"
#endif

namespace v8 {
namespace internal {
namespace ETWJITInterface {

TRACELOGGING_DECLARE_PROVIDER(g_v8Provider);

TRACELOGGING_DEFINE_PROVIDER(g_v8Provider, "V8.js", (V8_ETW_GUID));

struct IsolateData {
  CancelableTaskManager::Id enum_existing_task_id_ =
      CancelableTaskManager::kInvalidTaskId;
  std::unordered_set<int> loaded_script_ids_;
};
using IsolateMapType = std::unordered_map<Isolate*, IsolateData>;
static base::LazyInstance<IsolateMapType>::type isolate_map =
    LAZY_INSTANCE_INITIALIZER;
static base::LazyMutex isolates_mutex = LAZY_MUTEX_INITIALIZER;

std::atomic<bool> is_etw_enabled = false;

// TODO(v8/11911): UnboundScript::GetLineNumber should be replaced
SharedFunctionInfo GetSharedFunctionInfo(const JitCodeEvent* event) {
  return event->script.IsEmpty() ? SharedFunctionInfo()
                                 : *Utils::OpenHandle(*event->script);
}

int GetScriptLineNumber(const JitCodeEvent* event) {
  auto sfi = GetSharedFunctionInfo(event);
  return sfi.is_null()
             ? -1  // invalid sentinel number
             : Script::cast(sfi.script()).GetLineNumber(sfi.StartPosition()) +
                   1;
}

int GetScriptColumnNumber(const JitCodeEvent* event) {
  auto sfi = GetSharedFunctionInfo(event);
  return sfi.is_null()
             ? -1  // invalid sentinel number
             : Script::cast(sfi.script()).GetColumnNumber(sfi.StartPosition()) +
                   1;
}

void MaybeSetHandlerNow(Isolate* isolate) {
  CancelableTaskManager::Id task_id = CancelableTaskManager::kInvalidTaskId;
  {
    base::MutexGuard guard(isolates_mutex.Pointer());
    auto it = isolate_map.Pointer()->find(isolate);
    if (it != isolate_map.Pointer()->end()) {
      task_id = it->second.enum_existing_task_id_;
      it->second.enum_existing_task_id_ = CancelableTaskManager::kInvalidTaskId;
    }
  }
  if (task_id != CancelableTaskManager::kInvalidTaskId &&
      isolate->cancelable_task_manager()->TryAbort(task_id) ==
          TryAbortResult::kTaskAborted) {
    auto v8_isolate = reinterpret_cast<v8::Isolate*>(isolate);
    v8_isolate->SetJitCodeEventHandler(kJitCodeEventEnumExisting,
                                       is_etw_enabled ? EventHandler : nullptr);
  }
}

void UpdateETWEnabled(bool enabled) {
  if (enabled == is_etw_enabled) return;
  is_etw_enabled = enabled;

  base::MutexGuard guard(isolates_mutex.Pointer());
  std::for_each(
      isolate_map.Pointer()->begin(), isolate_map.Pointer()->end(),
      [enabled](auto& pair) {
        auto isolate = pair.first;
        auto& isolate_data = pair.second;
        auto v8_isolate = reinterpret_cast<v8::Isolate*>(isolate);
        auto taskrunner =
            V8::GetCurrentPlatform()->GetForegroundTaskRunner(v8_isolate);
        if (isolate_data.enum_existing_task_id_ !=
            CancelableTaskManager::kInvalidTaskId)
          isolate->cancelable_task_manager()->TryAbort(
              isolate_data.enum_existing_task_id_);
        auto task = MakeCancelableTask(isolate, [v8_isolate, enabled] {
          v8_isolate->SetJitCodeEventHandler(kJitCodeEventEnumExisting,
                                             enabled ? EventHandler : nullptr);
        });
        isolate_data.enum_existing_task_id_ = task->id();
        taskrunner->PostTask(std::move(task));
      });
  if (!enabled) isolate_map.Pointer()->clear();
}

// This callback is invoked by Windows every time the ETW tracing status is
// changed for this application. As such, V8 needs to track its value for
// knowing if the event requires us to emit JIT runtime events.
void WINAPI ETWEnableCallback(LPCGUID /* source_id */, ULONG is_enabled,
                              UCHAR level, ULONGLONG match_any_keyword,
                              ULONGLONG match_all_keyword,
                              PEVENT_FILTER_DESCRIPTOR /* filter_data */,
                              PVOID /* callback_context */) {
  bool is_etw_enabled_now =
      is_enabled && level >= kTraceLevel &&
      (match_any_keyword & kJScriptRuntimeKeyword) &&
      ((match_all_keyword & kJScriptRuntimeKeyword) == match_all_keyword);

  UpdateETWEnabled(is_etw_enabled_now);
}

void Register() {
  DCHECK(!TraceLoggingProviderEnabled(g_v8Provider, 0, 0));
  TraceLoggingRegisterEx(g_v8Provider, ETWEnableCallback, nullptr);
}

void Unregister() {
  if (g_v8Provider) {
    TraceLoggingUnregister(g_v8Provider);
  }
  UpdateETWEnabled(false);
}

void AddIsolate(Isolate* isolate) {
  base::MutexGuard guard(isolates_mutex.Pointer());
  isolate_map.Pointer()->emplace(isolate, IsolateData());
}

void RemoveIsolate(Isolate* isolate) {
  base::MutexGuard guard(isolates_mutex.Pointer());
  auto task_id = isolate_map.Pointer()->at(isolate).enum_existing_task_id_;
  if (task_id != CancelableTaskManager::kInvalidTaskId)
    isolate->cancelable_task_manager()->TryAbort(task_id);
  isolate_map.Pointer()->erase(isolate);
}

void EventHandler(const JitCodeEvent* event) {
  if (!is_etw_enabled) return;
  if (event->code_type != v8::JitCodeEvent::CodeType::JIT_CODE) return;
  if (event->type != v8::JitCodeEvent::EventType::CODE_ADDED) return;

  int name_len = static_cast<int>(event->name.len);
  // Note: event->name.str is not null terminated.
  std::wstring method_name(name_len + 1, '\0');
  MultiByteToWideChar(
      CP_UTF8, 0, event->name.str, name_len,
      // Const cast needed as building with C++14 (not const in >= C++17)
      const_cast<LPWSTR>(method_name.data()),
      static_cast<int>(method_name.size()));

  v8::Isolate* script_context = event->isolate;
  v8::Local<v8::UnboundScript> script = event->script;
  int script_id = 0;
  if (!script.IsEmpty()) {
    // if the first time seeing this source file, log the SourceLoad event
    script_id = script->GetId();

    bool source_load_pending = false;
    {
      base::MutexGuard guard(isolates_mutex.Pointer());
      auto isolate = reinterpret_cast<Isolate*>(script_context);
      auto& loaded_scripts_ids =
          isolate_map.Pointer()->at(isolate).loaded_script_ids_;
      if (loaded_scripts_ids.find(script_id) == loaded_scripts_ids.end()) {
        loaded_scripts_ids.insert(script_id);
        source_load_pending = true;
      }
    }

    if (source_load_pending) {
      v8::Local<v8::Value> script_name = script->GetScriptName();
      std::wstring wstr_name(0, L'\0');
      if (script_name->IsString()) {
        auto v8str_name = script_name.As<v8::String>();
        wstr_name.resize(v8str_name->Length());
        // On Windows wchar_t == uint16_t. const_Cast needed for C++14.
        uint16_t* wstr_data = const_cast<uint16_t*>(
            reinterpret_cast<const uint16_t*>(wstr_name.data()));
        v8str_name->Write(event->isolate, wstr_data);
      }

      constexpr static auto source_load_event_meta =
          EventMetadata(kSourceLoadEventID, kJScriptRuntimeKeyword);
      constexpr static auto source_load_event_fields = EventFields(
          "SourceLoad", Field("SourceID", TlgInUINT64),
          Field("ScriptContextID", TlgInPOINTER),
          Field("SourceFlags", TlgInUINT32), Field("Url", TlgInUNICODESTRING));
      LogEventData(g_v8Provider, &source_load_event_meta,
                   &source_load_event_fields, (uint64_t)script_id,
                   script_context,
                   (uint32_t)0,  // SourceFlags
                   wstr_name);
    }
  }

  constexpr static auto method_load_event_meta =
      EventMetadata(kMethodLoadEventID, kJScriptRuntimeKeyword);
  constexpr static auto method_load_event_fields = EventFields(
      "MethodLoad", Field("ScriptContextID", TlgInPOINTER),
      Field("MethodStartAddress", TlgInPOINTER),
      Field("MethodSize", TlgInUINT64), Field("MethodID", TlgInUINT32),
      Field("MethodFlags", TlgInUINT16),
      Field("MethodAddressRangeID", TlgInUINT16),
      Field("SourceID", TlgInUINT64), Field("Line", TlgInUINT32),
      Field("Column", TlgInUINT32), Field("MethodName", TlgInUNICODESTRING));

  LogEventData(g_v8Provider, &method_load_event_meta, &method_load_event_fields,
               script_context, event->code_start, (uint64_t)event->code_len,
               (uint32_t)0,  // MethodId
               (uint16_t)0,  // MethodFlags
               (uint16_t)0,  // MethodAddressRangeId
               (uint64_t)script_id, (uint32_t)GetScriptLineNumber(event),
               (uint32_t)GetScriptColumnNumber(event), method_name);
}

}  // namespace ETWJITInterface
}  // namespace internal
}  // namespace v8
