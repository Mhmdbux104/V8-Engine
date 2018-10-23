// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INSPECTOR_VALUE_MIRROR_H_
#define V8_INSPECTOR_VALUE_MIRROR_H_

#include <memory>

#include "src/base/macros.h"
#include "src/inspector/protocol/Protocol.h"
#include "src/inspector/protocol/Runtime.h"
#include "src/inspector/string-16.h"

#include "include/v8-inspector.h"
#include "include/v8.h"

namespace v8_inspector {

class ValueMirror;
class V8Debugger;

struct InternalPropertyMirror {
  String16 name;
  std::unique_ptr<ValueMirror> value;
};

struct PropertyMirror {
  String16 name;
  bool writable;
  bool configurable;
  bool enumerable;
  bool isOwn;
  bool isIndex;
  std::unique_ptr<ValueMirror> value;
  std::unique_ptr<ValueMirror> getter;
  std::unique_ptr<ValueMirror> setter;
  std::unique_ptr<ValueMirror> symbol;
  std::unique_ptr<ValueMirror> exception;
};

class ValueMirror {
 public:
  ValueMirror();
  virtual ~ValueMirror();

  static std::unique_ptr<ValueMirror> create(v8::Local<v8::Context> context,
                                             v8::Local<v8::Value> value);
  protocol::Response toProtocol(
      v8::Local<v8::Context> context, bool generatePreview, bool forceValueType,
      std::unique_ptr<protocol::Runtime::RemoteObject>* result);

  virtual protocol::Response propertyPreview(
      v8::Local<v8::Context> context, const String16& name,
      std::unique_ptr<protocol::Runtime::PropertyPreview>*) = 0;
  virtual protocol::Response preview(
      v8::Local<v8::Context> context, bool forEntry, int& nameLimit,
      int& indexLimit, bool generatePreview,
      std::unique_ptr<protocol::Runtime::ObjectPreview>*) {
    return protocol::Response::OK();
  }

  virtual protocol::Response internalProperties(
      V8Debugger* debugger, v8::Local<v8::Context> context,
      std::vector<InternalPropertyMirror>* result);
  virtual v8::Local<v8::Value> v8Value() = 0;

  virtual void propertyPreviews(
      v8::Local<v8::Context> context, bool accessorsAsPropertiesOnly,
      bool generateValuePreview, int& nameLimit, int& indexLimit,
      v8::Local<v8::Set> added, bool* overflow,
      protocol::Array<protocol::Runtime::PropertyPreview>* result);

  static bool getProperties(v8::Local<v8::Context> context,
                            v8::Local<v8::Object> object, bool ownProperties,
                            bool accessorPropertiesOnly,
                            std::vector<PropertyMirror>* properties);
  static bool getPropertiesForPreview(v8::Local<v8::Context> context,
                                      v8::Local<v8::Object> object,
                                      int& nameLimit, int& indexLimit,
                                      bool* overflow,
                                      std::vector<PropertyMirror>* properties);

 protected:
  virtual protocol::Response object(
      v8::Local<v8::Context> context, bool forceValueType,
      std::unique_ptr<protocol::Runtime::RemoteObject>*) = 0;

 private:
  DISALLOW_COPY_AND_ASSIGN(ValueMirror);
};
}  // namespace v8_inspector

#endif  // V8_INSPECTOR_VALUE_MIRROR_H_
