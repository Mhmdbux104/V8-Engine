// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/inspector/value-mirror.h"

#include "src/debug/debug-interface.h"
#include "src/inspector/v8-debugger.h"
#include "src/inspector/v8-inspector-impl.h"
#include "src/inspector/v8-internal-value-type.h"
#include "src/inspector/v8-value-utils.h"

namespace v8_inspector {

using protocol::Response;
using protocol::Runtime::RemoteObject;
using protocol::Runtime::ObjectPreview;
using protocol::Runtime::PropertyPreview;
using protocol::Runtime::EntryPreview;
using protocol::Runtime::InternalPropertyDescriptor;

namespace {
V8InspectorClient* clientFor(v8::Local<v8::Context> context) {
  return static_cast<V8InspectorImpl*>(
             v8::debug::GetInspector(context->GetIsolate()))
      ->client();
}

Response toProtocolValue(v8::Local<v8::Context> context,
                         v8::Local<v8::Value> value, int maxDepth,
                         std::unique_ptr<protocol::Value>* result) {
  if (!maxDepth) return Response::Error("Object reference chain is too long");
  maxDepth--;

  if (value->IsNull() || value->IsUndefined()) {
    *result = protocol::Value::null();
    return Response::OK();
  }
  if (value->IsBoolean()) {
    *result =
        protocol::FundamentalValue::create(value.As<v8::Boolean>()->Value());
    return Response::OK();
  }
  if (value->IsNumber()) {
    double doubleValue = value.As<v8::Number>()->Value();
    int intValue = static_cast<int>(doubleValue);
    if (intValue == doubleValue) {
      *result = protocol::FundamentalValue::create(intValue);
      return Response::OK();
    }
    *result = protocol::FundamentalValue::create(doubleValue);
    return Response::OK();
  }
  if (value->IsString()) {
    *result = protocol::StringValue::create(
        toProtocolString(context->GetIsolate(), value.As<v8::String>()));
    return Response::OK();
  }
  if (value->IsArray()) {
    v8::Local<v8::Array> array = value.As<v8::Array>();
    std::unique_ptr<protocol::ListValue> inspectorArray =
        protocol::ListValue::create();
    uint32_t length = array->Length();
    for (uint32_t i = 0; i < length; i++) {
      v8::Local<v8::Value> value;
      if (!array->Get(context, i).ToLocal(&value))
        return Response::InternalError();
      std::unique_ptr<protocol::Value> element;
      Response response = toProtocolValue(context, value, maxDepth, &element);
      if (!response.isSuccess()) return response;
      inspectorArray->pushValue(std::move(element));
    }
    *result = std::move(inspectorArray);
    return Response::OK();
  }
  if (value->IsObject()) {
    std::unique_ptr<protocol::DictionaryValue> jsonObject =
        protocol::DictionaryValue::create();
    v8::Local<v8::Object> object = v8::Local<v8::Object>::Cast(value);
    v8::Local<v8::Array> propertyNames;
    if (!object->GetPropertyNames(context).ToLocal(&propertyNames))
      return Response::InternalError();
    uint32_t length = propertyNames->Length();
    for (uint32_t i = 0; i < length; i++) {
      v8::Local<v8::Value> name;
      if (!propertyNames->Get(context, i).ToLocal(&name))
        return Response::InternalError();
      // FIXME(yurys): v8::Object should support GetOwnPropertyNames
      if (name->IsString()) {
        v8::Maybe<bool> hasRealNamedProperty = object->HasRealNamedProperty(
            context, v8::Local<v8::String>::Cast(name));
        if (hasRealNamedProperty.IsNothing() ||
            !hasRealNamedProperty.FromJust())
          continue;
      }
      v8::Local<v8::String> propertyName;
      if (!name->ToString(context).ToLocal(&propertyName)) continue;
      v8::Local<v8::Value> property;
      if (!object->Get(context, name).ToLocal(&property))
        return Response::InternalError();
      if (property->IsUndefined()) continue;
      std::unique_ptr<protocol::Value> propertyValue;
      Response response =
          toProtocolValue(context, property, maxDepth, &propertyValue);
      if (!response.isSuccess()) return response;
      jsonObject->setValue(
          toProtocolString(context->GetIsolate(), propertyName),
          std::move(propertyValue));
    }
    *result = std::move(jsonObject);
    return Response::OK();
  }
  return Response::Error("Object couldn't be returned by value");
}

Response toProtocolValue(v8::Local<v8::Context> context,
                         v8::Local<v8::Value> value,
                         std::unique_ptr<protocol::Value>* result) {
  if (value->IsUndefined()) return Response::OK();
  return toProtocolValue(context, value, 1000, result);
}

enum PreviewType { kObject, kProperty };

String16 descriptionForPrimitiveType(v8::Local<v8::Context> context,
                                     v8::Local<v8::Value> value,
                                     PreviewType type) {
  if (value->IsUndefined() && type == kObject) {
    return RemoteObject::TypeEnum::Undefined;
  }
  if (value->IsNull()) return RemoteObject::SubtypeEnum::Null;
  if (value->IsBoolean()) {
    return value.As<v8::Boolean>()->Value() ? "true" : "false";
  }
  v8::Isolate* isolate = context->GetIsolate();
  if (value->IsString()) {
    return toProtocolString(isolate, value.As<v8::String>());
  }
  if (value->IsSymbol()) {
    return String16::concat(
        "Symbol(",
        toProtocolStringWithTypeCheck(isolate, value.As<v8::Symbol>()->Name()),
        ")");
  }
  if (value->IsBigInt()) {
    v8::Local<v8::String> description;
    if (value->ToString(context).ToLocal(&description)) {
      return toProtocolString(isolate, description) + "n";
    }
  }
  return String16();
}

String16 descriptionForRegExp(v8::Isolate* isolate,
                              v8::Local<v8::RegExp> value) {
  String16Builder description;
  description.append('/');
  description.append(toProtocolString(isolate, value->GetSource()));
  description.append('/');
  v8::RegExp::Flags flags = value->GetFlags();
  if (flags & v8::RegExp::Flags::kGlobal) description.append('g');
  if (flags & v8::RegExp::Flags::kIgnoreCase) description.append('i');
  if (flags & v8::RegExp::Flags::kMultiline) description.append('m');
  if (flags & v8::RegExp::Flags::kDotAll) description.append('s');
  if (flags & v8::RegExp::Flags::kUnicode) description.append('u');
  if (flags & v8::RegExp::Flags::kSticky) description.append('y');
  return description.toString();
}

String16 descriptionForError(v8::Local<v8::Context> context,
                             v8::Local<v8::Object> object) {
  v8::Isolate* isolate = context->GetIsolate();
  String16 className = toProtocolString(isolate, object->GetConstructorName());
  v8::Local<v8::Value> stackValue;
  if (!object->Get(context, toV8String(isolate, "stack"))
           .ToLocal(&stackValue) ||
      !stackValue->IsString()) {
    return String16();
  }
  String16 stack = toProtocolStringWithTypeCheck(isolate, stackValue);
  String16 description = stack;
  if (stack.substring(0, className.length()) != className) {
    v8::Local<v8::Value> messageValue;
    if (!object->Get(context, toV8String(isolate, "message"))
             .ToLocal(&messageValue) ||
        !messageValue->IsString()) {
      return stack;
    }
    String16 message = toProtocolStringWithTypeCheck(isolate, messageValue);
    size_t index = stack.find(message);
    String16 stackWithoutMessage =
        index != String16::kNotFound ? stack.substring(index + message.length())
                                     : String16();
    description = className + ": " + message + stackWithoutMessage;
  }
  return description;
}

String16 descriptionForDate(v8::Local<v8::Context> context,
                            v8::Local<v8::Date> date) {
  v8::Local<v8::String> description;
  if (!date->ToString(context).ToLocal(&description)) return String16();
  return toProtocolString(context->GetIsolate(), description);
}

String16 descriptionForScopeList(v8::Local<v8::Array> list) {
  return String16::concat(
      "Scopes[", String16::fromInteger(static_cast<size_t>(list->Length())),
      ']');
}

String16 descriptionForScope(v8::Local<v8::Context> context,
                             v8::Local<v8::Object> object) {
  v8::Isolate* isolate = context->GetIsolate();
  v8::Local<v8::Value> value;
  if (!object->GetRealNamedProperty(context, toV8String(isolate, "type"))
           .ToLocal(&value)) {
    return String16();
  }
  String16 type = toProtocolStringWithTypeCheck(isolate, value);
  if (!object->GetRealNamedProperty(context, toV8String(isolate, "name"))
           .ToLocal(&value)) {
    return String16();
  }
  String16 nameSuffix = toProtocolStringWithTypeCheck(isolate, value);
  nameSuffix = (nameSuffix.length() ? " (" + nameSuffix + ")" : String16());
  if (type == "local") return "Local" + nameSuffix;
  if (type == "closure") return "Closure" + nameSuffix;
  if (type == "catch") return "Catch" + nameSuffix;
  if (type == "block") return "Block" + nameSuffix;
  if (type == "script") return "Script" + nameSuffix;
  if (type == "with") return "With Block" + nameSuffix;
  if (type == "global") return "Global" + nameSuffix;
  if (type == "eval") return "Eval" + nameSuffix;
  if (type == "module") return "Module" + nameSuffix;
  return type + nameSuffix;
}

String16 descriptionForCollection(v8::Isolate* isolate,
                                  v8::Local<v8::Object> object, size_t length) {
  String16 className = toProtocolString(isolate, object->GetConstructorName());
  return String16::concat(className, '(', String16::fromInteger(length), ')');
}

String16 descriptionForEntry(v8::Local<v8::Context> context,
                             v8::Local<v8::Object> object) {
  v8::Isolate* isolate = context->GetIsolate();
  String16 key;
  v8::Local<v8::Value> tmp;
  if (object->GetRealNamedProperty(context, toV8String(isolate, "key"))
          .ToLocal(&tmp)) {
    auto wrapper = ValueMirror::create(context, tmp);
    if (wrapper) {
      std::unique_ptr<ObjectPreview> preview;
      int nameLimit = 5;
      int indexLimit = 100;
      wrapper->preview(context, true, nameLimit, indexLimit, false, &preview);
      if (preview) key = preview->getDescription(String16());
    }
  }

  String16 value;
  if (object->GetRealNamedProperty(context, toV8String(isolate, "value"))
          .ToLocal(&tmp)) {
    auto wrapper = ValueMirror::create(context, tmp);
    if (wrapper) {
      std::unique_ptr<ObjectPreview> preview;
      int nameLimit = 5;
      int indexLimit = 100;
      wrapper->preview(context, true, nameLimit, indexLimit, false, &preview);
      if (preview) value = preview->getDescription(String16());
    }
  }

  return key.length() ? ("{" + key + " => " + value + "}") : value;
}

String16 descriptionForObject(v8::Isolate* isolate,
                              v8::Local<v8::Object> object) {
  return toProtocolString(isolate, object->GetConstructorName());
}

class BaseValueMirror : public ValueMirror {
 public:
  BaseValueMirror(v8::Local<v8::Value> value, const String16& type)
      : m_value(value), m_type(type) {}
  BaseValueMirror(v8::Local<v8::Value> value, const String16& type,
                  const String16& subtype)
      : m_value(value), m_type(type), m_subtype(subtype) {}

 protected:
  const String16& type() const { return m_type; }
  const String16& subtype() const { return m_subtype; }

  v8::Local<v8::Value> v8Value() override { return m_value; }
  Response object(v8::Local<v8::Context> context, bool forceValueType,
                  std::unique_ptr<RemoteObject>* result) override {
    std::unique_ptr<protocol::Value> protocolValue;
    Response response = toProtocolValue(context, v8Value(), &protocolValue);
    if (!response.isSuccess()) return response;
    *result = RemoteObject::create().setType(type()).build();
    if (subtype() == RemoteObject::SubtypeEnum::Null) {
      (*result)->setSubtype(subtype());
    }
    if (protocolValue) (*result)->setValue(std::move(protocolValue));
    return Response::OK();
  }

  Response preview(v8::Local<v8::Context> context, bool forEntry,
                   int& nameLimit, int& indexLimit, bool generatePreview,
                   std::unique_ptr<ObjectPreview>* preview) override {
    if (!forEntry) return Response::OK();
    *preview = ObjectPreview::create()
                   .setType(type())
                   .setDescription(
                       descriptionForPrimitiveType(context, v8Value(), kObject))
                   .setOverflow(false)
                   .setProperties(protocol::Array<PropertyPreview>::create())
                   .build();
    if (subtype().length()) (*preview)->setSubtype(subtype());
    return Response::OK();
  }

  Response propertyPreview(v8::Local<v8::Context> context, const String16& name,
                           std::unique_ptr<PropertyPreview>* result) override {
    *result = PropertyPreview::create().setName(name).setType(type()).build();
    String16 description =
        descriptionForPrimitiveType(context, v8Value(), kProperty);
    if (description.length()) (*result)->setValue(description);
    if (subtype().length()) (*result)->setSubtype(subtype());
    return Response::OK();
  }

 protected:
  v8::Local<v8::Value> m_value;
  String16 m_type;
  String16 m_subtype;
};

class NumberMirror : public ValueMirror {
 public:
  explicit NumberMirror(v8::Local<v8::Number> value) : m_value(value) {}
  v8::Local<v8::Value> v8Value() override { return m_value; }

 protected:
  Response object(v8::Local<v8::Context> context, bool forceValueType,
                  std::unique_ptr<RemoteObject>* result) override {
    bool unserializable = false;
    String16 descriptionValue = description(&unserializable);
    *result = RemoteObject::create()
                  .setType(RemoteObject::TypeEnum::Number)
                  .setDescription(descriptionValue)
                  .build();
    if (unserializable) {
      (*result)->setUnserializableValue(descriptionValue);
    } else {
      (*result)->setValue(protocol::FundamentalValue::create(m_value->Value()));
    }
    return Response::OK();
  }
  Response propertyPreview(v8::Local<v8::Context> context, const String16& name,
                           std::unique_ptr<PropertyPreview>* result) override {
    bool unserializable = false;
    *result = PropertyPreview::create()
                  .setName(name)
                  .setType(RemoteObject::TypeEnum::Number)
                  .setValue(description(&unserializable))
                  .build();
    return Response::OK();
  }
  Response preview(v8::Local<v8::Context> context, bool forEntry,
                   int& nameLimit, int& indexLimit, bool generatePreview,
                   std::unique_ptr<ObjectPreview>* preview) override {
    if (!forEntry) return Response::OK();
    bool unserializable = false;
    *preview = ObjectPreview::create()
                   .setType(RemoteObject::TypeEnum::Number)
                   .setDescription(description(&unserializable))
                   .setOverflow(false)
                   .setProperties(protocol::Array<PropertyPreview>::create())
                   .build();
    return Response::OK();
  }

 private:
  String16 description(bool* unserializable) {
    *unserializable = true;
    double rawValue = m_value->Value();
    if (std::isnan(rawValue)) return "NaN";
    if (rawValue == 0.0 && std::signbit(rawValue)) return "-0";
    if (std::isinf(rawValue)) {
      return std::signbit(rawValue) ? "-Infinity" : "Infinity";
    }
    *unserializable = false;
    return String16::fromDouble(rawValue);
  }

  v8::Local<v8::Number> m_value;
};

class BigIntMirror : public BaseValueMirror {
 public:
  explicit BigIntMirror(v8::Local<v8::Value> value)
      : BaseValueMirror(value.As<v8::BigInt>(),
                        RemoteObject::TypeEnum::Bigint) {}

 protected:
  Response object(v8::Local<v8::Context> context, bool forceValueType,
                  std::unique_ptr<RemoteObject>* result) override {
    String16 description =
        descriptionForPrimitiveType(context, v8Value(), kObject);
    *result = RemoteObject::create()
                  .setType(type())
                  .setUnserializableValue(description)
                  .setDescription(description)
                  .build();
    return Response::OK();
  }
};

class SymbolMirror : public BaseValueMirror {
 public:
  explicit SymbolMirror(v8::Local<v8::Value> value)
      : BaseValueMirror(value, RemoteObject::TypeEnum::Symbol) {}

 protected:
  Response object(v8::Local<v8::Context> context, bool forceValueType,
                  std::unique_ptr<RemoteObject>* result) override {
    if (forceValueType)
      return Response::Error("Object couldn't be returned by value");
    *result = RemoteObject::create()
                  .setType(type())
                  .setDescription(
                      descriptionForPrimitiveType(context, v8Value(), kObject))
                  .build();
    return Response::OK();
  }
};

class LocationMirror : public ValueMirror {
 public:
  static std::unique_ptr<LocationMirror> create(
      v8::Local<v8::Function> function) {
    return create(function, function->ScriptId(),
                  function->GetScriptLineNumber(),
                  function->GetScriptColumnNumber());
  }
  static std::unique_ptr<LocationMirror> createForGenerator(
      v8::Local<v8::Value> value) {
    v8::Local<v8::debug::GeneratorObject> generatorObject =
        v8::debug::GeneratorObject::Cast(value);
    if (!generatorObject->IsSuspended()) {
      return create(generatorObject->Function());
    }
    v8::Local<v8::debug::Script> script;
    if (!generatorObject->Script().ToLocal(&script)) return nullptr;
    v8::debug::Location suspendedLocation =
        generatorObject->SuspendedLocation();
    return create(value, script->Id(), suspendedLocation.GetLineNumber(),
                  suspendedLocation.GetColumnNumber());
  }

 protected:
  static std::unique_ptr<LocationMirror> create(v8::Local<v8::Value> value,
                                                int scriptId, int lineNumber,
                                                int columnNumber) {
    if (scriptId == v8::UnboundScript::kNoScriptId) return nullptr;
    if (lineNumber == v8::Function::kLineOffsetNotFound ||
        columnNumber == v8::Function::kLineOffsetNotFound) {
      return nullptr;
    }
    return std::unique_ptr<LocationMirror>(
        new LocationMirror(value, scriptId, lineNumber, columnNumber));
  }
  Response object(v8::Local<v8::Context> context, bool forceValueType,
                  std::unique_ptr<RemoteObject>* result) override {
    auto location = protocol::DictionaryValue::create();
    location->setString("scriptId", String16::fromInteger(m_scriptId));
    location->setInteger("lineNumber", m_lineNumber);
    location->setInteger("columnNumber", m_columnNumber);
    *result = RemoteObject::create()
                  .setType(RemoteObject::TypeEnum::Object)
                  .setSubtype("internal#location")
                  .setDescription("Object")
                  .setValue(std::move(location))
                  .build();
    return Response::OK();
  }
  Response propertyPreview(v8::Local<v8::Context> context, const String16& name,
                           std::unique_ptr<PropertyPreview>* result) override {
    return Response::OK();
  }
  v8::Local<v8::Value> v8Value() override { return m_value; }

 private:
  LocationMirror(v8::Local<v8::Value> value, int scriptId, int lineNumber,
                 int columnNumber)
      : m_value(value),
        m_scriptId(scriptId),
        m_lineNumber(lineNumber),
        m_columnNumber(columnNumber) {}

  v8::Local<v8::Value> m_value;
  int m_scriptId;
  int m_lineNumber;
  int m_columnNumber;
};

void internalPropertiesForGenerator(
    v8::Local<v8::Value> value,
    std::vector<InternalPropertyMirror>* properties) {
  auto location = LocationMirror::createForGenerator(value);
  if (location) {
    properties->emplace_back(InternalPropertyMirror{
        String16("[[GeneratorLocation]]"), std::move(location)});
  }
}

void internalPropertiesForFunction(
    v8::Local<v8::Context> context, v8::Local<v8::Function> function,
    std::vector<InternalPropertyMirror>* properties) {
  auto location = LocationMirror::create(function);
  if (location) {
    properties->emplace_back(InternalPropertyMirror{
        String16("[[FunctionLocation]]"), std::move(location)});
  }
  if (function->IsGeneratorFunction()) {
    properties->emplace_back(InternalPropertyMirror{
        String16("[[IsGenerator]]"),
        ValueMirror::create(context, v8::True(context->GetIsolate()))});
  }
}

void internalPropertiesForPreview(
    v8::Local<v8::Context> context, v8::Local<v8::Object> object,
    std::vector<InternalPropertyMirror>* properties) {
  std::unique_ptr<ValueMirror> primitiveValue;
  v8::Isolate* isolate = context->GetIsolate();
  if (object->IsBooleanObject()) {
    primitiveValue = ValueMirror::create(
        context,
        v8::Boolean::New(isolate, object.As<v8::BooleanObject>()->ValueOf()));
  } else if (object->IsNumberObject()) {
    primitiveValue.reset(new NumberMirror(
        v8::Number::New(isolate, object.As<v8::NumberObject>()->ValueOf())));
  } else if (object->IsStringObject()) {
    primitiveValue =
        ValueMirror::create(context, object.As<v8::StringObject>()->ValueOf());
  } else if (object->IsSymbolObject()) {
    primitiveValue.reset(
        new SymbolMirror(object.As<v8::SymbolObject>()->ValueOf()));
  } else if (object->IsBigIntObject()) {
    primitiveValue.reset(
        new BigIntMirror(object.As<v8::BigIntObject>()->ValueOf()));
  }
  if (primitiveValue) {
    properties->emplace_back(InternalPropertyMirror{
        String16("[[PrimitiveValue]]"), std::move(primitiveValue)});
  }
  if (object->IsPromise()) {
    v8::Local<v8::Promise> promise = object.As<v8::Promise>();
    if (promise->State() == v8::Promise::kPending) {
      properties->emplace_back(InternalPropertyMirror{
          String16("[[PromiseStatus]]"),
          ValueMirror::create(context, toV8String(isolate, "pending"))});
    } else {
      properties->emplace_back(InternalPropertyMirror{
          String16("[[PromiseStatus]]"),
          ValueMirror::create(context,
                              promise->State() == v8::Promise::kFulfilled
                                  ? toV8String(isolate, "resolved")
                                  : toV8String(isolate, "rejected"))});
      std::unique_ptr<ValueMirror> wrapper =
          ValueMirror::create(context, promise->Result());
      if (wrapper) {
        properties->emplace_back(InternalPropertyMirror{
            String16("[[PromiseValue]]"), std::move(wrapper)});
      }
    }
  }
  if (object->IsGeneratorObject()) {
    v8::Local<v8::debug::GeneratorObject> generator =
        v8::debug::GeneratorObject::Cast(object);
    String16 status = "suspended";
    if (generator->IsClosed()) {
      status = "closed";
    } else if (generator->IsExecuting()) {
      status = "running";
    }
    properties->emplace_back(InternalPropertyMirror{
        String16("[[GeneratorStatus]]"),
        ValueMirror::create(context, toV8String(isolate, status))});
  }
}

Response internalPropertiesForObject(
    V8Debugger* debugger, v8::Local<v8::Context> context,
    v8::Local<v8::Object> object, std::vector<InternalPropertyMirror>* result) {
  v8::Local<v8::Array> properties;
  if (debugger->internalProperties(context, object).ToLocal(&properties)) {
    for (uint32_t i = 0; i < properties->Length(); i += 2) {
      v8::Local<v8::Value> name;
      if (!properties->Get(context, i).ToLocal(&name) || !name->IsString()) {
        return Response::InternalError();
      }
      v8::Local<v8::Value> value;
      if (!properties->Get(context, i + 1).ToLocal(&value)) {
        return Response::InternalError();
      }
      auto wrapper = ValueMirror::create(context, value);
      if (wrapper) {
        result->emplace_back(InternalPropertyMirror{
            toProtocolStringWithTypeCheck(context->GetIsolate(), name),
            std::move(wrapper)});
      }
    }
  }
  return Response::OK();
}

class FunctionMirror : public ValueMirror {
 public:
  explicit FunctionMirror(v8::Local<v8::Value> value)
      : m_value(value.As<v8::Function>()) {}

 protected:
  v8::Local<v8::Value> v8Value() override { return m_value; }

  Response object(v8::Local<v8::Context> context, bool forceValueType,
                  std::unique_ptr<RemoteObject>* result) override {
    if (forceValueType) {
      std::unique_ptr<protocol::Value> protocolValue;
      Response response = toProtocolValue(context, m_value, &protocolValue);
      if (!response.isSuccess()) return response;
      *result = RemoteObject::create()
                    .setType(RemoteObject::TypeEnum::Function)
                    .setValue(std::move(protocolValue))
                    .build();
    } else {
      v8::Local<v8::String> description;
      if (!m_value->ToString(context).ToLocal(&description)) {
        return Response::InternalError();
      }
      *result = RemoteObject::create()
                    .setType(RemoteObject::TypeEnum::Function)
                    .setClassName(toProtocolStringWithTypeCheck(
                        context->GetIsolate(), m_value->GetConstructorName()))
                    .setDescription(
                        toProtocolString(context->GetIsolate(), description))
                    .build();
    }
    return Response::OK();
  }

  Response propertyPreview(v8::Local<v8::Context> context, const String16& name,
                           std::unique_ptr<PropertyPreview>* result) override {
    *result = PropertyPreview::create()
                  .setName(name)
                  .setType(RemoteObject::TypeEnum::Function)
                  .setValue(String16())
                  .build();
    return Response::OK();
  }
  Response preview(v8::Local<v8::Context> context, bool forEntry,
                   int& nameLimit, int& indexLimit, bool generatePreview,
                   std::unique_ptr<ObjectPreview>* preview) override {
    if (!forEntry) return Response::OK();
    v8::Local<v8::String> description;
    if (!m_value->ToString(context).ToLocal(&description)) {
      return Response::InternalError();
    }
    *preview = ObjectPreview::create()
                   .setType(RemoteObject::TypeEnum::Function)
                   .setDescription(
                       toProtocolString(context->GetIsolate(), description))
                   .setOverflow(false)
                   .setProperties(protocol::Array<PropertyPreview>::create())
                   .build();
    return Response::OK();
  }
  Response internalProperties(
      V8Debugger* debugger, v8::Local<v8::Context> context,
      std::vector<InternalPropertyMirror>* result) override {
    internalPropertiesForFunction(context, m_value.As<v8::Function>(), result);
    return internalPropertiesForObject(debugger, context, m_value, result);
  }

 private:
  v8::Local<v8::Function> m_value;
};

struct EntryMirror {
  std::unique_ptr<ValueMirror> key;
  std::unique_ptr<ValueMirror> value;

  static bool collect(v8::Local<v8::Context> context,
                      v8::Local<v8::Object> object, size_t limit,
                      bool* overflow, std::vector<EntryMirror>* mirrors) {
    bool isKeyValue = false;
    v8::Local<v8::Array> entries;
    if (!object->PreviewEntries(&isKeyValue).ToLocal(&entries)) return false;
    for (uint32_t i = 0; i < entries->Length(); i += isKeyValue ? 2 : 1) {
      v8::Local<v8::Value> tmp;

      std::unique_ptr<ValueMirror> keyMirror;
      if (isKeyValue && entries->Get(context, i).ToLocal(&tmp)) {
        keyMirror = ValueMirror::create(context, tmp);
      }
      std::unique_ptr<ValueMirror> valueMirror;
      if (entries->Get(context, isKeyValue ? i + 1 : i).ToLocal(&tmp)) {
        valueMirror = ValueMirror::create(context, tmp);
      } else {
        continue;
      }
      if (mirrors->size() == limit) {
        *overflow = true;
        return true;
      }
      mirrors->emplace_back(
          EntryMirror{std::move(keyMirror), std::move(valueMirror)});
    }
    return mirrors->size() > 0;
  }
};

class ObjectMirror : public BaseValueMirror {
 public:
  ObjectMirror(v8::Local<v8::Value> value, const String16& description)
      : BaseValueMirror(value, RemoteObject::TypeEnum::Object),
        m_description(description) {}
  ObjectMirror(v8::Local<v8::Value> value, const String16& subtype,
               const String16& description)
      : BaseValueMirror(value, RemoteObject::TypeEnum::Object, subtype),
        m_description(description) {}

 protected:
  v8::MaybeLocal<v8::Object> valueForPreview() {
    if (subtype() == RemoteObject::SubtypeEnum::Proxy) {
      v8::Local<v8::Value> target = v8Value().As<v8::Proxy>()->GetTarget();
      if (target->IsObject()) return target.As<v8::Object>();
      return v8::MaybeLocal<v8::Object>();
    }
    if (v8Value()->IsObject()) return v8Value().As<v8::Object>();
    return v8::MaybeLocal<v8::Object>();
  }

  Response object(v8::Local<v8::Context> context, bool forceValueType,
                  std::unique_ptr<RemoteObject>* result) override {
    if (forceValueType) {
      std::unique_ptr<protocol::Value> protocolValue;
      Response response = toProtocolValue(context, m_value, &protocolValue);
      if (!response.isSuccess()) return response;
      *result = RemoteObject::create()
                    .setType(type())
                    .setValue(std::move(protocolValue))
                    .build();
    } else {
      String16 className = toProtocolStringWithTypeCheck(
          context->GetIsolate(),
          v8Value().As<v8::Object>()->GetConstructorName());
      *result = RemoteObject::create()
                    .setType(type())
                    .setClassName(className)
                    .setDescription(m_description)
                    .build();
      if (subtype().length()) (*result)->setSubtype(subtype());
    }
    return Response::OK();
  }

  void propertyPreviews(v8::Local<v8::Context> context,
                        bool accessorsAsPropertiesOnly,
                        bool generateValuePreview, int& nameLimit,
                        int& indexLimit, v8::Local<v8::Set> added,
                        bool* overflow,
                        protocol::Array<PropertyPreview>* properties) override {
    DCHECK(!*overflow);
    v8::Isolate* isolate = context->GetIsolate();
    v8::Local<v8::Object> object;
    if (!valueForPreview().ToLocal(&object)) return;
    v8::MicrotasksScope microtasksScope(
        isolate, v8::MicrotasksScope::kDoNotRunMicrotasks);
    bool isArray = subtype() == RemoteObject::SubtypeEnum::Array;
    bool isStringObject = object->IsStringObject();
    std::vector<v8::debug::PropertyDescriptor> descriptors;
    if (v8::debug::GetOwnPropertyDescriptors(object, &descriptors)) {
      bool enumerableOder[] = {true, false};
      for (bool enumerable : enumerableOder) {
        for (size_t i = 0; i < descriptors.size() && !*overflow; ++i) {
          if (descriptors[i].enumerable != enumerable) {
            continue;
          }
          if (added->Has(context, descriptors[i].name).FromMaybe(true)) {
            continue;
          }
          if (added->Add(context, descriptors[i].name).IsEmpty()) continue;
          String16 name = descriptionForPrimitiveType(
              context, descriptors[i].name, kProperty);
          if (isArray && name == "length") continue;
          if (isStringObject &&
              (descriptors[i].is_array_index || name == "length")) {
            continue;
          }
          v8::Local<v8::Value> value;
          v8::Local<v8::Value> get;
          v8::Local<v8::Value> set;
          bool hasValue = descriptors[i].value.ToLocal(&value);
          bool hasGet = descriptors[i].get.ToLocal(&get) && get->IsFunction();
          bool hasSet = descriptors[i].set.ToLocal(&set) && set->IsFunction();
          bool isNativeGetter =
              static_cast<int>(descriptors[i].native_accessor_flags) &
              static_cast<int>(v8::debug::NativeAccessorType::HasGetter);
          bool accessorFormattedAsProperty = false;
          if (!hasValue && hasGet && hasSet &&
              clientFor(context)->formatAccessorsAsProperties(object)) {
            hasValue = get.As<v8::Function>()
                           ->Call(context, object, 0, nullptr)
                           .ToLocal(&value);
            if (hasValue) accessorFormattedAsProperty = true;
          }
          if (accessorsAsPropertiesOnly && !accessorFormattedAsProperty)
            continue;
          std::unique_ptr<PropertyPreview> preview;
          std::unique_ptr<ObjectPreview> valuePreview;
          if (hasValue) {
            auto mirror = ValueMirror::create(context, value);
            if (mirror) mirror->propertyPreview(context, name, &preview);
            if (generateValuePreview) {
              int nameLimit = 5;
              int indexLimit = 100;
              mirror->preview(context, false, nameLimit, indexLimit, false,
                              &valuePreview);
            }
          } else if (hasGet || isNativeGetter) {
            preview = PropertyPreview::create()
                          .setName(name)
                          .setType(PropertyPreview::TypeEnum::Accessor)
                          .build();
          }
          if (!preview) continue;
          int& limit = descriptors[i].is_array_index ? indexLimit : nameLimit;
          if (limit-- == 0) {
            *overflow = true;
          } else {
            if (valuePreview) preview->setValuePreview(std::move(valuePreview));
            properties->addItem(std::move(preview));
          }
        }
      }
    }
  }

  Response preview(v8::Local<v8::Context> context, bool forEntry,
                   int& nameLimit, int& indexLimit, bool generatePreview,
                   std::unique_ptr<ObjectPreview>* result) override {
    std::unique_ptr<protocol::Array<PropertyPreview>> properties =
        protocol::Array<PropertyPreview>::create();
    std::unique_ptr<protocol::Array<EntryPreview>> entriesPreview;
    bool overflow = false;

    v8::Local<v8::Object> objectForPreview;
    if (valueForPreview().ToLocal(&objectForPreview)) {
      std::vector<InternalPropertyMirror> internalProperties;
      internalPropertiesForPreview(context, objectForPreview,
                                   &internalProperties);
      for (size_t i = 0; i < internalProperties.size(); ++i) {
        std::unique_ptr<PropertyPreview> propertyPreview;
        internalProperties[i].value->propertyPreview(
            context, internalProperties[i].name, &propertyPreview);
        if (propertyPreview) {
          nameLimit--;
          properties->addItem(std::move(propertyPreview));
        }
      }

      v8::Local<v8::Set> added = v8::Set::New(context->GetIsolate());
      propertyPreviews(context, false, generatePreview, nameLimit, indexLimit,
                       added, &overflow, properties.get());
      v8::Local<v8::Value> current = objectForPreview;
      while (!overflow && current->IsObject()) {
        current = current.As<v8::Object>()->GetPrototype();
        auto mirror = ValueMirror::create(context, current);
        if (!mirror) break;
        mirror->propertyPreviews(context, true, generatePreview, nameLimit,
                                 indexLimit, added, &overflow,
                                 properties.get());
      }

      std::vector<EntryMirror> entries;
      if (EntryMirror::collect(context, objectForPreview, 5, &overflow,
                               &entries)) {
        if (forEntry) {
          overflow = true;
        } else {
          entriesPreview = protocol::Array<EntryPreview>::create();
          for (const auto& entry : entries) {
            std::unique_ptr<ObjectPreview> valuePreview;
            entry.value->preview(context, true, nameLimit, indexLimit,
                                 generatePreview, &valuePreview);
            if (!valuePreview) continue;
            std::unique_ptr<ObjectPreview> keyPreview;
            if (entry.key) {
              entry.key->preview(context, true, nameLimit, indexLimit,
                                 generatePreview, &keyPreview);
              if (!keyPreview) continue;
            }
            std::unique_ptr<EntryPreview> entryPreview =
                EntryPreview::create()
                    .setValue(std::move(valuePreview))
                    .build();
            if (keyPreview) entryPreview->setKey(std::move(keyPreview));
            entriesPreview->addItem(std::move(entryPreview));
          }
        }
      }
    }

    for (size_t i = 0; i < properties->length(); ++i) {
      PropertyPreview* property = properties->get(i);
      if (property->hasValue()) {
        const size_t maxLength = 100;
        String16 value = property->getValue(String16());
        if (value.length() > maxLength) {
          UChar ellipsis = static_cast<UChar>(0x2026);
          property->setValue(String16::concat(
              value.substring(0, maxLength / 2), String16(&ellipsis, 1),
              value.substring(value.length() - maxLength / 2 + 1)));
        }
      }
    }

    *result = ObjectPreview::create()
                  .setType(type())
                  .setDescription(m_description)
                  .setOverflow(overflow)
                  .setProperties(std::move(properties))
                  .build();
    if (subtype().length()) (*result)->setSubtype(subtype());
    if (entriesPreview) (*result)->setEntries(std::move(entriesPreview));
    return Response::OK();
  }

  Response propertyPreview(v8::Local<v8::Context> context, const String16& name,
                           std::unique_ptr<PropertyPreview>* result) override {
    *result = PropertyPreview::create()
                  .setName(name)
                  .setType(type())
                  .setValue(m_description)
                  .build();
    if (subtype().length()) (*result)->setSubtype(subtype());
    return Response::OK();
  }

  Response internalProperties(
      V8Debugger* debugger, v8::Local<v8::Context> context,
      std::vector<InternalPropertyMirror>* result) override {
    if (subtype() == RemoteObject::SubtypeEnum::Generator) {
      internalPropertiesForGenerator(v8Value(), result);
    }
    if (v8Value()->IsObject()) {
      return internalPropertiesForObject(debugger, context,
                                         v8Value().As<v8::Object>(), result);
    }
    return Response::OK();
  }

 private:
  String16 m_description;
};

bool isArrayLike(v8::Local<v8::Context> context, v8::Local<v8::Value> value,
                 size_t* length) {
  if (!value->IsObject()) return false;
  v8::Isolate* isolate = context->GetIsolate();
  v8::Local<v8::Object> object = value.As<v8::Object>();
  v8::Local<v8::Value> spliceValue;
  if (!object->GetRealNamedProperty(context, toV8String(isolate, "splice"))
           .ToLocal(&spliceValue) ||
      !spliceValue->IsFunction()) {
    return false;
  }
  v8::Local<v8::Value> lengthDescriptorValue;
  if (!object->GetOwnPropertyDescriptor(context, toV8String(isolate, "length"))
           .ToLocal(&lengthDescriptorValue) ||
      !lengthDescriptorValue->IsObject()) {
    return false;
  }
  v8::Local<v8::Value> lengthValue;
  if (!v8::Local<v8::Object>::Cast(lengthDescriptorValue)
           ->Get(context, toV8String(isolate, "value"))
           .ToLocal(&lengthValue) ||
      !lengthValue->IsUint32()) {
    return false;
  }
  *length = v8::Local<v8::Uint32>::Cast(lengthValue)->Value();
  return true;
}

class ClientObjectMirror : public ObjectMirror {
 public:
  ClientObjectMirror(v8::Local<v8::Context> context, v8::Local<v8::Value> value,
                     const String16& clientSubtype)
      : ObjectMirror(value.As<v8::Object>(), clientSubtype,
                     descriptionForObject(context->GetIsolate(),
                                          value.As<v8::Object>())),
        m_clientSubtype(clientSubtype) {}

  static bool Is(v8::Local<v8::Context> context, v8::Local<v8::Value> value,
                 String16* clientSubtype) {
    if (!value->IsObject() && !value->IsUndefined()) return false;
    std::unique_ptr<StringBuffer> subtype =
        clientFor(context)->valueSubtype(value);
    if (subtype) {
      *clientSubtype = toString16(subtype->string());
      return true;
    }
    return false;
  }

 private:
  String16 m_clientSubtype;
};
}  // anonymous namespace

ValueMirror::ValueMirror() = default;
ValueMirror::~ValueMirror() = default;

Response ValueMirror::internalProperties(V8Debugger*, v8::Local<v8::Context>,
                                         std::vector<InternalPropertyMirror>*) {
  return Response::OK();
}

namespace {
void nativeGetterCallback(const v8::FunctionCallbackInfo<v8::Value>& info) {
  v8::Local<v8::Object> data = info.Data().As<v8::Object>();
  v8::Isolate* isolate = info.GetIsolate();
  v8::Local<v8::Context> context = isolate->GetCurrentContext();
  v8::Local<v8::Value> name;
  if (!data->GetRealNamedProperty(context, toV8String(isolate, "name"))
           .ToLocal(&name)) {
    return;
  }
  v8::Local<v8::Value> object;
  if (!data->GetRealNamedProperty(context, toV8String(isolate, "object"))
           .ToLocal(&object) ||
      !object->IsObject()) {
    return;
  }
  v8::Local<v8::Value> value;
  if (!object.As<v8::Object>()->Get(context, name).ToLocal(&value)) return;
  info.GetReturnValue().Set(value);
}

std::unique_ptr<ValueMirror> nativeGetter(v8::Local<v8::Context> context,
                                          v8::Local<v8::Value> object,
                                          v8::Local<v8::Name> name) {
  v8::Isolate* isolate = context->GetIsolate();
  v8::TryCatch tryCatch(isolate);

  v8::Local<v8::Object> data = v8::Object::New(isolate);
  if (data->Set(context, toV8String(isolate, "name"), name).IsNothing()) {
    return nullptr;
  }
  if (data->Set(context, toV8String(isolate, "object"), object).IsNothing()) {
    return nullptr;
  }

  v8::Local<v8::Function> function;
  if (!v8::Function::New(context, nativeGetterCallback, data, 0,
                         v8::ConstructorBehavior::kThrow)
           .ToLocal(&function)) {
    return nullptr;
  }
  return ValueMirror::create(context, function);
}

void nativeSetterCallback(const v8::FunctionCallbackInfo<v8::Value>& info) {
  if (info.Length() < 1) return;
  v8::Local<v8::Object> data = info.Data().As<v8::Object>();
  v8::Isolate* isolate = info.GetIsolate();
  v8::Local<v8::Context> context = isolate->GetCurrentContext();
  v8::Local<v8::Value> name;
  if (!data->GetRealNamedProperty(context, toV8String(isolate, "name"))
           .ToLocal(&name)) {
    return;
  }
  v8::Local<v8::Value> object;
  if (!data->GetRealNamedProperty(context, toV8String(isolate, "object"))
           .ToLocal(&object) ||
      !object->IsObject()) {
    return;
  }
  v8::Local<v8::Value> value;
  if (!object.As<v8::Object>()->Set(context, name, info[0]).IsNothing()) return;
}

std::unique_ptr<ValueMirror> nativeSetter(v8::Local<v8::Context> context,
                                          v8::Local<v8::Value> object,
                                          v8::Local<v8::Name> name) {
  v8::Isolate* isolate = context->GetIsolate();
  v8::TryCatch tryCatch(isolate);

  v8::Local<v8::Object> data = v8::Object::New(isolate);
  if (data->Set(context, toV8String(isolate, "name"), name).IsNothing()) {
    return nullptr;
  }
  if (data->Set(context, toV8String(isolate, "object"), object).IsNothing()) {
    return nullptr;
  }

  v8::Local<v8::Function> function;
  if (!v8::Function::New(context, nativeSetterCallback, data, 1,
                         v8::ConstructorBehavior::kThrow)
           .ToLocal(&function)) {
    return nullptr;
  }
  return ValueMirror::create(context, function);
}

bool doesAttributeHaveObservableSideEffectOnGet(v8::Local<v8::Context> context,
                                                v8::Local<v8::Object> object,
                                                v8::Local<v8::Name> name) {
  if (!name->IsString()) return false;
  v8::Isolate* isolate = context->GetIsolate();
  if (!name.As<v8::String>()->StringEquals(toV8String(isolate, "body"))) {
    return false;
  }

  v8::TryCatch tryCatch(isolate);
  v8::Local<v8::Value> request;
  if (context->Global()
          ->GetRealNamedProperty(context, toV8String(isolate, "Request"))
          .ToLocal(&request)) {
    if (request->IsObject() &&
        object->InstanceOf(context, request.As<v8::Object>())
            .FromMaybe(false)) {
      return true;
    }
  }
  if (tryCatch.HasCaught()) tryCatch.Reset();

  v8::Local<v8::Value> response;
  if (context->Global()
          ->GetRealNamedProperty(context, toV8String(isolate, "Response"))
          .ToLocal(&response)) {
    if (response->IsObject() &&
        object->InstanceOf(context, response.As<v8::Object>())
            .FromMaybe(false)) {
      return true;
    }
  }
  return false;
}
template <typename ArrayView, typename ArrayBuffer>
void addTypedArrayView(v8::Local<v8::Context> context,
                       v8::Local<ArrayBuffer> buffer, size_t length,
                       const char* name,
                       std::vector<PropertyMirror>* properties) {
  properties->emplace_back(PropertyMirror{
      String16(name), false, false, false, true, false,
      ValueMirror::create(context, ArrayView::New(buffer, 0, length)), nullptr,
      nullptr, nullptr, nullptr});
}

template <typename ArrayBuffer>
void addTypedArrayViews(v8::Local<v8::Context> context,
                        v8::Local<ArrayBuffer> buffer,
                        std::vector<PropertyMirror>* properties) {
  size_t length = buffer->ByteLength();
  addTypedArrayView<v8::Int8Array>(context, buffer, length, "[[Int8Array]]",
                                   properties);
  addTypedArrayView<v8::Uint8Array>(context, buffer, length, "[[Uint8Array]]",
                                    properties);
  if (buffer->ByteLength() % 2 == 0) {
    addTypedArrayView<v8::Int16Array>(context, buffer, length / 2,
                                      "[[Int16Array]]", properties);
  }
  if (buffer->ByteLength() % 4 == 0) {
    addTypedArrayView<v8::Int32Array>(context, buffer, length / 4,
                                      "[[Int32Array]]", properties);
  }
}

}  // anonymous namespace

bool ValueMirror::getProperties(v8::Local<v8::Context> context,
                                v8::Local<v8::Object> object,
                                bool ownProperties, bool accessorPropertiesOnly,
                                std::vector<PropertyMirror>* properties) {
  std::vector<PropertyMirror> output;
  v8::Isolate* isolate = context->GetIsolate();
  v8::Local<v8::Set> set = v8::Set::New(isolate);

  v8::Local<v8::Value> current = object;
  v8::Local<v8::Value> type = v8InternalValueTypeFrom(context, object);
  String16 internalType = toProtocolStringWithTypeCheck(isolate, type);
  if (internalType == "internal#scope") {
    if (!object->Get(context, toV8String(isolate, "object"))
             .ToLocal(&current)) {
      return false;
    }
  }
  bool shouldSkipOwnLength = internalType == "internal#scopeList";

  bool isOwn = true;
  for (; !current->IsProxy() && current->IsObject();
       current = ownProperties ? v8::Undefined(isolate).As<v8::Value>()
                               : current.As<v8::Object>()->GetPrototype()) {
    v8::Local<v8::Object> currentObject = current.As<v8::Object>();
    if (currentObject->IsTypedArray() &&
        currentObject.As<v8::TypedArray>()->Length() > 500000) {
      continue;
    }
    std::vector<v8::debug::PropertyDescriptor> descriptors;
    if (!v8::debug::GetOwnPropertyDescriptors(currentObject, &descriptors)) {
      return false;
    }
    if (currentObject->IsArrayBuffer() && isOwn) {
      addTypedArrayViews(context, currentObject.As<v8::ArrayBuffer>(),
                         properties);
    }
    if (currentObject->IsSharedArrayBuffer() && isOwn) {
      addTypedArrayViews(context, currentObject.As<v8::SharedArrayBuffer>(),
                         properties);
    }
    for (const v8::debug::PropertyDescriptor& descriptor : descriptors) {
      v8::Maybe<bool> result = set->Has(context, descriptor.name);
      if (result.IsNothing()) return false;
      if (result.FromJust()) continue;
      if (!set->Add(context, descriptor.name).ToLocal(&set)) return false;

      String16 name;
      std::unique_ptr<ValueMirror> symbolMirror;
      if (descriptor.name->IsString()) {
        name = toProtocolString(isolate, descriptor.name.As<v8::String>());
      } else {
        v8::Local<v8::Symbol> symbol = descriptor.name.As<v8::Symbol>();
        v8::Local<v8::Value> symbolName = symbol->Name();
        name = String16::concat(
            "Symbol(",
            symbolName->IsString()
                ? toProtocolString(isolate, symbolName.As<v8::String>())
                : String16(),
            ')');
        symbolMirror = ValueMirror::create(context, symbol);
      }

      if (isOwn && shouldSkipOwnLength && name == "length") continue;

      std::unique_ptr<ValueMirror> valueMirror;
      std::unique_ptr<ValueMirror> getterMirror;
      std::unique_ptr<ValueMirror> setterMirror;
      std::unique_ptr<ValueMirror> exceptionMirror;

      v8::Local<v8::Value> exception;
      bool isAccessorProperty = false;
      if (descriptor.exception.ToLocal(&exception)) {
        if (accessorPropertiesOnly) continue;
        exceptionMirror = ValueMirror::create(context, exception);
      } else {
        int nativeAccessorFlags = descriptor.native_accessor_flags;
        if (nativeAccessorFlags) {
          if (nativeAccessorFlags &
              static_cast<int>(v8::debug::NativeAccessorType::HasGetter)) {
            getterMirror = nativeGetter(context, current, descriptor.name);
          }
          if (nativeAccessorFlags &
              static_cast<int>(v8::debug::NativeAccessorType::HasSetter)) {
            setterMirror = nativeSetter(context, current, descriptor.name);
          }
          isAccessorProperty = getterMirror || setterMirror;
        } else {
          v8::Local<v8::Value> value;
          if (descriptor.value.ToLocal(&value)) {
            valueMirror = ValueMirror::create(context, value);
          }
          v8::Local<v8::Value> get;
          if (descriptor.get.ToLocal(&get)) {
            getterMirror = ValueMirror::create(context, get);
          }
          v8::Local<v8::Value> set;
          if (descriptor.set.ToLocal(&set)) {
            setterMirror = ValueMirror::create(context, set);
          }
          isAccessorProperty = getterMirror || setterMirror;
          bool isSymbolDescription =
              object->IsSymbol() && name == "description";
          if (isSymbolDescription ||
              (isAccessorProperty &&
               clientFor(context)->formatAccessorsAsProperties(currentObject) &&
               !doesAttributeHaveObservableSideEffectOnGet(
                   context, currentObject, descriptor.name))) {
            isOwn = true;
            setterMirror = nullptr;
            getterMirror = nullptr;
            v8::TryCatch tryCatch(isolate);
            if (currentObject->Get(context, descriptor.name).ToLocal(&value)) {
              valueMirror = ValueMirror::create(context, value);
            } else {
              exceptionMirror =
                  ValueMirror::create(context, tryCatch.Exception());
            }
          }
        }
      }
      if (accessorPropertiesOnly && !isAccessorProperty) continue;
      properties->emplace_back(
          PropertyMirror{name, descriptor.writable, descriptor.configurable,
                         descriptor.enumerable, isOwn,
                         descriptor.is_array_index, std::move(valueMirror),
                         std::move(getterMirror), std::move(setterMirror),
                         std::move(symbolMirror), std::move(exceptionMirror)});
    }
    isOwn = false;
  }
  if (ownProperties && !object->IsProxy() && !accessorPropertiesOnly) {
    v8::Local<v8::Value> prototype = object->GetPrototype();
    if (prototype->IsObject()) {
      properties->emplace_back(
          PropertyMirror{String16("__proto__"), true, true, false, true, false,
                         ValueMirror::create(context, prototype), nullptr,
                         nullptr, nullptr, nullptr});
    }
  }
  return true;
}

bool ValueMirror::getPropertiesForPreview(
    v8::Local<v8::Context> context, v8::Local<v8::Object> object,
    int& nameLimit, int& indexLimit, bool* overflow,
    std::vector<PropertyMirror>* properties) {
  std::vector<PropertyMirror> mirrors;
  if (!getProperties(context, object, false, false, &mirrors)) return false;
  // own, enumerable,
  // own, not enumerable
  // enumerable
  // not enumerable
  for (const PropertyMirror& mirror : mirrors) {
    // if (mirror.isOwn && mirror.enumerable) {
    // }
  }
  for (const PropertyMirror& mirror : mirrors) {
    // if (mirror.isOwn && !mirror.enumerable) {
    // }
  }
  for (const PropertyMirror& mirror : mirrors) {
    // if (!mirror.isOwn && mirror.enumerable) {
    // }
  }
  for (const PropertyMirror& mirror : mirrors) {
    // if (!mirror.isOwn && !mirror.enumerable) {
    // }
  }
  return false;
}

void ValueMirror::propertyPreviews(v8::Local<v8::Context> context,
                                   bool accessorsAsPropertiesOnly,
                                   bool generateValuePreview, int& nameLimit,
                                   int& indexLimit, v8::Local<v8::Set>,
                                   bool* overflow,
                                   protocol::Array<PropertyPreview>* result) {}

std::unique_ptr<ValueMirror> ValueMirror::create(v8::Local<v8::Context> context,
                                                 v8::Local<v8::Value> value) {
  if (value->IsNull()) {
    return v8::base::make_unique<BaseValueMirror>(
        value, RemoteObject::TypeEnum::Object, RemoteObject::SubtypeEnum::Null);
  }
  if (value->IsBoolean()) {
    return v8::base::make_unique<BaseValueMirror>(
        value, RemoteObject::TypeEnum::Boolean);
  }
  if (value->IsNumber()) {
    return v8::base::make_unique<NumberMirror>(value.As<v8::Number>());
  }
  v8::Isolate* isolate = context->GetIsolate();
  if (value->IsString()) {
    return v8::base::make_unique<BaseValueMirror>(
        value, RemoteObject::TypeEnum::String);
  }
  if (value->IsBigInt()) {
    return v8::base::make_unique<BigIntMirror>(value);
  }
  if (value->IsSymbol()) {
    return v8::base::make_unique<SymbolMirror>(value);
  }
  String16 clientSubtype;
  if (ClientObjectMirror::Is(context, value, &clientSubtype)) {
    return std::unique_ptr<ClientObjectMirror>(
        new ClientObjectMirror(context, value, clientSubtype));
  }
  if (value->IsUndefined()) {
    return v8::base::make_unique<BaseValueMirror>(
        value, RemoteObject::TypeEnum::Undefined);
  }
  if (value->IsRegExp()) {
    return v8::base::make_unique<ObjectMirror>(
        value, RemoteObject::SubtypeEnum::Regexp,
        descriptionForRegExp(isolate, value.As<v8::RegExp>()));
  }
  if (value->IsFunction()) {
    return v8::base::make_unique<FunctionMirror>(value);
  }
  if (value->IsProxy()) {
    return v8::base::make_unique<ObjectMirror>(
        value.As<v8::Proxy>(), RemoteObject::SubtypeEnum::Proxy, "Proxy");
  }
  if (value->IsDate()) {
    return v8::base::make_unique<ObjectMirror>(
        value, RemoteObject::SubtypeEnum::Date,
        descriptionForDate(context, value.As<v8::Date>()));
  }
  if (value->IsPromise()) {
    v8::Local<v8::Promise> promise = value.As<v8::Promise>();
    return v8::base::make_unique<ObjectMirror>(
        promise, RemoteObject::SubtypeEnum::Promise,
        descriptionForObject(isolate, promise));
  }
  if (value->IsNativeError()) {
    return v8::base::make_unique<ObjectMirror>(
        value, RemoteObject::SubtypeEnum::Error,
        descriptionForError(context, value.As<v8::Object>()));
  }
  if (value->IsMap()) {
    v8::Local<v8::Map> map = value.As<v8::Map>();
    return v8::base::make_unique<ObjectMirror>(
        value, RemoteObject::SubtypeEnum::Map,
        descriptionForCollection(isolate, map, map->Size()));
  }
  if (value->IsSet()) {
    v8::Local<v8::Set> set = value.As<v8::Set>();
    return v8::base::make_unique<ObjectMirror>(
        value, RemoteObject::SubtypeEnum::Set,
        descriptionForCollection(isolate, set, set->Size()));
  }
  if (value->IsWeakMap()) {
    return v8::base::make_unique<ObjectMirror>(
        value.As<v8::Object>(), RemoteObject::SubtypeEnum::Weakmap,
        descriptionForObject(isolate, value.As<v8::Object>()));
  }
  if (value->IsWeakSet()) {
    return v8::base::make_unique<ObjectMirror>(
        value.As<v8::Object>(), RemoteObject::SubtypeEnum::Weakset,
        descriptionForObject(isolate, value.As<v8::Object>()));
  }
  if (value->IsMapIterator() || value->IsSetIterator()) {
    return v8::base::make_unique<ObjectMirror>(
        value.As<v8::Object>(), RemoteObject::SubtypeEnum::Iterator,
        descriptionForObject(isolate, value.As<v8::Object>()));
  }
  if (value->IsGeneratorObject()) {
    v8::Local<v8::Object> object = value.As<v8::Object>();
    return v8::base::make_unique<ObjectMirror>(
        object, RemoteObject::SubtypeEnum::Generator,
        descriptionForObject(isolate, object));
  }
  if (value->IsTypedArray()) {
    v8::Local<v8::TypedArray> array = value.As<v8::TypedArray>();
    return v8::base::make_unique<ObjectMirror>(
        value, RemoteObject::SubtypeEnum::Typedarray,
        descriptionForCollection(isolate, array, array->Length()));
  }
  if (value->IsArrayBuffer()) {
    v8::Local<v8::ArrayBuffer> buffer = value.As<v8::ArrayBuffer>();
    return v8::base::make_unique<ObjectMirror>(
        value, RemoteObject::SubtypeEnum::Arraybuffer,
        descriptionForCollection(isolate, buffer, buffer->ByteLength()));
  }
  if (value->IsSharedArrayBuffer()) {
    v8::Local<v8::SharedArrayBuffer> buffer = value.As<v8::SharedArrayBuffer>();
    return v8::base::make_unique<ObjectMirror>(
        value, RemoteObject::SubtypeEnum::Arraybuffer,
        descriptionForCollection(isolate, buffer, buffer->ByteLength()));
  }
  if (value->IsDataView()) {
    v8::Local<v8::DataView> view = value.As<v8::DataView>();
    return v8::base::make_unique<ObjectMirror>(
        value, RemoteObject::SubtypeEnum::Dataview,
        descriptionForCollection(isolate, view, view->ByteLength()));
  }
  String16 internalType;
  if (value->IsObject()) {
    v8::Local<v8::Value> type =
        v8InternalValueTypeFrom(context, v8::Local<v8::Object>::Cast(value));
    internalType = toProtocolStringWithTypeCheck(isolate, type);
  }
  if (value->IsArray() && internalType == "internal#scopeList") {
    return v8::base::make_unique<ObjectMirror>(
        value, internalType, descriptionForScopeList(value.As<v8::Array>()));
  }
  if (value->IsObject() && internalType == "internal#entry") {
    return v8::base::make_unique<ObjectMirror>(
        value, internalType,
        descriptionForEntry(context, value.As<v8::Object>()));
  }
  if (value->IsObject() && internalType == "internal#scope") {
    return v8::base::make_unique<ObjectMirror>(
        value, internalType,
        descriptionForScope(context, value.As<v8::Object>()));
  }
  size_t length = 0;
  if (value->IsArray() || isArrayLike(context, value, &length)) {
    length = value->IsArray() ? value.As<v8::Array>()->Length() : length;
    return v8::base::make_unique<ObjectMirror>(
        value, RemoteObject::SubtypeEnum::Array,
        descriptionForCollection(isolate, value.As<v8::Object>(), length));
  }
  if (value->IsObject()) {
    return v8::base::make_unique<ObjectMirror>(
        value, descriptionForObject(isolate, value.As<v8::Object>()));
  }
  return nullptr;
}

Response ValueMirror::toProtocol(v8::Local<v8::Context> context,
                                 bool generatePreview, bool forceValueType,
                                 std::unique_ptr<RemoteObject>* result) {
  Response response = object(context, forceValueType, result);
  if (!response.isSuccess() || !generatePreview) return response;
  std::unique_ptr<protocol::Runtime::ObjectPreview> resultPreview;
  int indexLimit = 100;
  int nameLimit = 5;
  response =
      preview(context, false, nameLimit, indexLimit, false, &resultPreview);
  if (!response.isSuccess()) return response;
  if (resultPreview) (*result)->setPreview(std::move(resultPreview));
  return Response::OK();
}
}  // namespace v8_inspector
