// Copyright 2011 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_JSON_PARSER_H_
#define V8_JSON_PARSER_H_

#include "src/factory.h"
#include "src/objects.h"

namespace v8 {
namespace internal {

enum ParseElementResult { kElementFound, kElementNotFound, kNullHandle };

class JsonParseInternalizer BASE_EMBEDDED {
 public:
  static MaybeHandle<Object> Internalize(Isolate* isolate,
                                         Handle<Object> object,
                                         Handle<Object> reviver);

 private:
  JsonParseInternalizer(Isolate* isolate, Handle<JSReceiver> reviver)
      : isolate_(isolate), reviver_(reviver) {}

  MaybeHandle<Object> InternalizeJsonProperty(Handle<JSReceiver> holder,
                                              Handle<String> key);

  bool RecurseAndApply(Handle<JSReceiver> holder, Handle<String> name);

  Isolate* isolate_;
  Handle<JSReceiver> reviver_;
};

// A simple json parser.
template <bool seq_one_byte>
class JsonParser BASE_EMBEDDED {
 public:
  MUST_USE_RESULT static MaybeHandle<Object> Parse(Isolate* isolate,
                                                   Handle<String> source,
                                                   Handle<Object> reviver) {
    PostponeInterruptsScope no_debug_breaks(isolate, StackGuard::DEBUGBREAK);
    Handle<Object> result;
    ASSIGN_RETURN_ON_EXCEPTION(isolate, result,
                               JsonParser(isolate, source).ParseJson(), Object);
    if (reviver->IsCallable()) {
      return JsonParseInternalizer::Internalize(isolate, result, reviver);
    }
    return result;
  }

  static const int kEndOfString = -1;

 private:
  class ElementKindLattice {
   private:
    enum {
      SMI_ELEMENTS,
      NUMBER_ELEMENTS,
      OBJECT_ELEMENTS,
    };

   public:
    ElementKindLattice() : value_(SMI_ELEMENTS) {}
    ElementKindLattice(const ElementKindLattice& other) : value_(other.value_) {}

    void Update(Handle<Object> o) {
      if (o->IsSmi()) {
        return;
      } else if (o->IsHeapNumber()) {
        if (value_ < NUMBER_ELEMENTS) value_ = NUMBER_ELEMENTS;
      } else {
        DCHECK(!o->IsNumber());
        value_ = OBJECT_ELEMENTS;
      }
    }

    ElementsKind GetElementsKind() const {
      switch (value_) {
        case SMI_ELEMENTS:
          return PACKED_SMI_ELEMENTS;
        case NUMBER_ELEMENTS:
          return PACKED_DOUBLE_ELEMENTS;
        case OBJECT_ELEMENTS:
          return PACKED_ELEMENTS;
        default:
          UNREACHABLE();
          return PACKED_ELEMENTS;
      }
    }

   private:
    int value_;
  };

  struct StackItem {
    enum class Type {
      // Parsing inside an object
      Object,
      // Parsing inside an object, just seen a key
      ObjectKey,
      // Parsing inside an object, just seen an array index
      ObjectIndex,
      // Parsing inside an array
      Array,
      // Parsing top level
      Top
    };
    Type type;

    struct DataForObject {
      DataForObject(Handle<JSObject> json_object, ZoneVector<Handle<Object>>* properties_vector) : json_object(json_object), map(json_object->map()), descriptor(0), properties(properties_vector), transitioning(true), saw_comma(false), saw_one_property(false) {}
      ~DataForObject() {}

      Handle<JSObject> json_object;
      Handle<Map> map;
      Handle<Map> target;
      int descriptor;
      VectorSegment<ZoneVector<Handle<Object>>> properties;
      bool transitioning;
      bool saw_comma:1;
      bool saw_one_property:1;
    };

    struct DataForObjectKey {
      DataForObjectKey(Handle<String> key) : key(key) {}
      Handle<String> key;
    };

    struct DataForObjectIndex {
      DataForObjectIndex(uint32_t index) : index(index) {}
      uint32_t index;
    };

    struct DataForArray {
      // DataForArray(HandleScope* handle_scope, Zone* zone) : handle_scope(handle_scope), elements(zone) {}
      // ~DataForArray() { delete handle_scope; }
      // HandleScope* handle_scope;  // Owned.
      DataForArray(ZoneVector<Handle<Object>>* elements_vector) : elements(elements_vector), saw_comma(false), saw_one_element(false) {}
      ~DataForArray() {}
      Handle<Object> json_array;
      VectorSegment<ZoneVector<Handle<Object>>> elements;
      //ElementKindLattice lattice;
      bool saw_comma:1;
      bool saw_one_element:1;
    };

    union {
      DataForObject data_for_object;
      DataForObjectKey data_for_object_key;
      DataForObjectIndex data_for_object_index;
      DataForArray data_for_array;
    };

    StackItem() : type(Type::Top) {}

    StackItem(const DataForObject& data) : type(Type::Object), data_for_object(data) {}
    StackItem(const DataForObjectKey& data) : type(Type::ObjectKey), data_for_object_key(data) {}
    StackItem(const DataForObjectIndex& data) : type(Type::ObjectIndex), data_for_object_index(data) {}
    StackItem(const DataForArray& data) : type(Type::Array), data_for_array(data) {}

    ~StackItem() {
      if (type == Type::Object) {
        data_for_object.~DataForObject();
      } else if (type == Type::Array) {
        data_for_array.~DataForArray();
      }
    }

    static StackItem ParsingTop() {
      return StackItem();
    }

    static StackItem ParsingObject(Handle<JSObject> object, ZoneVector<Handle<Object>>* properties_vector) {
      return StackItem(DataForObject(object, properties_vector));
    }

    static StackItem ParsingObjectKey(Handle<String> key) {
      return StackItem(DataForObjectKey(key));
    }

    static StackItem ParsingObjectIndex(uint32_t index) {
      return StackItem(DataForObjectIndex(index));
    }

    static StackItem ParsingArray(ZoneVector<Handle<Object>>* elements) {
      return StackItem(DataForArray(elements));
    }
  };

  JsonParser(Isolate* isolate, Handle<String> source);

  // Parse a string containing a single JSON value.
  MaybeHandle<Object> ParseJson();

  INLINE(void Advance());

  // The JSON lexical grammar is specified in the ECMAScript 5 standard,
  // section 15.12.1.1. The only allowed whitespace characters between tokens
  // are tab, carriage-return, newline and space.

  INLINE(void AdvanceSkipWhitespace());
  INLINE(void SkipWhitespace());
  INLINE(uc32 AdvanceGetChar());

  // Checks that current charater is c.
  // If so, then consume c and skip whitespace.
  INLINE(bool MatchSkipWhiteSpace(uc32 c));

  // A JSON string (production JSONString) is subset of valid JavaScript string
  // literals. The string must only be double-quoted (not single-quoted), and
  // the only allowed backslash-escapes are ", /, \, b, f, n, r, t and
  // four-digit hex escapes (uXXXX). Any other use of backslashes is invalid.
  Handle<String> ParseJsonString() {
    return ScanJsonString<false>();
  }

  bool ParseJsonString(Handle<String> expected);

  Handle<String> ParseJsonInternalizedString() {
    Handle<String> result = ScanJsonString<true>();
    if (result.is_null()) return result;
    return factory()->InternalizeString(result);
  }

  template <bool is_internalized>
  Handle<String> ScanJsonString();
  // Creates a new string and copies prefix[start..end] into the beginning
  // of it. Then scans the rest of the string, adding characters after the
  // prefix. Called by ScanJsonString when reaching a '\' or non-Latin1 char.
  template <typename StringType, typename SinkChar>
  Handle<String> SlowScanJsonString(Handle<String> prefix, int start, int end);

  // A JSON number (production JSONNumber) is a subset of the valid JavaScript
  // decimal number literals.
  // It includes an optional minus sign, must have at least one
  // digit before and after a decimal point, may not have prefixed zeros (unless
  // the integer part is zero), and may include an exponent part (e.g., "e-10").
  // Hexadecimal and octal numbers are not allowed.
  Handle<Object> ParseJsonNumber();

  // Parse a single JSON value from input (grammar production JSONValue).
  // A JSON value is either a (double-quoted) string literal, a number literal,
  // one of "true", "false", or "null", or an object or array literal.
  Handle<Object> ParseJsonValue();

  Handle<Object> ParseJsonValue2();
  void ParseKey(Handle<String>* key, typename StackItem::DataForObject* data, bool* unexpected_character);
  bool ParseArrayIndex(uint32_t* index);
  void AddKeyValuePairToObject(Handle<String> key, Handle<Object> value, std::stack<StackItem>* parse_stack);
  void CompleteValue(Handle<Object> last_completed_value, std::stack<StackItem>* parse_stack);

  // Parse a JSON object literal (grammar production JSONObject).
  // An object literal is a squiggly-braced and comma separated sequence
  // (possibly empty) of key/value pairs, where the key is a JSON string
  // literal, the value is a JSON value, and the two are separated by a colon.
  // A JSON array doesn't allow numbers and identifiers as keys, like a
  // JavaScript array.
  Handle<Object> ParseJsonObject();

  // Helper for ParseJsonObject. Parses the form "123": obj, which is recorded
  // as an element, not a property.
  ParseElementResult ParseElement(Handle<JSObject> json_object);

  // Parses a JSON array literal (grammar production JSONArray). An array
  // literal is a square-bracketed and comma separated sequence (possibly empty)
  // of JSON values.
  // A JSON array doesn't allow leaving out values from the sequence, nor does
  // it allow a terminal comma, like a JavaScript array does.
  Handle<Object> ParseJsonArray();


  // Mark that a parsing error has happened at the current token, and
  // return a null handle. Primarily for readability.
  inline Handle<Object> ReportUnexpectedCharacter() {
    return Handle<Object>::null();
  }

  inline Isolate* isolate() { return isolate_; }
  inline Factory* factory() { return isolate_->factory(); }
  inline Handle<JSFunction> object_constructor() { return object_constructor_; }

  static const int kInitialSpecialStringLength = 32;
  static const int kPretenureTreshold = 100 * 1024;

 private:
  Zone* zone() { return &zone_; }

  void CommitStateToJsonObject(Handle<JSObject> json_object, Handle<Map> map,
                               Vector<const Handle<Object>> properties);

  Handle<String> source_;
  int source_length_;
  Handle<SeqOneByteString> seq_source_;

  PretenureFlag pretenure_;
  Isolate* isolate_;
  Zone zone_;
  Handle<JSFunction> object_constructor_;
  uc32 c0_;
  int position_;

  // Property handles are stored here inside ParseJsonObject.
  ZoneVector<Handle<Object>> properties_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_JSON_PARSER_H_
