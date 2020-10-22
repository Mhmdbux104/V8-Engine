// Copyright 2014 the V8 project authors. All rights reserved.
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//     * Redistributions of source code must retain the above copyright
//       notice, this list of conditions and the following disclaimer.
//     * Redistributions in binary form must reproduce the above
//       copyright notice, this list of conditions and the following
//       disclaimer in the documentation and/or other materials provided
//       with the distribution.
//     * Neither the name of Google Inc. nor the names of its
//       contributors may be used to endorse or promote products derived
//       from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

#ifndef V8_AST_AST_VALUE_FACTORY_H_
#define V8_AST_AST_VALUE_FACTORY_H_

#include <cstddef>
#include <forward_list>

#include "src/base/hashmap-entry.h"
#include "src/base/hashmap.h"
#include "src/base/logging.h"
#include "src/common/assert-scope.h"
#include "src/common/globals.h"
#include "src/execution/local-isolate.h"
#include "src/heap/factory.h"
#include "src/heap/local-factory.h"
#include "src/numbers/conversions.h"
#include "src/objects/string.h"

// Ast(Raw|Cons)String and AstValueFactory are for storing strings and
// values independent of the V8 heap and internalizing them later. During
// parsing, they are created and stored outside the heap, in AstValueFactory.
// After parsing, the strings and values are internalized (moved into the V8
// heap).
namespace v8 {
namespace internal {

class Isolate;

class AstRawString final : public ZoneObject {
 public:
  static bool Compare(const AstRawString* a, const AstRawString* b);

  bool IsEmpty() const { return literal_bytes_.length() == 0; }
  int length() const {
    return is_one_byte() ? literal_bytes_.length()
                         : literal_bytes_.length() / 2;
  }
  bool AsArrayIndex(uint32_t* index) const;
  bool IsIntegerIndex() const;
  V8_EXPORT_PRIVATE bool IsOneByteEqualTo(const char* data) const;
  uint16_t FirstCharacter() const;

  template <typename LocalIsolate>
  void Internalize(LocalIsolate* isolate);

  // Access the physical representation:
  bool is_one_byte() const { return is_one_byte_; }
  int byte_length() const { return literal_bytes_.length(); }
  const unsigned char* raw_data() const { return literal_bytes_.begin(); }

  bool IsPrivateName() const { return length() > 0 && FirstCharacter() == '#'; }

  // For storing AstRawStrings in a hash map.
  uint32_t hash_field() const { return hash_field_; }
  uint32_t Hash() const { return hash_field_ >> Name::kHashShift; }

  // This function can be called after internalizing.
  V8_INLINE Handle<String> string() const {
    DCHECK(has_string_);
    return string_;
  }

 private:
  friend class AstRawStringInternalizationKey;
  friend class AstStringConstants;
  friend class AstValueFactory;
  friend class AstRawStringWrapper;
  friend Zone;

  // Members accessed only by the AstValueFactory & related classes:
  AstRawString(bool is_one_byte, const Vector<const byte>& literal_bytes,
               uint32_t hash_field)
      : next_(nullptr),
        literal_bytes_(literal_bytes),
        hash_field_(hash_field),
        is_one_byte_(is_one_byte) {}
  AstRawString* next() {
    DCHECK(!has_string_);
    return next_;
  }
  AstRawString** next_location() {
    DCHECK(!has_string_);
    return &next_;
  }

  void set_string(Handle<String> string) {
    DCHECK(!string.is_null());
    DCHECK(!has_string_);
    string_ = string;
#ifdef DEBUG
    has_string_ = true;
#endif
  }

  union {
    AstRawString* next_;
    Handle<String> string_;
  };

  Vector<const byte> literal_bytes_;  // Memory owned by Zone.
  uint32_t hash_field_;
  bool is_one_byte_;
#ifdef DEBUG
  // (Debug-only:) Verify the object life-cylce: Some functions may only be
  // called after internalization (that is, after a v8::internal::String has
  // been set); some only before.
  bool has_string_ = false;
#endif
};

extern template EXPORT_TEMPLATE_DECLARE(
    V8_EXPORT_PRIVATE) void AstRawString::Internalize(Isolate* isolate);
extern template EXPORT_TEMPLATE_DECLARE(
    V8_EXPORT_PRIVATE) void AstRawString::Internalize(LocalIsolate* isolate);

class AstRawStringWrapper {
 public:
  // Impl class for AstRawStringWrapper::operator-> to work.
  class Impl {
   public:
    Handle<String> string() const {
      if (FLAG_finalize_streaming_on_background) {
        return heap_string();
      } else {
        return ast_string()->string();
      }
    }

    uint32_t Hash() const;
    bool IsEmpty() const;
    bool IsPrivateName() const;
    bool IsOneByteEqualTo(const char* other) const;
    bool AsArrayIndex(uint32_t* index) const;
    int length() const;
    int byte_length() const;
    bool is_one_byte() const;
    const uint8_t* raw_data() const;
    uint16_t FirstCharacter() const;

   private:
    friend class AstRawStringWrapper;

    Impl() : ptr_(nullptr) {}

    explicit Impl(const void* ptr) : ptr_(ptr) {}
    explicit Impl(const AstRawString* string) : ptr_(string) {
      DCHECK(!FLAG_finalize_streaming_on_background);
    }
    explicit Impl(Handle<String> string) : ptr_(string.location()) {
      DCHECK(FLAG_finalize_streaming_on_background);
      DCHECK_EQ(*heap_string(), *string);
    }

    const AstRawString* ast_string() const {
      DCHECK(!FLAG_finalize_streaming_on_background);
      return static_cast<const AstRawString*>(ptr_);
    }
    Handle<String> heap_string() const {
      DCHECK(FLAG_finalize_streaming_on_background);
      return Handle<String>(
          const_cast<Address*>(static_cast<const Address*>(ptr_)));
    }
    const void* ptr_;
  };

  static bool Compare(const AstRawString* lookup_key,
                      const AstRawStringWrapper& entry_key);

  static AstRawStringWrapper FromLocation(const void* location) {
    return AstRawStringWrapper(location);
  }

  AstRawStringWrapper() = default;
  explicit AstRawStringWrapper(const AstRawString* string) : impl_(string) {}
  explicit AstRawStringWrapper(Handle<String> string) : impl_(string) {}

  const Impl* operator->() const { return &impl_; }
  Impl* operator->() { return &impl_; }

  const AstRawString* ast_string() const { return impl_.ast_string(); }
  Handle<String> heap_string() const { return impl_.heap_string(); }
  const void* location() const { return impl_.ptr_; }

  explicit operator bool() const { return *this != nullptr; }
  bool operator==(const AstRawStringWrapper& other) const {
    return impl_.ptr_ == other.impl_.ptr_;
  }
  bool operator!=(const AstRawStringWrapper& other) const {
    return impl_.ptr_ != other.impl_.ptr_;
  }
  bool operator==(std::nullptr_t) const { return impl_.ptr_ == nullptr; }
  bool operator!=(std::nullptr_t) const { return impl_.ptr_ != nullptr; }

  bool operator<(const AstRawStringWrapper& other) const {
    return impl_.ptr_ < other.impl_.ptr_;
  }

 private:
  explicit AstRawStringWrapper(const void* ptr) : impl_(ptr) {}
  Impl impl_;
};

class AstConsString final : public ZoneObject {
 public:
  AstConsString* AddString(Zone* zone, AstRawStringWrapper s);

  bool IsEmpty() const {
    DCHECK_IMPLIES(segment_.string == nullptr, segment_.next == nullptr);
    DCHECK_IMPLIES(segment_.string != nullptr, !segment_.string->IsEmpty());
    return segment_.string == nullptr;
  }

  template <typename LocalIsolate>
  Handle<String> GetString(LocalIsolate* isolate) {
    if (string_.is_null()) {
      string_ = Allocate(isolate);
    }
    return string_;
  }

  template <typename LocalIsolate>
  EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE)
  Handle<String> AllocateFlat(LocalIsolate* isolate) const;

  std::forward_list<AstRawStringWrapper> ToRawStrings() const;

 private:
  friend class AstValueFactory;
  friend Zone;

  AstConsString() : string_(), segment_({AstRawStringWrapper(), nullptr}) {}

  template <typename LocalIsolate>
  EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE)
  Handle<String> Allocate(LocalIsolate* isolate) const;

  Handle<String> string_;

  // A linked list of AstRawStrings of the contents of this AstConsString.
  // This list has several properties:
  //
  //   * For empty strings the string pointer is null,
  //   * Appended raw strings are added to the head of the list, so they are in
  //     reverse order
  struct Segment {
    AstRawStringWrapper string;
    AstConsString::Segment* next;
  };
  Segment segment_;
};

class AstConsStringWrapper {
  union {
    AstConsString* ast_string;
    Handle<String> heap_string;
  };
};

enum class AstSymbol : uint8_t { kHomeObjectSymbol };

class AstBigInt {
 public:
  // |bigint| must be a NUL-terminated string of ASCII characters
  // representing a BigInt (suitable for passing to BigIntLiteral()
  // from conversions.h).
  explicit AstBigInt(const char* bigint) : bigint_(bigint) {}

  const char* c_str() const { return bigint_; }

 private:
  const char* bigint_;
};

struct AstRawStringMapMatcher {
  bool operator()(uint32_t hash1, uint32_t hash2,
                  const AstRawString* lookup_key,
                  const AstRawStringWrapper& entry_key) const {
    return hash1 == hash2 &&
           AstRawStringWrapper::Compare(lookup_key, entry_key);
  }
  bool operator()(uint32_t hash1, uint32_t hash2, Handle<String> lookup_key,
                  const AstRawStringWrapper& entry_key) const;
  bool operator()(uint32_t hash1, uint32_t hash2,
                  const AstRawStringWrapper& lookup_key,
                  const AstRawStringWrapper& entry_key) const {
    // Only used for rehashing.
    return lookup_key == entry_key;
  }
};

using AstRawStringMap =
    base::TemplateHashMapImpl<AstRawStringWrapper, base::NoHashMapValue,
                              AstRawStringMapMatcher, ZoneAllocationPolicy>;

// For generating constants.
#define AST_STRING_CONSTANTS(F)                 \
  F(anonymous, "anonymous")                     \
  F(anonymous_function, "(anonymous function)") \
  F(arguments, "arguments")                     \
  F(as, "as")                                   \
  F(assert, "assert")                           \
  F(async, "async")                             \
  F(await, "await")                             \
  F(bigint, "bigint")                           \
  F(boolean, "boolean")                         \
  F(computed, "<computed>")                     \
  F(dot_brand, ".brand")                        \
  F(constructor, "constructor")                 \
  F(default, "default")                         \
  F(done, "done")                               \
  F(dot, ".")                                   \
  F(dot_default, ".default")                    \
  F(dot_for, ".for")                            \
  F(dot_generator_object, ".generator_object")  \
  F(dot_result, ".result")                      \
  F(dot_repl_result, ".repl_result")            \
  F(dot_switch_tag, ".switch_tag")              \
  F(dot_catch, ".catch")                        \
  F(empty, "")                                  \
  F(eval, "eval")                               \
  F(from, "from")                               \
  F(function, "function")                       \
  F(get, "get")                                 \
  F(get_space, "get ")                          \
  F(length, "length")                           \
  F(let, "let")                                 \
  F(meta, "meta")                               \
  F(name, "name")                               \
  F(native, "native")                           \
  F(new_target, ".new.target")                  \
  F(next, "next")                               \
  F(number, "number")                           \
  F(object, "object")                           \
  F(of, "of")                                   \
  F(private_constructor, "#constructor")        \
  F(proto, "__proto__")                         \
  F(prototype, "prototype")                     \
  F(return, "return")                           \
  F(set, "set")                                 \
  F(set_space, "set ")                          \
  F(string, "string")                           \
  F(symbol, "symbol")                           \
  F(target, "target")                           \
  F(this, "this")                               \
  F(this_function, ".this_function")            \
  F(throw, "throw")                             \
  F(undefined, "undefined")                     \
  F(value, "value")

class AstStringConstants final {
 public:
  AstStringConstants(Isolate* isolate, uint64_t hash_seed);

#define F(name, str) \
  AstRawStringWrapper name##_string() const { return name##_string_; }
  AST_STRING_CONSTANTS(F)
#undef F

  uint64_t hash_seed() const { return hash_seed_; }
  const AstRawStringMap* string_table() const { return &string_table_; }

 private:
  Zone zone_;
  AstRawStringMap string_table_;
  uint64_t hash_seed_;

#define F(name, str) AstRawStringWrapper name##_string_;
  AST_STRING_CONSTANTS(F)
#undef F

  DISALLOW_COPY_AND_ASSIGN(AstStringConstants);
};

class AstValueFactory {
 public:
  // TODO(leszeks): Infer string_constants and hash_seed from LocalIsolate
  // parameter.
  AstValueFactory(LocalIsolate* local_isolate, Zone* zone,
                  const AstStringConstants* string_constants,
                  uint64_t hash_seed)
      : local_isolate_(local_isolate),
        string_table_(string_constants->string_table(),
                      ZoneAllocationPolicy(zone)),
        strings_(nullptr),
        strings_end_(&strings_),
        string_constants_(string_constants),
        empty_cons_string_(nullptr),
        zone_(zone),
        hash_seed_(hash_seed) {
    DCHECK_IMPLIES(FLAG_finalize_streaming_on_background,
                   local_isolate_ != nullptr);
    DCHECK_NOT_NULL(zone_);
    DCHECK_EQ(hash_seed, string_constants->hash_seed());
    std::fill(one_character_strings_,
              one_character_strings_ + arraysize(one_character_strings_),
              AstRawStringWrapper());
    empty_cons_string_ = NewConsString();
  }

  Zone* zone() const {
    DCHECK_NOT_NULL(zone_);
    return zone_;
  }

  AstRawStringWrapper GetOneByteString(Vector<const uint8_t> literal) {
    return GetOneByteStringInternal(literal);
  }
  AstRawStringWrapper GetOneByteString(const char* string) {
    return GetOneByteString(OneByteVector(string));
  }
  AstRawStringWrapper GetTwoByteString(Vector<const uint16_t> literal) {
    return GetTwoByteStringInternal(literal);
  }
  AstRawStringWrapper GetString(Handle<String> literal);

  // Clones an AstRawString from another ast value factory, adding it to this
  // factory and returning the clone.
  AstRawStringWrapper CloneFromOtherFactory(AstRawStringWrapper raw_string);

  V8_EXPORT_PRIVATE AstConsString* NewConsString();
  V8_EXPORT_PRIVATE AstConsString* NewConsString(AstRawStringWrapper str);
  V8_EXPORT_PRIVATE AstConsString* NewConsString(AstRawStringWrapper str1,
                                                 AstRawStringWrapper str2);

  // Internalize all the strings in the factory, and prevent any more from being
  // allocated. Multiple calls to Internalize are allowed, for simplicity, where
  // subsequent calls are a no-op.
  template <typename LocalIsolate>
  void Internalize(LocalIsolate* isolate);

#define F(name, str)                           \
  AstRawStringWrapper name##_string() const {  \
    return string_constants_->name##_string(); \
  }
  AST_STRING_CONSTANTS(F)
#undef F
  AstConsString* empty_cons_string() const { return empty_cons_string_; }

 private:
  AstRawString* AddString(AstRawString* string) {
    *strings_end_ = string;
    strings_end_ = string->next_location();
    return string;
  }
  void ResetStrings() {
    strings_ = nullptr;
    strings_end_ = &strings_;
  }
  V8_EXPORT_PRIVATE AstRawStringWrapper
  GetOneByteStringInternal(Vector<const uint8_t> literal);
  AstRawStringWrapper GetTwoByteStringInternal(Vector<const uint16_t> literal);
  AstRawStringWrapper GetString(uint32_t hash, bool is_one_byte,
                                Vector<const byte> literal_bytes);

  LocalIsolate* local_isolate_;

  // All strings are copied here.
  AstRawStringMap string_table_;

  AstRawString* strings_;
  AstRawString** strings_end_;

  // Holds constant string values which are shared across the isolate.
  const AstStringConstants* string_constants_;

  AstConsString* empty_cons_string_;

  // Caches one character lowercase strings (for minified code).
  static const int kMaxOneCharStringValue = 128;
  AstRawStringWrapper one_character_strings_[kMaxOneCharStringValue];

  Zone* zone_;

  uint64_t hash_seed_;
};

extern template EXPORT_TEMPLATE_DECLARE(
    V8_EXPORT_PRIVATE) void AstValueFactory::Internalize<Isolate>(Isolate*
                                                                      isolate);

extern template EXPORT_TEMPLATE_DECLARE(
    V8_EXPORT_PRIVATE) void AstValueFactory::
    Internalize<LocalIsolate>(LocalIsolate* isolate);

}  // namespace internal
}  // namespace v8

#endif  // V8_AST_AST_VALUE_FACTORY_H_
