// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/parsing/pending-compilation-error-handler.h"

#include "src/ast/ast-value-factory.h"
#include "src/base/logging.h"
#include "src/debug/debug.h"
#include "src/execution/isolate.h"
#include "src/execution/messages.h"
#include "src/handles/handles.h"
#include "src/heap/off-thread-factory-inl.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

template <typename LocalIsolate>
Handle<String> PendingCompilationErrorHandler::MessageDetails::ArgumentString(
    LocalIsolate* isolate) const {
  switch (type_) {
    case kAstRawString:
      return arg_->string();
    case kNone:
      return isolate->factory()->undefined_string();
    case kConstCharString:
      return isolate->factory()
          ->NewStringFromUtf8(CStrVector(char_arg_))
          .ToHandleChecked();
  }
}

MessageLocation PendingCompilationErrorHandler::MessageDetails::GetLocation(
    Handle<Script> script) const {
  return MessageLocation(script, start_position_, end_position_);
}

void PendingCompilationErrorHandler::ReportMessageAt(int start_position,
                                                     int end_position,
                                                     MessageTemplate message,
                                                     const char* arg) {
  if (has_pending_error_) return;
  has_pending_error_ = true;

  error_details_ = MessageDetails(start_position, end_position, message, arg);
}

void PendingCompilationErrorHandler::ReportMessageAt(int start_position,
                                                     int end_position,
                                                     MessageTemplate message,
                                                     const AstRawString* arg) {
  if (has_pending_error_) return;
  has_pending_error_ = true;

  error_details_ = MessageDetails(start_position, end_position, message, arg);
}

void PendingCompilationErrorHandler::ReportWarningAt(int start_position,
                                                     int end_position,
                                                     MessageTemplate message,
                                                     const char* arg) {
  warning_messages_.emplace_front(
      MessageDetails(start_position, end_position, message, arg));
}

template <typename LocalIsolate>
void PendingCompilationErrorHandler::ReportWarnings(LocalIsolate* isolate,
                                                    Handle<Script> script) {
  DCHECK(!has_pending_error());

  for (const MessageDetails& warning : warning_messages_) {
    Handle<String> argument = warning.ArgumentString(isolate);
    CallOnMainThread(
        isolate,
        [](Isolate* isolate, Handle<Script> script, Handle<String> argument,
           const MessageDetails* warning) {
          MessageLocation location = warning->GetLocation(script);

          Handle<JSMessageObject> message = MessageHandler::MakeMessageObject(
              isolate, warning->message(), &location, argument,
              Handle<FixedArray>::null());
          message->set_error_level(v8::Isolate::kMessageWarning);
          MessageHandler::ReportMessage(isolate, &location, message);
        },
        isolate, script, argument, &warning);
  }
}

template void PendingCompilationErrorHandler::ReportWarnings(
    Isolate* isolate, Handle<Script> script);
template void PendingCompilationErrorHandler::ReportWarnings(
    OffThreadIsolate* isolate, Handle<Script> script);

template <typename LocalIsolate>
void PendingCompilationErrorHandler::ReportErrors(
    LocalIsolate* isolate, Handle<Script> script,
    AstValueFactory* ast_value_factory) {
  if (stack_overflow()) {
    CallOnMainThread(
        isolate, [](Isolate* isolate) { isolate->StackOverflow(); }, isolate);
  } else {
    DCHECK(has_pending_error());
    // Internalize ast values for throwing the pending error.
    ast_value_factory->Internalize(isolate);
    ThrowPendingError(isolate, script);
  }
}

template void PendingCompilationErrorHandler::ReportErrors(
    Isolate* isolate, Handle<Script> script,
    AstValueFactory* ast_value_factory);
template void PendingCompilationErrorHandler::ReportErrors(
    OffThreadIsolate* isolate, Handle<Script> script,
    AstValueFactory* ast_value_factory);

template <typename LocalIsolate>
void PendingCompilationErrorHandler::ThrowPendingError(LocalIsolate* isolate,
                                                       Handle<Script> script) {
  if (!has_pending_error_) return;

  Handle<String> argument = error_details_.ArgumentString(isolate);
  CallOnMainThread(
      isolate,
      [](Isolate* isolate, Handle<Script> script, Handle<String> argument,
         MessageDetails* error_details) {
        MessageLocation location = error_details->GetLocation(script);
        isolate->debug()->OnCompileError(script);

        Factory* factory = isolate->factory();
        Handle<JSObject> error =
            factory->NewSyntaxError(error_details->message(), argument);
        isolate->ThrowAt(error, &location);
      },
      isolate, script, argument, &error_details_);
}

Handle<String> PendingCompilationErrorHandler::FormatErrorMessageForTest(
    Isolate* isolate) const {
  return MessageFormatter::Format(isolate, error_details_.message(),
                                  error_details_.ArgumentString(isolate));
}

}  // namespace internal
}  // namespace v8
