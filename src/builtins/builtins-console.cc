// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils.h"
#include "src/builtins/builtins.h"

#include "src/debug/interface-types.h"
#include "src/objects-inl.h"

namespace v8 {
namespace internal {

// -----------------------------------------------------------------------------
// Console

#define CONSOLE_METHOD_LIST(V)      \
  V(Debug, debug)                   \
  V(Error, error)                   \
  V(Info, info)                     \
  V(Log, log)                       \
  V(Warn, warn)                     \
  V(Dir, dir)                       \
  V(DirXml, dirXml)                 \
  V(Table, table)                   \
  V(Trace, trace)                   \
  V(Group, group)                   \
  V(GroupCollapsed, groupCollapsed) \
  V(GroupEnd, groupEnd)             \
  V(Clear, clear)                   \
  V(Count, count)                   \
  V(Assert, assert)                 \
  V(MarkTimeline, markTimeline)     \
  V(Profile, profile)               \
  V(ProfileEnd, profileEnd)         \
  V(Timeline, timeline)             \
  V(TimelineEnd, timelineEnd)       \
  V(Time, time)                     \
  V(TimeEnd, timeEnd)               \
  V(TimeStamp, timeStamp)

#define CONSOLE_BUILTIN_IMPLEMENTATION(call, name)                             \
  BUILTIN(Console##call) {                                                     \
    HandleScope scope(isolate);                                                \
    if (isolate->console_delegate()) {                                         \
      debug::ConsoleCallArguments wrapper(args);                               \
      Handle<Object> logger_id_obj = JSObject::GetDataProperty(                \
          args.target(), isolate->factory()->console_logger_id_symbol());      \
      int logger_id = logger_id_obj->IsSmi()                                   \
                          ? Handle<Smi>::cast(logger_id_obj)->value()          \
                          : 0;                                                 \
      Handle<Object> logger_name_obj = JSObject::GetDataProperty(              \
          args.target(), isolate->factory()->console_logger_name_symbol());    \
      Handle<String> logger_name =                                             \
          logger_name_obj->IsString()                                          \
              ? Handle<String>::cast(logger_name_obj)                          \
              : isolate->factory()->anonymous_string();                        \
      isolate->console_delegate()->call(                                       \
          wrapper, v8::debug::Logger(logger_id, Utils::ToLocal(logger_name))); \
      CHECK(!isolate->has_pending_exception());                                \
      CHECK(!isolate->has_scheduled_exception());                              \
    }                                                                          \
    return isolate->heap()->undefined_value();                                 \
  }
CONSOLE_METHOD_LIST(CONSOLE_BUILTIN_IMPLEMENTATION)
#undef CONSOLE_BUILTIN_IMPLEMENTATION

namespace {
void InstallLoggerFunction(Handle<JSObject> target, const char* name,
                           Builtins::Name call, int logger_id,
                           Object* logger_name) {
  Factory* const factory = target->GetIsolate()->factory();

  Handle<Code> call_code(target->GetIsolate()->builtins()->builtin(call));

  Handle<String> name_string =
      Name::ToFunctionName(factory->InternalizeUtf8String(name))
          .ToHandleChecked();
  Handle<JSFunction> fun =
      factory->NewFunctionWithoutPrototype(name_string, call_code, false);
  fun->shared()->set_native(true);
  fun->shared()->DontAdaptArguments();
  fun->shared()->set_length(1);

  JSObject::AddProperty(fun, factory->console_logger_id_symbol(),
                        handle(Smi::FromInt(logger_id), target->GetIsolate()),
                        NONE);
  if (logger_name->IsString()) {
    JSObject::AddProperty(fun, factory->console_logger_name_symbol(),
                          handle(logger_name, target->GetIsolate()), NONE);
  }
  JSObject::AddProperty(target, name_string, fun, NONE);
}
}  // namespace

BUILTIN(ConsoleLogger) {
  HandleScope scope(isolate);

  Factory* const factory = isolate->factory();
  Handle<String> name = factory->InternalizeUtf8String("Logger");
  Handle<JSFunction> cons = factory->NewFunction(name);
  Handle<JSObject> empty = factory->NewJSObject(isolate->object_function());
  JSFunction::SetPrototype(cons, empty);
  Handle<JSObject> logger = factory->NewJSObject(cons, TENURED);
  DCHECK(logger->IsJSObject());
  int id = isolate->last_console_logger_id() + 1;
  isolate->set_last_console_logger_id(id);

#define CONSOLE_BUILTIN_SETUP(call, name) \
  InstallLoggerFunction(logger, #name, Builtins::kConsole##call, id, args[1]);
  CONSOLE_METHOD_LIST(CONSOLE_BUILTIN_SETUP)
#undef CONSOLE_BUILTIN_SETUP

  return *logger;
}

#undef CONSOLE_METHOD_LIST

}  // namespace internal
}  // namespace v8
