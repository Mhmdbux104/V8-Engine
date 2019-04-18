// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "include/libplatform/v8-tracing.h"

#include "src/base/atomicops.h"
#include "src/base/platform/mutex.h"
#include "src/base/platform/time.h"

#ifdef V8_USE_PERFETTO
#include "base/trace_event/common/trace_event_common.h"
#include "perfetto/trace/chrome/chrome_trace_event.pbzero.h"
#include "perfetto/trace/trace_packet.pbzero.h"
#include "perfetto/tracing/core/data_source_config.h"
#include "perfetto/tracing/core/trace_config.h"
#include "perfetto/tracing/core/trace_packet.h"
#include "perfetto/tracing/core/trace_writer.h"
#include "perfetto/tracing/core/tracing_service.h"
#include "src/libplatform/tracing/perfetto-json-consumer.h"
#include "src/libplatform/tracing/perfetto-producer.h"
#include "src/libplatform/tracing/perfetto-shared-memory.h"
#include "src/libplatform/tracing/perfetto-tasks.h"
#include "src/libplatform/tracing/perfetto-tracing-context.h"
#endif  // V8_USE_PERFETTO

namespace v8 {
namespace platform {
namespace tracing {

static const size_t kMaxCategoryGroups = 200;

// Parallel arrays g_category_groups and g_category_group_enabled are separate
// so that a pointer to a member of g_category_group_enabled can be easily
// converted to an index into g_category_groups. This allows macros to deal
// only with char enabled pointers from g_category_group_enabled, and we can
// convert internally to determine the category name from the char enabled
// pointer.
const char* g_category_groups[kMaxCategoryGroups] = {
    "toplevel",
    "tracing categories exhausted; must increase kMaxCategoryGroups",
    "__metadata"};

// The enabled flag is char instead of bool so that the API can be used from C.
unsigned char g_category_group_enabled[kMaxCategoryGroups] = {0};
// Indexes here have to match the g_category_groups array indexes above.
const int g_category_categories_exhausted = 1;
// Metadata category not used in V8.
// const int g_category_metadata = 2;
const int g_num_builtin_categories = 3;

// Skip default categories.
v8::base::AtomicWord g_category_index = g_num_builtin_categories;

TracingController::TracingController() = default;

TracingController::~TracingController() {
  StopTracing();

  {
    // Free memory for category group names allocated via strdup.
    base::MutexGuard lock(mutex_.get());
    for (size_t i = g_category_index - 1; i >= g_num_builtin_categories; --i) {
      const char* group = g_category_groups[i];
      g_category_groups[i] = nullptr;
      free(const_cast<char*>(group));
    }
    g_category_index = g_num_builtin_categories;
  }
}

void TracingController::Initialize(TraceBuffer* trace_buffer) {
  trace_buffer_.reset(trace_buffer);
  mutex_.reset(new base::Mutex());
}

int64_t TracingController::CurrentTimestampMicroseconds() {
  return base::TimeTicks::HighResolutionNow().ToInternalValue();
}

int64_t TracingController::CurrentCpuTimestampMicroseconds() {
  return base::ThreadTicks::Now().ToInternalValue();
}

namespace {

#ifdef V8_USE_PERFETTO
void AddArgsToTraceProto(
    ::perfetto::protos::pbzero::ChromeTraceEvent* event, int num_args,
    const char** arg_names, const uint8_t* arg_types,
    const uint64_t* arg_values,
    std::unique_ptr<v8::ConvertableToTraceFormat>* arg_convertables) {
  for (int i = 0; i < num_args; i++) {
    auto* arg = event->add_args();
    // TODO(petermarshall): Set name_index instead if need be.
    arg->set_name(arg_names[i]);

    TraceObject::ArgValue arg_value;
    arg_value.as_uint = arg_values[i];
    uint8_t type = arg_types[i];
    switch (type) {
      case TRACE_VALUE_TYPE_CONVERTABLE: {
        // TODO(petermarshall): Support AppendToProto for Convertables.
        std::string json_value;
        arg_convertables[i]->AppendAsTraceFormat(&json_value);
        arg->set_json_value(json_value.c_str());
        break;
      }
      case TRACE_VALUE_TYPE_BOOL:
        arg->set_bool_value(arg_value.as_bool);
        break;
      case TRACE_VALUE_TYPE_UINT:
        arg->set_uint_value(arg_value.as_uint);
        break;
      case TRACE_VALUE_TYPE_INT:
        arg->set_int_value(arg_value.as_int);
        break;
      case TRACE_VALUE_TYPE_DOUBLE:
        arg->set_double_value(arg_value.as_double);
        break;
      case TRACE_VALUE_TYPE_POINTER:
        arg->set_pointer_value(arg_value.as_uint);
        break;
      // TODO(petermarshall): Treat copy strings specially.
      case TRACE_VALUE_TYPE_COPY_STRING:
      case TRACE_VALUE_TYPE_STRING:
        arg->set_string_value(arg_value.as_string);
        break;
      default:
        UNREACHABLE();
    }
  }
}

void ConvertTempTraceRecordToTraceEvent(
    TempTraceRecord* trace_record,
    ::perfetto::protos::pbzero::ChromeTraceEvent* trace_event) {
  trace_event->set_name(trace_record->name);
  trace_event->set_timestamp(trace_record->timestamp);
  trace_event->set_phase(trace_record->phase);
  trace_event->set_thread_id(trace_record->thread_id);
  trace_event->set_duration(trace_record->duration);
  trace_event->set_thread_duration(trace_record->thread_duration);
  if (trace_record->scope) trace_event->set_scope(trace_record->scope);
  trace_event->set_id(trace_record->id);
  trace_event->set_flags(trace_record->flags);
  if (trace_record->category_enabled_flag) {
    const char* category_group_name = TracingController::GetCategoryGroupName(
        trace_record->category_enabled_flag);
    DCHECK_NOT_NULL(category_group_name);
    trace_event->set_category_group_name(category_group_name);
  }
  trace_event->set_process_id(trace_record->process_id);
  trace_event->set_thread_timestamp(trace_record->thread_timestamp);
  trace_event->set_bind_id(trace_record->bind_id);

  std::unique_ptr<v8::ConvertableToTraceFormat> convertables[kTraceMaxNumArgs];
  for (int i = 0; i < trace_record->num_args; i++) {
    if (trace_record->arg_types[i] == TRACE_VALUE_TYPE_CONVERTABLE) {
      convertables[i] = std::unique_ptr<v8::ConvertableToTraceFormat>(
          trace_record->arg_convertables[i]);
    }
  }

  // TODO(petermarshall): Who owns the arg_convertables at this point?
  AddArgsToTraceProto(trace_event, trace_record->num_args,
                      trace_record->arg_names, trace_record->arg_types,
                      trace_record->arg_values, convertables);
}

#endif  // V8_USE_PERFETTO

}  // namespace

uint64_t TracingController::AddTraceEvent(
    char phase, const uint8_t* category_enabled_flag, const char* name,
    const char* scope, uint64_t id, uint64_t bind_id, int num_args,
    const char** arg_names, const uint8_t* arg_types,
    const uint64_t* arg_values,
    std::unique_ptr<v8::ConvertableToTraceFormat>* arg_convertables,
    unsigned int flags) {
  int64_t now_us = CurrentTimestampMicroseconds();

  return AddTraceEventWithTimestamp(
      phase, category_enabled_flag, name, scope, id, bind_id, num_args,
      arg_names, arg_types, arg_values, arg_convertables, flags, now_us);
}

uint64_t TracingController::AddTraceEventWithTimestamp(
    char phase, const uint8_t* category_enabled_flag, const char* name,
    const char* scope, uint64_t id, uint64_t bind_id, int num_args,
    const char** arg_names, const uint8_t* arg_types,
    const uint64_t* arg_values,
    std::unique_ptr<v8::ConvertableToTraceFormat>* arg_convertables,
    unsigned int flags, int64_t timestamp) {
  int64_t cpu_now_us = CurrentCpuTimestampMicroseconds();
  uint64_t handle = 0;

#ifdef V8_USE_PERFETTO
  PerfettoTracingContext* ctx = PerfettoTracingContext::GetInstance();
  if (ctx->recording()) {
    if (phase != TRACE_EVENT_PHASE_COMPLETE) {
      auto* writer = ctx->GetOrCreateTLSWriter();
      // TODO(petermarshall): We shouldn't start one packet for each event.
      // We should try to bundle them together in one bundle.
      auto packet = writer->NewTracePacket();
      auto* trace_event_bundle = packet->set_chrome_events();
      auto* trace_event = trace_event_bundle->add_trace_events();

      trace_event->set_name(name);
      trace_event->set_timestamp(timestamp);
      // TODO(petermarshall): Deal with instant (X) vs B/E events. Need to
      // return a handle that can be used to edit the event in
      // UpdateTraceEventDuration().
      trace_event->set_phase(phase);
      trace_event->set_thread_id(base::OS::GetCurrentThreadId());
      trace_event->set_duration(0);
      trace_event->set_thread_duration(0);
      if (scope) trace_event->set_scope(scope);
      trace_event->set_id(id);
      trace_event->set_flags(flags);
      if (category_enabled_flag) {
        const char* category_group_name =
            GetCategoryGroupName(category_enabled_flag);
        DCHECK_NOT_NULL(category_group_name);
        trace_event->set_category_group_name(category_group_name);
      }
      trace_event->set_process_id(base::OS::GetCurrentProcessId());
      trace_event->set_thread_timestamp(cpu_now_us);
      trace_event->set_bind_id(bind_id);

      AddArgsToTraceProto(trace_event, num_args, arg_names, arg_types,
                          arg_values, arg_convertables);

      packet->Finalize();
    } else {
      // It is a Complete event. We need to create a TempTraceRecord. For a
      // handle we just use the index into the unfinished event stack.

      // 'Complete'/'X' events expect a handle to be returned that can be used
      // with UpdateTraceEventDuration() to set their duration when they finish.
      // This isn't directly compatible with Perfetto so we need to maintain a
      // thread-local stack of unfinished Complete events.
      TempTraceRecord* temp_trace_object =
          ctx->NewUnfinishedCompleteEvent(&handle);
      printf("create a temp record: %s, handle: %zu\n", name, handle);
      CHECK_NOT_NULL(temp_trace_object);

      temp_trace_object->name = name;
      temp_trace_object->timestamp = timestamp;
      temp_trace_object->phase = phase;
      temp_trace_object->thread_id = base::OS::GetCurrentThreadId();
      temp_trace_object->duration = 0;
      temp_trace_object->thread_duration = 0;
      temp_trace_object->scope = scope;
      temp_trace_object->id = id;
      temp_trace_object->flags = flags;
      temp_trace_object->category_enabled_flag = category_enabled_flag;
      temp_trace_object->process_id = base::OS::GetCurrentProcessId();
      temp_trace_object->thread_timestamp = cpu_now_us;
      temp_trace_object->bind_id = bind_id;
      temp_trace_object->num_args = num_args;
      for (int i = 0; i < num_args; i++) {
        temp_trace_object->arg_names[i] = arg_names[i];
        temp_trace_object->arg_types[i] = arg_types[i];
        temp_trace_object->arg_values[i] = arg_values[i];
        if (arg_types[i] == TRACE_VALUE_TYPE_CONVERTABLE) {
          temp_trace_object->arg_convertables[i] =
              arg_convertables[i].release();
        }
      }
    }
  }
#else

  if (recording_.load(std::memory_order_acquire)) {
    TraceObject* trace_object = trace_buffer_->AddTraceEvent(&handle);
    if (trace_object) {
      {
        base::MutexGuard lock(mutex_.get());
        trace_object->Initialize(phase, category_enabled_flag, name, scope, id,
                                 bind_id, num_args, arg_names, arg_types,
                                 arg_values, arg_convertables, flags, timestamp,
                                 cpu_now_us);
      }
    }
  }
#endif  // V8_USE_PERFETTO
  return handle;
}

void TracingController::UpdateTraceEventDuration(
    const uint8_t* category_enabled_flag, const char* name, uint64_t handle) {
  int64_t now_us = CurrentTimestampMicroseconds();
  int64_t cpu_now_us = CurrentCpuTimestampMicroseconds();
  printf("UpdateTraceEventDuration!!\n");

#ifdef V8_USE_PERFETTO
  // TODO(petermarshall): Should we still record the end of unfinished events
  // when tracing has stopped?
  PerfettoTracingContext* ctx = PerfettoTracingContext::GetInstance();

  if (!ctx->recording()) {
    printf("UpdateTraceEventDuration (recording stopped!) handle: %zu for %s\n",
           handle, name);
    return;
  }

  // TODO(petermarshall): We shouldn't start one packet for each event. We
  // should try to bundle them together in one bundle.
  auto* writer = ctx->GetOrCreateTLSWriter();

  auto packet = writer->NewTracePacket();
  auto* trace_event_bundle = packet->set_chrome_events();
  auto* trace_event = trace_event_bundle->add_trace_events();

  TempTraceRecord* temp_trace_record = ctx->GetAndRemoveEventByHandle(handle);
  temp_trace_record->UpdateDuration(now_us, cpu_now_us);
  ConvertTempTraceRecordToTraceEvent(temp_trace_record, trace_event);
  printf("UpdateTraceEventDuration handle: %zu for %s\n", handle, name);
  packet->Finalize();
#endif  // V8_USE_PERFETTO

  TraceObject* trace_object = trace_buffer_->GetEventByHandle(handle);
  if (!trace_object) return;
  trace_object->UpdateDuration(now_us, cpu_now_us);
}

const char* TracingController::GetCategoryGroupName(
    const uint8_t* category_group_enabled) {
  // Calculate the index of the category group by finding
  // category_group_enabled in g_category_group_enabled array.
  uintptr_t category_begin =
      reinterpret_cast<uintptr_t>(g_category_group_enabled);
  uintptr_t category_ptr = reinterpret_cast<uintptr_t>(category_group_enabled);
  // Check for out of bounds category pointers.
  DCHECK(category_ptr >= category_begin &&
         category_ptr < reinterpret_cast<uintptr_t>(g_category_group_enabled +
                                                    kMaxCategoryGroups));
  uintptr_t category_index =
      (category_ptr - category_begin) / sizeof(g_category_group_enabled[0]);
  return g_category_groups[category_index];
}

void TracingController::StartTracing(TraceConfig* trace_config) {
#ifdef V8_USE_PERFETTO
  PerfettoTracingContext* ctx = PerfettoTracingContext::GetInstance();
  ctx->task_runner()->PostTask([ctx] {
    std::unique_ptr<::perfetto::SharedMemory::Factory> shmem_factory =
        base::make_unique<PerfettoSharedMemoryFactory>();
    ctx->SetUp(::perfetto::TracingService::CreateInstance(
                   std::move(shmem_factory), ctx->task_runner()),
               base::make_unique<PerfettoProducer>(),
               base::make_unique<PerfettoJSONConsumer>(ctx->trace_file()));

    ctx->producer()->set_service_endpoint(ctx->service()->ConnectProducer(
        ctx->producer(), 0, "v8.perfetto-producer", 0, true));
  });

  ctx->task_runner()->PostTask([ctx] {
    // Same here.
    ctx->consumer()->set_service_endpoint(
        ctx->service()->ConnectConsumer(ctx->consumer(), 0));
  });

  // We need to wait for the OnConnected() callbacks of the producer and
  // consumer to be called.
  ctx->task_runner()->PostTask([ctx] {
    ::perfetto::TraceConfig trace_config;

    trace_config.add_buffers()->set_size_kb(4096);
    auto* ds_config = trace_config.add_data_sources()->mutable_config();
    ds_config->set_name("v8.trace_events");

    // TODO(petermarshall): Set all the params from |trace_config|.
    ::perfetto::base::ScopedFile fd(
        open("v8_trace.proto", O_RDWR | O_CREAT | O_TRUNC, 0644));
    ctx->consumer()->service_endpoint()->EnableTracing(trace_config,
                                                       std::move(fd));
  });

  // TODO(petermarshall): Should we block here?
  while (!ctx->recording()) {
  }
#endif  // V8_USE_PERFETTO

  trace_config_.reset(trace_config);
  std::unordered_set<v8::TracingController::TraceStateObserver*> observers_copy;
  {
    base::MutexGuard lock(mutex_.get());
    recording_.store(true, std::memory_order_release);
    UpdateCategoryGroupEnabledFlags();
    observers_copy = observers_;
  }
  for (auto o : observers_copy) {
    o->OnTraceEnabled();
  }
}

void TracingController::StopTracing() {
  bool expected = true;
  if (!recording_.compare_exchange_strong(expected, false)) {
    return;
  }
  DCHECK(trace_buffer_);
  UpdateCategoryGroupEnabledFlags();
  std::unordered_set<v8::TracingController::TraceStateObserver*> observers_copy;
  {
    base::MutexGuard lock(mutex_.get());
    observers_copy = observers_;
  }
  for (auto o : observers_copy) {
    o->OnTraceDisabled();
  }

#ifdef V8_USE_PERFETTO
  PerfettoTracingContext::GetInstance()->TearDown();
#endif  // V8_USE_PERFETTO

  {
    base::MutexGuard lock(mutex_.get());
    trace_buffer_->Flush();
  }
}

void TracingController::UpdateCategoryGroupEnabledFlag(size_t category_index) {
  unsigned char enabled_flag = 0;
  const char* category_group = g_category_groups[category_index];
  if (recording_.load(std::memory_order_acquire) &&
      trace_config_->IsCategoryGroupEnabled(category_group)) {
    enabled_flag |= ENABLED_FOR_RECORDING;
  }

  // TODO(fmeawad): EventCallback and ETW modes are not yet supported in V8.
  // TODO(primiano): this is a temporary workaround for catapult:#2341,
  // to guarantee that metadata events are always added even if the category
  // filter is "-*". See crbug.com/618054 for more details and long-term fix.
  if (recording_.load(std::memory_order_acquire) &&
      !strcmp(category_group, "__metadata")) {
    enabled_flag |= ENABLED_FOR_RECORDING;
  }

  base::Relaxed_Store(reinterpret_cast<base::Atomic8*>(
                          g_category_group_enabled + category_index),
                      enabled_flag);
}

void TracingController::UpdateCategoryGroupEnabledFlags() {
  size_t category_index = base::Acquire_Load(&g_category_index);
  for (size_t i = 0; i < category_index; i++) UpdateCategoryGroupEnabledFlag(i);
}

const uint8_t* TracingController::GetCategoryGroupEnabled(
    const char* category_group) {
  // Check that category group does not contain double quote
  DCHECK(!strchr(category_group, '"'));

  // The g_category_groups is append only, avoid using a lock for the fast path.
  size_t category_index = base::Acquire_Load(&g_category_index);

  // Search for pre-existing category group.
  for (size_t i = 0; i < category_index; ++i) {
    if (strcmp(g_category_groups[i], category_group) == 0) {
      return &g_category_group_enabled[i];
    }
  }

  // Slow path. Grab the lock.
  base::MutexGuard lock(mutex_.get());

  // Check the list again with lock in hand.
  unsigned char* category_group_enabled = nullptr;
  category_index = base::Acquire_Load(&g_category_index);
  for (size_t i = 0; i < category_index; ++i) {
    if (strcmp(g_category_groups[i], category_group) == 0) {
      return &g_category_group_enabled[i];
    }
  }

  // Create a new category group.
  // Check that there is a slot for the new category_group.
  DCHECK(category_index < kMaxCategoryGroups);
  if (category_index < kMaxCategoryGroups) {
    // Don't hold on to the category_group pointer, so that we can create
    // category groups with strings not known at compile time (this is
    // required by SetWatchEvent).
    const char* new_group = strdup(category_group);
    g_category_groups[category_index] = new_group;
    DCHECK(!g_category_group_enabled[category_index]);
    // Note that if both included and excluded patterns in the
    // TraceConfig are empty, we exclude nothing,
    // thereby enabling this category group.
    UpdateCategoryGroupEnabledFlag(category_index);
    category_group_enabled = &g_category_group_enabled[category_index];
    // Update the max index now.
    base::Release_Store(&g_category_index, category_index + 1);
  } else {
    category_group_enabled =
        &g_category_group_enabled[g_category_categories_exhausted];
  }
  return category_group_enabled;
}

void TracingController::AddTraceStateObserver(
    v8::TracingController::TraceStateObserver* observer) {
  {
    base::MutexGuard lock(mutex_.get());
    observers_.insert(observer);
    if (!recording_.load(std::memory_order_acquire)) return;
  }
  // Fire the observer if recording is already in progress.
  observer->OnTraceEnabled();
}

void TracingController::RemoveTraceStateObserver(
    v8::TracingController::TraceStateObserver* observer) {
  base::MutexGuard lock(mutex_.get());
  DCHECK(observers_.find(observer) != observers_.end());
  observers_.erase(observer);
}

}  // namespace tracing
}  // namespace platform
}  // namespace v8
