// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/stack-frame-info.h"

#include "src/objects/stack-frame-info-inl.h"
#include "src/strings/string-builder-inl.h"

namespace v8 {
namespace internal {

bool StackFrameInfo::IsAsync() const { return is_async(); }
bool StackFrameInfo::IsPromiseAll() const { return is_promise_all(); }
bool StackFrameInfo::IsPromiseAny() const { return is_promise_any(); }
bool StackFrameInfo::IsAsmJsWasm() const { return is_asm_js_wasm(); }
bool StackFrameInfo::IsConstructor() const { return is_constructor(); }
bool StackFrameInfo::IsStrict() const { return is_strict(); }
bool StackFrameInfo::IsWasm() const { return is_wasm(); }

bool StackFrameInfo::IsNative() const {
  if (auto script = GetScript()) {
    return script->type() == Script::TYPE_NATIVE;
  }
  return false;
}

bool StackFrameInfo::IsEval() const {
  if (auto script = GetScript()) {
    return script->compilation_type() == Script::COMPILATION_TYPE_EVAL;
  }
  return false;
}

bool StackFrameInfo::IsUserJavaScript() const {
  return !IsWasm() && GetSharedFunctionInfo().IsUserJavaScript();
}

bool StackFrameInfo::IsMethodCall() const {
  return !IsWasm() && !IsToplevel() && !IsConstructor();
}

bool StackFrameInfo::IsToplevel() const {
  return receiver_or_instance().IsJSGlobalProxy() ||
         receiver_or_instance().IsNullOrUndefined();
}

// static
int StackFrameInfo::GetLineNumber(Handle<StackFrameInfo> info) {
  Isolate* isolate = info->GetIsolate();
  if (info->is_wasm() && !info->is_asm_js_wasm()) {
    return 0;
  }
  Handle<Script> script;
  if (GetScript(isolate, info).ToHandle(&script)) {
    int position = GetPosition(isolate, info);
    return Script::GetLineNumber(script, position) + 1;
  }
  return Message::kNoLineNumberInfo;
}

// static
int StackFrameInfo::GetOneBasedLineNumber(Handle<StackFrameInfo> info) {
  // JavaScript line numbers are already 1-based. Wasm line numbers need
  // to be adjusted.
  int line_number = GetLineNumber(info);
  if (info->is_wasm() && line_number >= 0) {
    line_number += 1;
  }
  return line_number;
}

// static
int StackFrameInfo::GetColumnNumber(Handle<StackFrameInfo> info) {
  Isolate* isolate = info->GetIsolate();
  if (info->is_wasm() && !info->is_asm_js_wasm()) {
    auto module = info->GetWasmInstance().module();
    auto function_index = info->GetWasmFunctionIndex();
    auto function_offset = GetWasmFunctionOffset(module, function_index);
    return function_offset + GetPosition(isolate, info);
  }
  Handle<Script> script;
  if (GetScript(isolate, info).ToHandle(&script)) {
    int position = GetPosition(isolate, info);
    return Script::GetColumnNumber(script, position) + 1;
  }
  return Message::kNoColumnInfo;
}

// static
int StackFrameInfo::GetOneBasedColumnNumber(Handle<StackFrameInfo> info) {
  // JavaScript colun numbers are already 1-based. Wasm column numbers need
  // to be adjusted.
  int column_number = GetColumnNumber(info);
  if (info->is_wasm() && column_number >= 0) {
    column_number += 1;
  }
  return column_number;
}

// static
int StackFrameInfo::GetEnclosingLineNumber(Handle<StackFrameInfo> info) {
  // TODO(bmeurer): This is 1-based?!
  Isolate* isolate = info->GetIsolate();
  if (info->IsWasm() && !info->IsAsmJsWasm()) {
    return 0;
  }
  Handle<Script> script;
  if (GetScript(isolate, info).ToHandle(&script)) {
    int position;
    if (info->IsAsmJsWasm()) {
      auto module = info->GetWasmInstance().module();
      auto func_index = info->GetWasmFunctionIndex();
      position = GetSourcePosition(module, func_index, 0,
                                   info->is_asm_js_at_number_conversion());
    } else {
      position = info->GetSharedFunctionInfo().function_token_position();
    }
    return Script::GetLineNumber(script, position) + 1;
  }
  return -1;
}

// static
int StackFrameInfo::GetEnclosingColumnNumber(Handle<StackFrameInfo> info) {
  // TODO(bmeurer): This is 1-based?!
  Isolate* isolate = info->GetIsolate();
  if (info->IsWasm() && !info->IsAsmJsWasm()) {
    auto module = info->GetWasmInstance().module();
    auto func_index = info->GetWasmFunctionIndex();
    return GetWasmFunctionOffset(module, func_index);
  }
  Handle<Script> script;
  if (GetScript(isolate, info).ToHandle(&script)) {
    int position;
    if (info->IsAsmJsWasm()) {
      auto module = info->GetWasmInstance().module();
      auto func_index = info->GetWasmFunctionIndex();
      position = GetSourcePosition(module, func_index, 0,
                                   info->is_asm_js_at_number_conversion());
    } else {
      position = info->GetSharedFunctionInfo().function_token_position();
    }
    return Script::GetColumnNumber(script, position) + 1;
  }
  return Message::kNoColumnInfo;
}

int StackFrameInfo::GetScriptId() const {
  if (auto script = GetScript()) {
    return script->id();
  }
  return Message::kNoScriptIdInfo;
}

Object StackFrameInfo::GetScriptName() const {
  if (auto script = GetScript()) {
    return script->name();
  }
  return ReadOnlyRoots(GetIsolate()).null_value();
}

Object StackFrameInfo::GetScriptNameOrSourceURL() const {
  if (auto script = GetScript()) {
    return script->GetNameOrSourceURL();
  }
  return ReadOnlyRoots(GetIsolate()).null_value();
}

namespace {

Object EvalFromFunctionName(Isolate* isolate, Handle<Script> script) {
  if (!script->has_eval_from_shared()) {
    return ReadOnlyRoots(isolate).undefined_value();
  }

  Handle<SharedFunctionInfo> shared(script->eval_from_shared(), isolate);
  // Find the name of the function calling eval.
  if (shared->Name().BooleanValue(isolate)) {
    return shared->Name();
  }

  return shared->inferred_name();
}

MaybeHandle<String> FormatEvalOrigin(Isolate* isolate, Handle<Script> script) {
  Handle<Object> sourceURL(script->GetNameOrSourceURL(), isolate);
  if (!sourceURL->IsUndefined(isolate)) {
    DCHECK(sourceURL->IsString());
    return Handle<String>::cast(sourceURL);
  }

  IncrementalStringBuilder builder(isolate);
  builder.AppendCString("eval at ");

  Handle<Object> eval_from_function_name =
      handle(EvalFromFunctionName(isolate, script), isolate);
  if (eval_from_function_name->BooleanValue(isolate)) {
    Handle<String> str;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, str, Object::ToString(isolate, eval_from_function_name),
        String);
    builder.AppendString(str);
  } else {
    builder.AppendCString("<anonymous>");
  }

  if (script->has_eval_from_shared()) {
    Handle<SharedFunctionInfo> eval_from_shared(script->eval_from_shared(),
                                                isolate);
    if (eval_from_shared->script().IsScript()) {
      Handle<Script> eval_from_script =
          handle(Script::cast(eval_from_shared->script()), isolate);
      builder.AppendCString(" (");
      if (eval_from_script->compilation_type() ==
          Script::COMPILATION_TYPE_EVAL) {
        // Eval script originated from another eval.
        Handle<String> str;
        ASSIGN_RETURN_ON_EXCEPTION(
            isolate, str, FormatEvalOrigin(isolate, eval_from_script), String);
        builder.AppendString(str);
      } else {
        DCHECK(eval_from_script->compilation_type() !=
               Script::COMPILATION_TYPE_EVAL);
        // eval script originated from "real" source.
        Handle<Object> name_obj = handle(eval_from_script->name(), isolate);
        if (eval_from_script->name().IsString()) {
          builder.AppendString(Handle<String>::cast(name_obj));

          Script::PositionInfo info;

          if (Script::GetPositionInfo(eval_from_script,
                                      Script::GetEvalPosition(isolate, script),
                                      &info, Script::NO_OFFSET)) {
            builder.AppendCString(":");

            Handle<String> str = isolate->factory()->NumberToString(
                handle(Smi::FromInt(info.line + 1), isolate));
            builder.AppendString(str);

            builder.AppendCString(":");

            str = isolate->factory()->NumberToString(
                handle(Smi::FromInt(info.column + 1), isolate));
            builder.AppendString(str);
          }
        } else {
          DCHECK(!eval_from_script->name().IsString());
          builder.AppendCString("unknown source");
        }
      }
    }
    builder.AppendCString(")");
  }

  Handle<String> result;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, result, builder.Finish(), String);
  return result;
}

}  // namespace

// static
Handle<PrimitiveHeapObject> StackFrameInfo::GetEvalOrigin(
    Handle<StackFrameInfo> info) {
  auto isolate = info->GetIsolate();
  Handle<Script> script;
  if (!GetScript(isolate, info).ToHandle(&script) ||
      script->compilation_type() != Script::COMPILATION_TYPE_EVAL) {
    return isolate->factory()->undefined_value();
  }
  return FormatEvalOrigin(isolate, script).ToHandleChecked();
}

// static
Handle<Object> StackFrameInfo::GetFunctionName(Handle<StackFrameInfo> info) {
  Isolate* isolate = info->GetIsolate();
  if (info->is_wasm()) {
    Handle<WasmModuleObject> module_object(
        info->GetWasmInstance().module_object(), isolate);
    uint32_t func_index = info->GetWasmFunctionIndex();
    Handle<String> name;
    if (WasmModuleObject::GetFunctionNameOrNull(isolate, module_object,
                                                func_index)
            .ToHandle(&name)) {
      return name;
    }
  } else {
    Handle<JSFunction> function(JSFunction::cast(info->function()), isolate);
    Handle<String> name = JSFunction::GetDebugName(function);
    if (name->length() != 0) return name;
    if (info->IsEval()) return isolate->factory()->eval_string();
  }
  return isolate->factory()->null_value();
}

namespace {

PrimitiveHeapObject InferMethodNameFromFastObject(Isolate* isolate,
                                                  JSObject receiver,
                                                  JSFunction fun,
                                                  PrimitiveHeapObject name) {
  ReadOnlyRoots roots(isolate);
  Map map = receiver.map();
  DescriptorArray descriptors = map.instance_descriptors(kRelaxedLoad);
  for (auto i : map.IterateOwnDescriptors()) {
    PrimitiveHeapObject key = descriptors.GetKey(i);
    if (key.IsSymbol()) continue;
    auto details = descriptors.GetDetails(i);
    if (details.IsDontEnum()) continue;
    Object value;
    if (details.location() == kField) {
      auto field_index = FieldIndex::ForPropertyIndex(
          map, details.field_index(), details.representation());
      if (field_index.is_double()) continue;
      value = receiver.RawFastPropertyAt(isolate, field_index);
    } else {
      value = descriptors.GetStrongValue(i);
    }
    if (value != fun) {
      if (!value.IsAccessorPair()) continue;
      auto pair = AccessorPair::cast(value);
      if (pair.getter() != fun && pair.setter() != fun) continue;
    }
    if (name != key) {
      name = name.IsUndefined(isolate) ? key : roots.null_value();
    }
  }
  return name;
}

template <typename Dictionary>
PrimitiveHeapObject InferMethodNameFromDictionary(Isolate* isolate,
                                                  Dictionary dictionary,
                                                  JSFunction fun,
                                                  PrimitiveHeapObject name) {
  ReadOnlyRoots roots(isolate);
  for (auto i : dictionary.IterateEntries()) {
    Object key;
    if (!dictionary.ToKey(roots, i, &key)) continue;
    if (key.IsSymbol()) continue;
    auto details = dictionary.DetailsAt(i);
    if (details.IsDontEnum()) continue;
    auto value = dictionary.ValueAt(i);
    if (value != fun) {
      if (!value.IsAccessorPair()) continue;
      auto pair = AccessorPair::cast(value);
      if (pair.getter() != fun && pair.setter() != fun) continue;
    }
    if (name != key) {
      name = name.IsUndefined(isolate) ? PrimitiveHeapObject::cast(key)
                                       : roots.null_value();
    }
  }
  return name;
}

PrimitiveHeapObject InferMethodName(Isolate* isolate, JSReceiver receiver,
                                    JSFunction fun) {
  DisallowGarbageCollection no_gc;
  ReadOnlyRoots roots(isolate);
  PrimitiveHeapObject name = roots.undefined_value();
  for (PrototypeIterator it(isolate, receiver, kStartAtReceiver); !it.IsAtEnd();
       it.Advance()) {
    auto current = it.GetCurrent();
    if (!current.IsJSObject()) break;
    auto object = JSObject::cast(current);
    if (object.IsAccessCheckNeeded()) break;
    if (object.HasFastProperties()) {
      name = InferMethodNameFromFastObject(isolate, object, fun, name);
    } else if (object.IsJSGlobalObject()) {
      name = InferMethodNameFromDictionary(
          isolate, JSGlobalObject::cast(object).global_dictionary(kAcquireLoad),
          fun, name);
    } else if (V8_DICT_MODE_PROTOTYPES_BOOL) {
      name = InferMethodNameFromDictionary(
          isolate, object.property_dictionary_ordered(), fun, name);
    } else {
      name = InferMethodNameFromDictionary(
          isolate, object.property_dictionary(), fun, name);
    }
  }
  if (name.IsUndefined(isolate)) return roots.null_value();
  return name;
}

}  // namespace

// static
Handle<Object> StackFrameInfo::GetMethodName(Handle<StackFrameInfo> info) {
  Isolate* isolate = info->GetIsolate();
  Handle<Object> receiver_or_instance(info->receiver_or_instance(), isolate);
  if (info->is_wasm() || receiver_or_instance->IsNullOrUndefined(isolate)) {
    return isolate->factory()->null_value();
  }

  Handle<JSReceiver> receiver =
      JSReceiver::ToObject(isolate, receiver_or_instance).ToHandleChecked();
  Handle<JSFunction> function =
      handle(JSFunction::cast(info->function()), isolate);
  Handle<String> name(function->shared().Name(), isolate);
  name = String::Flatten(isolate, name);

  // The static initializer function is not a method, so don't add a
  // class name, just return the function name.
  if (name->HasOneBytePrefix(CStrVector("<static_fields_initializer>"))) {
    return name;
  }

  // ES2015 gives getters and setters name prefixes which must
  // be stripped to find the property name.
  if (name->HasOneBytePrefix(CStrVector("get ")) ||
      name->HasOneBytePrefix(CStrVector("set "))) {
    name = isolate->factory()->NewProperSubString(name, 4, name->length());
  } else if (name->length() == 0) {
    // The function doesn't have a meaningful "name" property, however
    // the parser does store an inferred name "o.foo" for the common
    // case of `o.foo = function() {...}`, so see if we can derive a
    // property name to guess from that.
    name = handle(function->shared().inferred_name(), isolate);
    for (int index = name->length(); --index >= 0;) {
      if (name->Get(index, isolate) == '.') {
        name = isolate->factory()->NewProperSubString(name, index + 1,
                                                      name->length());
        break;
      }
    }
  }

  if (name->length() != 0) {
    LookupIterator::Key key(isolate, Handle<Name>::cast(name));
    LookupIterator it(isolate, receiver, key,
                      LookupIterator::PROTOTYPE_CHAIN_SKIP_INTERCEPTOR);
    if (it.state() == LookupIterator::DATA) {
      if (it.GetDataValue().is_identical_to(function)) {
        return name;
      }
    } else if (it.state() == LookupIterator::ACCESSOR) {
      Handle<Object> accessors = it.GetAccessors();
      if (accessors->IsAccessorPair()) {
        Handle<AccessorPair> pair = Handle<AccessorPair>::cast(accessors);
        if (pair->getter() == *function || pair->setter() == *function) {
          return name;
        }
      }
    }
  }

  return handle(InferMethodName(isolate, *receiver, *function), isolate);
}

// static
Handle<Object> StackFrameInfo::GetTypeName(Handle<StackFrameInfo> info) {
  Isolate* isolate = info->GetIsolate();
  if (!info->IsMethodCall()) {
    return isolate->factory()->null_value();
  }
  Handle<JSReceiver> receiver =
      JSReceiver::ToObject(isolate,
                           handle(info->receiver_or_instance(), isolate))
          .ToHandleChecked();
  if (receiver->IsJSProxy()) {
    return isolate->factory()->Proxy_string();
  }
  return JSReceiver::GetConstructorName(receiver);
}

int StackFrameInfo::GetPromiseCombinatorIndex() const {
  return (is_promise_all() || is_promise_any()) ? offset() : kUnknown;
}

uint32_t StackFrameInfo::GetWasmFunctionIndex() const {
  DCHECK(is_wasm());
  return Smi::ToInt(Smi::cast(function()));
}

WasmInstanceObject StackFrameInfo::GetWasmInstance() const {
  DCHECK(is_wasm());
  return WasmInstanceObject::cast(receiver_or_instance());
}

// static
int StackFrameInfo::GetPosition(Isolate* isolate, Handle<StackFrameInfo> info) {
  // TODO(bmeurer): Cache the positions in the offset slot.
  int offset = info->offset();
  if (info->is_wasm()) {
    auto code_ref = Managed<wasm::GlobalWasmCodeRef>::cast(info->code_object());
    offset = code_ref.get()->code()->GetSourcePositionBefore(offset);
    if (info->is_asm_js_wasm()) {
      auto module = info->GetWasmInstance().module();
      auto func_index = info->GetWasmFunctionIndex();
      offset = GetSourcePosition(module, func_index, offset,
                                 info->is_asm_js_at_number_conversion());
    }
    return offset;
  }
  Handle<SharedFunctionInfo> shared(info->GetSharedFunctionInfo(), isolate);
  SharedFunctionInfo::EnsureSourcePositionsAvailable(isolate, shared);
  return AbstractCode::cast(info->code_object()).SourcePosition(offset);
}

// static
Handle<Object> StackFrameInfo::GetWasmModuleName(Handle<StackFrameInfo> info) {
  Isolate* isolate = info->GetIsolate();
  if (info->IsWasm()) {
    Handle<String> name;
    auto module_object =
        handle(info->GetWasmInstance().module_object(), isolate);
    if (WasmModuleObject::GetModuleNameOrNull(isolate, module_object)
            .ToHandle(&name)) {
      return name;
    }
  }
  return isolate->factory()->null_value();
}

base::Optional<Script> StackFrameInfo::GetScript() const {
  if (is_wasm()) {
    return GetWasmInstance().module_object().script();
  }
  Object script = GetSharedFunctionInfo().script();
  if (script.IsScript()) return Script::cast(script);
  return {};
}

SharedFunctionInfo StackFrameInfo::GetSharedFunctionInfo() const {
  DCHECK(!is_wasm());
  return JSFunction::cast(function()).shared();
}

// static
MaybeHandle<Script> StackFrameInfo::GetScript(Isolate* isolate,
                                              Handle<StackFrameInfo> info) {
  if (auto script = info->GetScript()) {
    return handle(*script, isolate);
  }
  return {};
}

namespace {

bool IsNonEmptyString(Handle<Object> object) {
  return (object->IsString() && String::cast(*object).length() > 0);
}

void AppendFileLocation(Isolate* isolate, Handle<StackFrameInfo> frame,
                        IncrementalStringBuilder* builder) {
  Handle<Object> script_name_or_source_url(frame->GetScriptNameOrSourceURL(),
                                           isolate);
  if (!script_name_or_source_url->IsString() && frame->IsEval()) {
    builder->AppendString(
        Handle<String>::cast(StackFrameInfo::GetEvalOrigin(frame)));
    builder->AppendCString(", ");  // Expecting source position to follow.
  }

  if (IsNonEmptyString(script_name_or_source_url)) {
    builder->AppendString(Handle<String>::cast(script_name_or_source_url));
  } else {
    // Source code does not originate from a file and is not native, but we
    // can still get the source position inside the source string, e.g. in
    // an eval string.
    builder->AppendCString("<anonymous>");
  }

  int line_number = StackFrameInfo::GetLineNumber(frame);
  if (line_number != Message::kNoLineNumberInfo) {
    builder->AppendCharacter(':');
    builder->AppendInt(line_number);

    int column_number = StackFrameInfo::GetColumnNumber(frame);
    if (column_number != Message::kNoColumnInfo) {
      builder->AppendCharacter(':');
      builder->AppendInt(column_number);
    }
  }
}

int StringIndexOf(Isolate* isolate, Handle<String> subject,
                  Handle<String> pattern) {
  if (pattern->length() > subject->length()) return -1;
  return String::IndexOf(isolate, subject, pattern, 0);
}

// Returns true iff
// 1. the subject ends with '.' + pattern, or
// 2. subject == pattern.
bool StringEndsWithMethodName(Isolate* isolate, Handle<String> subject,
                              Handle<String> pattern) {
  if (String::Equals(isolate, subject, pattern)) return true;

  FlatStringReader subject_reader(isolate, String::Flatten(isolate, subject));
  FlatStringReader pattern_reader(isolate, String::Flatten(isolate, pattern));

  int pattern_index = pattern_reader.length() - 1;
  int subject_index = subject_reader.length() - 1;
  for (int i = 0; i <= pattern_reader.length(); i++) {  // Iterate over len + 1.
    if (subject_index < 0) {
      return false;
    }

    const uc32 subject_char = subject_reader.Get(subject_index);
    if (i == pattern_reader.length()) {
      if (subject_char != '.') return false;
    } else if (subject_char != pattern_reader.Get(pattern_index)) {
      return false;
    }

    pattern_index--;
    subject_index--;
  }

  return true;
}

void AppendMethodCall(Isolate* isolate, Handle<StackFrameInfo> frame,
                      IncrementalStringBuilder* builder) {
  Handle<Object> type_name = StackFrameInfo::GetTypeName(frame);
  Handle<Object> method_name = StackFrameInfo::GetMethodName(frame);
  Handle<Object> function_name = StackFrameInfo::GetFunctionName(frame);

  if (IsNonEmptyString(function_name)) {
    Handle<String> function_string = Handle<String>::cast(function_name);
    if (IsNonEmptyString(type_name)) {
      Handle<String> type_string = Handle<String>::cast(type_name);
      bool starts_with_type_name =
          (StringIndexOf(isolate, function_string, type_string) == 0);
      if (!starts_with_type_name) {
        builder->AppendString(type_string);
        builder->AppendCharacter('.');
      }
    }
    builder->AppendString(function_string);

    if (IsNonEmptyString(method_name)) {
      Handle<String> method_string = Handle<String>::cast(method_name);
      if (!StringEndsWithMethodName(isolate, function_string, method_string)) {
        builder->AppendCString(" [as ");
        builder->AppendString(method_string);
        builder->AppendCharacter(']');
      }
    }
  } else {
    if (IsNonEmptyString(type_name)) {
      builder->AppendString(Handle<String>::cast(type_name));
      builder->AppendCharacter('.');
    }
    if (IsNonEmptyString(method_name)) {
      builder->AppendString(Handle<String>::cast(method_name));
    } else {
      builder->AppendCString("<anonymous>");
    }
  }
}

void SerializeJSStackFrame(Isolate* isolate, Handle<StackFrameInfo> frame,
                           IncrementalStringBuilder* builder) {
  Handle<Object> function_name = StackFrameInfo::GetFunctionName(frame);

  const bool is_async = frame->IsAsync();
  const bool is_promise_all = frame->IsPromiseAll();
  const bool is_promise_any = frame->IsPromiseAny();
  const bool is_constructor = frame->IsConstructor();
  const bool is_method_call = frame->IsMethodCall();

  if (is_async) {
    builder->AppendCString("async ");
  }
  if (is_promise_all) {
    builder->AppendCString("Promise.all (index ");
    builder->AppendInt(frame->GetPromiseCombinatorIndex());
    builder->AppendCString(")");
    return;
  }
  if (is_promise_any) {
    builder->AppendCString("Promise.any (index ");
    builder->AppendInt(frame->GetPromiseCombinatorIndex());
    builder->AppendCString(")");
    return;
  }
  if (is_method_call) {
    AppendMethodCall(isolate, frame, builder);
  } else if (is_constructor) {
    builder->AppendCString("new ");
    if (IsNonEmptyString(function_name)) {
      builder->AppendString(Handle<String>::cast(function_name));
    } else {
      builder->AppendCString("<anonymous>");
    }
  } else if (IsNonEmptyString(function_name)) {
    builder->AppendString(Handle<String>::cast(function_name));
  } else {
    AppendFileLocation(isolate, frame, builder);
    return;
  }

  builder->AppendCString(" (");
  AppendFileLocation(isolate, frame, builder);
  builder->AppendCString(")");
}

void SerializeAsmJsWasmStackFrame(Isolate* isolate,
                                  Handle<StackFrameInfo> frame,
                                  IncrementalStringBuilder* builder) {
  // The string should look exactly as the respective javascript frame string.
  // Keep this method in line to
  // JSStackFrame::ToString(IncrementalStringBuilder&).
  Handle<Object> function_name = StackFrameInfo::GetFunctionName(frame);

  if (IsNonEmptyString(function_name)) {
    builder->AppendString(Handle<String>::cast(function_name));
    builder->AppendCString(" (");
  }

  AppendFileLocation(isolate, frame, builder);

  if (IsNonEmptyString(function_name)) builder->AppendCString(")");

  return;
}

bool IsAnonymousWasmScript(Isolate* isolate, Handle<StackFrameInfo> frame,
                           Handle<Object> url) {
  // TODO(bmeurer): This is quite complex and wrong
  DCHECK(url->IsString());
  Handle<String> anonymous_prefix =
      isolate->factory()->InternalizeString(StaticCharVector("wasm://wasm/"));
  return (frame->IsWasm() && StringIndexOf(isolate, Handle<String>::cast(url),
                                           anonymous_prefix) >= 0);
}

void SerializeWasmStackFrame(Isolate* isolate, Handle<StackFrameInfo> frame,
                             IncrementalStringBuilder* builder) {
  Handle<Object> module_name = StackFrameInfo::GetWasmModuleName(frame);
  Handle<Object> function_name = StackFrameInfo::GetFunctionName(frame);
  const bool has_name = !module_name->IsNull() || !function_name->IsNull();
  if (has_name) {
    if (module_name->IsNull()) {
      builder->AppendString(Handle<String>::cast(function_name));
    } else {
      builder->AppendString(Handle<String>::cast(module_name));
      if (!function_name->IsNull()) {
        builder->AppendCString(".");
        builder->AppendString(Handle<String>::cast(function_name));
      }
    }
    builder->AppendCString(" (");
  }

  Handle<Object> url(frame->GetScriptNameOrSourceURL(), isolate);
  if (IsNonEmptyString(url) && !IsAnonymousWasmScript(isolate, frame, url)) {
    builder->AppendString(Handle<String>::cast(url));
  } else {
    builder->AppendCString("<anonymous>");
  }
  builder->AppendCString(":");

  const int wasm_func_index = frame->GetWasmFunctionIndex();
  builder->AppendCString("wasm-function[");
  builder->AppendInt(wasm_func_index);
  builder->AppendCString("]:");

  char buffer[16];
  SNPrintF(ArrayVector(buffer), "0x%x",
           StackFrameInfo::GetColumnNumber(frame));  // TODO(bmeurer): BYTECODE!
  builder->AppendCString(buffer);

  if (has_name) builder->AppendCString(")");
}

}  // namespace

void SerializeStackFrameInfo(Isolate* isolate, Handle<StackFrameInfo> frame,
                             IncrementalStringBuilder* builder) {
  // Ordering here is important, as AsmJs frames are also marked as Wasm.
  if (frame->IsAsmJsWasm()) {
    SerializeAsmJsWasmStackFrame(isolate, frame, builder);
  } else if (frame->IsWasm()) {
    SerializeWasmStackFrame(isolate, frame, builder);
  } else {
    SerializeJSStackFrame(isolate, frame, builder);
  }
}

MaybeHandle<String> SerializeStackFrameInfo(Isolate* isolate,
                                            Handle<StackFrameInfo> frame) {
  IncrementalStringBuilder builder(isolate);
  SerializeStackFrameInfo(isolate, frame, &builder);
  return builder.Finish();
}

}  // namespace internal
}  // namespace v8
