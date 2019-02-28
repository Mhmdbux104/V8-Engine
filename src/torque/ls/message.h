// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_LS_MESSAGE_H_
#define V8_TORQUE_LS_MESSAGE_H_

#include "src/base/logging.h"
#include "src/torque/ls/json.h"
#include "src/torque/ls/message-macros.h"

namespace v8 {
namespace internal {
namespace torque {
namespace ls {

// Base class for Messages and Objects that are backed by either a
// JsonValue or a reference to a JsonObject.
// Helper methods are used by macros to implement typed accessors.
class BaseJsonAccessor {
 public:
  template <class T>
  T GetObject(const std::string& property) {
    return T(GetObjectProperty(property));
  }

  bool HasProperty(const std::string& property) const {
    return object().find(property) != object().end();
  }

  void SetNull(const std::string& property) { object()[property] = JsonNull(); }

  bool IsNull(const std::string& property) const {
    return HasProperty(property) &&
           object().at(property).tag == JsonValue::IS_NULL;
  }

 protected:
  virtual const JsonObject& object() const = 0;
  virtual JsonObject& object() = 0;

  JsonObject& GetObjectProperty(const std::string& property) {
    if (!object()[property].object) {
      object()[property].tag = JsonValue::OBJECT;
      object()[property].object = base::make_unique<JsonObject>();
    }
    return *object()[property].object;
  }

  JsonArray& GetArrayProperty(const std::string& property) {
    if (!object()[property].array) {
      object()[property].tag = JsonValue::ARRAY;
      object()[property].array = base::make_unique<JsonArray>();
    }
    return *object()[property].array;
  }

  JsonObject& AddObjectElementToArrayProperty(const std::string& property) {
    JsonArray& array = GetArrayProperty(property);
    array.push_back(JsonValue());

    JsonValue& element = array.back();
    element.tag = JsonValue::OBJECT;
    element.object = base::make_unique<JsonObject>();
    return *element.object;
  }
};

// Base class for Requests, Responses and Notifications.
// In contrast to "BaseObject", a Message owns the backing JsonValue of the
// whole object tree; i.e. value_ serves as root.
class Message : public BaseJsonAccessor {
 public:
  Message() {
    value_.tag = JsonValue::OBJECT;
    value_.object = base::make_unique<JsonObject>();
    set_jsonrpc("2.0");
  }
  explicit Message(JsonValue& value) : value_(std::move(value)) {
    CHECK(value.tag == JsonValue::OBJECT);
  }

  JsonValue& GetJsonValue() { return value_; }

  JSON_STRING_ACCESSORS(jsonrpc)

 protected:
  const JsonObject& object() const { return *value_.object; }
  JsonObject& object() { return *value_.object; }

 private:
  JsonValue value_;
};

// Base class for complex type that might be part of a Message.
// Instead of creating theses directly, use the accessors on the
// root Message or a parent object.
class BaseObject : public BaseJsonAccessor {
 public:
  explicit BaseObject(JsonObject& object) : object_(object) {}

  const JsonObject& object() const { return object_; }
  JsonObject& object() { return object_; }

 private:
  JsonObject& object_;
};

class ResponseError : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(ResponseError)

  JSON_INT_ACCESSORS(code)
  JSON_STRING_ACCESSORS(message)
};

class InitializeParams : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(InitializeParams)

  JSON_INT_ACCESSORS(processId)
  JSON_STRING_ACCESSORS(rootPath)
  JSON_STRING_ACCESSORS(rootUri)
  JSON_STRING_ACCESSORS(trace)
};

class FileListParams : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(FileListParams)

  // TODO(szuend): Implement read accessor for string
  //               arrays. "files" is managed directly.
};

class FileSystemWatcher : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(FileSystemWatcher)

  JSON_STRING_ACCESSORS(globPattern)
  JSON_INT_ACCESSORS(kind)

  enum WatchKind {
    kCreate = 1,
    kChange = 2,
    kDelete = 4,

    kAll = kCreate | kChange | kDelete,
  };
};

class DidChangeWatchedFilesRegistrationOptions : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(DidChangeWatchedFilesRegistrationOptions)

  JSON_ARRAY_OBJECT_ACCESSORS(FileSystemWatcher, watchers)
};

class FileEvent : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(FileEvent)

  JSON_STRING_ACCESSORS(uri)
  JSON_INT_ACCESSORS(type)
};

class DidChangeWatchedFilesParams : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(DidChangeWatchedFilesParams)

  JSON_ARRAY_OBJECT_ACCESSORS(FileEvent, changes)
};

class SaveOptions : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(SaveOptions)

  JSON_BOOL_ACCESSORS(includeText)
};

class TextDocumentSyncOptions : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(TextDocumentSyncOptions)

  JSON_BOOL_ACCESSORS(openClose)
  JSON_INT_ACCESSORS(change)
  JSON_BOOL_ACCESSORS(willSave)
  JSON_BOOL_ACCESSORS(willSaveWaitUntil)
  JSON_OBJECT_ACCESSORS(SaveOptions, save)
};

class ServerCapabilities : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(ServerCapabilities)

  JSON_OBJECT_ACCESSORS(TextDocumentSyncOptions, textDocumentSync)
  JSON_BOOL_ACCESSORS(definitionProvider)
};

class InitializeResult : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(InitializeResult)

  JSON_OBJECT_ACCESSORS(ServerCapabilities, capabilities)
};

class Registration : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(Registration)

  JSON_STRING_ACCESSORS(id)
  JSON_STRING_ACCESSORS(method)
  JSON_DYNAMIC_OBJECT_ACCESSORS(registerOptions)
};

class RegistrationParams : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(RegistrationParams)

  JSON_ARRAY_OBJECT_ACCESSORS(Registration, registrations)
};

class JsonPosition : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(JsonPosition)

  JSON_INT_ACCESSORS(line)
  JSON_INT_ACCESSORS(character)
};

class Range : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(Range)

  JSON_OBJECT_ACCESSORS(JsonPosition, start)
  JSON_OBJECT_ACCESSORS(JsonPosition, end)
};

class Location : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(Location)

  JSON_STRING_ACCESSORS(uri)
  JSON_OBJECT_ACCESSORS(Range, range)
};

class TextDocumentIdentifier : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(TextDocumentIdentifier)

  JSON_STRING_ACCESSORS(uri)
};

class TextDocumentPositionParams : public BaseObject {
 public:
  JSON_OBJECT_CONSTRUCTOR(TextDocumentPositionParams)

  JSON_OBJECT_ACCESSORS(TextDocumentIdentifier, textDocument)
  JSON_OBJECT_ACCESSORS(JsonPosition, position)
};

template <class T>
class Request : public Message {
 public:
  explicit Request(JsonValue& value) : Message(value) {}
  Request() : Message() {}

  JSON_INT_ACCESSORS(id)
  JSON_STRING_ACCESSORS(method)
  JSON_OBJECT_ACCESSORS(T, params)
};
using InitializeRequest = Request<InitializeParams>;
using RegistrationRequest = Request<RegistrationParams>;
using TorqueFileListNotification = Request<FileListParams>;
using GotoDefinitionRequest = Request<TextDocumentPositionParams>;
using DidChangeWatchedFilesNotification = Request<DidChangeWatchedFilesParams>;

template <class T>
class Response : public Message {
 public:
  explicit Response(JsonValue& value) : Message(value) {}
  Response() : Message() {}

  JSON_INT_ACCESSORS(id)
  JSON_OBJECT_ACCESSORS(ResponseError, error)
  JSON_OBJECT_ACCESSORS(T, result)
};
using InitializeResponse = Response<InitializeResult>;
using GotoDefinitionResponse = Response<Location>;

}  // namespace ls
}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_LS_MESSAGE_H_
