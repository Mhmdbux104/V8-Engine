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

#include "src/ast/ast-value-factory.h"

#include "src/base/hashmap-entry.h"
#include "src/base/logging.h"
#include "src/base/optional.h"
#include "src/common/globals.h"
#include "src/heap/factory-inl.h"
#include "src/heap/local-factory-inl.h"
#include "src/objects/objects-inl.h"
#include "src/objects/objects.h"
#include "src/strings/char-predicates-inl.h"
#include "src/strings/string-builder-inl.h"
#include "src/strings/string-hasher.h"
#include "src/utils/utils-inl.h"
#include "src/utils/utils.h"
#include "src/utils/vector.h"

namespace v8 {
namespace internal {

namespace {

// For using StringToIndex.
class OneByteStringStream {
 public:
  explicit OneByteStringStream(Vector<const byte> lb)
      : literal_bytes_(lb), pos_(0) {}

  bool HasMore() { return pos_ < literal_bytes_.length(); }
  uint16_t GetNext() { return literal_bytes_[pos_++]; }

 private:
  Vector<const byte> literal_bytes_;
  int pos_;
};

}  // namespace

template <typename LocalIsolate>
void AstRawString::Internalize(LocalIsolate* isolate) {
  DCHECK(!has_string_);
  if (literal_bytes_.length() == 0) {
    set_string(isolate->factory()->empty_string());
  } else if (is_one_byte()) {
    OneByteStringKey key(hash_field_, literal_bytes_);
    set_string(isolate->factory()->InternalizeStringWithKey(&key));
  } else {
    TwoByteStringKey key(hash_field_,
                         Vector<const uint16_t>::cast(literal_bytes_));
    set_string(isolate->factory()->InternalizeStringWithKey(&key));
  }
}

template EXPORT_TEMPLATE_DEFINE(
    V8_EXPORT_PRIVATE) void AstRawString::Internalize(Isolate* isolate);
template EXPORT_TEMPLATE_DEFINE(
    V8_EXPORT_PRIVATE) void AstRawString::Internalize(LocalIsolate* isolate);

bool AstRawString::AsArrayIndex(uint32_t* index) const {
  // The StringHasher will set up the hash. Bail out early if we know it
  // can't be convertible to an array index.
  if ((hash_field_ & Name::kIsNotIntegerIndexMask) != 0) return false;
  if (length() <= Name::kMaxCachedArrayIndexLength) {
    *index = Name::ArrayIndexValueBits::decode(hash_field_);
    return true;
  }
  // Might be an index, but too big to cache it. Do the slow conversion. This
  // might fail if the string is outside uint32_t (but within "safe integer")
  // range.
  OneByteStringStream stream(literal_bytes_);
  return StringToIndex(&stream, index);
}

bool AstRawString::IsIntegerIndex() const {
  return (hash_field_ & Name::kIsNotIntegerIndexMask) == 0;
}

bool AstRawString::IsOneByteEqualTo(const char* data) const {
  if (!is_one_byte()) return false;

  size_t length = static_cast<size_t>(literal_bytes_.length());
  if (length != strlen(data)) return false;

  return 0 == strncmp(reinterpret_cast<const char*>(literal_bytes_.begin()),
                      data, length);
}

uint16_t AstRawString::FirstCharacter() const {
  if (is_one_byte()) return literal_bytes_[0];
  const uint16_t* c = reinterpret_cast<const uint16_t*>(literal_bytes_.begin());
  return *c;
}

// static
bool AstRawString::Compare(const AstRawString* lhs, const AstRawString* rhs) {
  DCHECK_EQ(lhs->Hash(), rhs->Hash());

  if (lhs->length() != rhs->length()) return false;
  if (lhs->length() == 0) return true;
  const unsigned char* l = lhs->raw_data();
  const unsigned char* r = rhs->raw_data();
  size_t length = rhs->length();
  if (lhs->is_one_byte()) {
    if (rhs->is_one_byte()) {
      return CompareCharsUnsigned(reinterpret_cast<const uint8_t*>(l),
                                  reinterpret_cast<const uint8_t*>(r),
                                  length) == 0;
    } else {
      return CompareCharsUnsigned(reinterpret_cast<const uint8_t*>(l),
                                  reinterpret_cast<const uint16_t*>(r),
                                  length) == 0;
    }
  } else {
    if (rhs->is_one_byte()) {
      return CompareCharsUnsigned(reinterpret_cast<const uint16_t*>(l),
                                  reinterpret_cast<const uint8_t*>(r),
                                  length) == 0;
    } else {
      return CompareCharsUnsigned(reinterpret_cast<const uint16_t*>(l),
                                  reinterpret_cast<const uint16_t*>(r),
                                  length) == 0;
    }
  }
}

bool AstRawStringMapMatcher::operator()(
    uint32_t hash1, uint32_t hash2, Handle<String> lookup_key,
    const AstRawStringWrapper& entry_key) const {
  DCHECK(FLAG_finalize_streaming_on_background);
  DCHECK(lookup_key->IsInternalizedString());
  DCHECK(entry_key.heap_string()->IsInternalizedString());
  return hash1 == hash2 && *lookup_key == *entry_key.heap_string();
}

// static
bool AstRawStringWrapper::Compare(const AstRawString* lookup_key,
                                  const AstRawStringWrapper& entry_key) {
  DisallowGarbageCollection no_gc;
  DisallowHeapAllocation no_alloc;
  DCHECK_EQ(lookup_key->Hash(), entry_key->Hash());
  if (FLAG_finalize_streaming_on_background) {
    Handle<String> string = entry_key.heap_string();

    if (lookup_key->length() != string->length()) return false;
    if (lookup_key->length() == 0) return true;
    const unsigned char* l = lookup_key->raw_data();
    String::FlatContent r = entry_key.heap_string()->GetFlatContent(no_alloc);
    size_t length = string->length();
    if (lookup_key->is_one_byte()) {
      if (r.IsOneByte()) {
        return CompareCharsUnsigned(reinterpret_cast<const uint8_t*>(l),
                                    r.ToOneByteVector().data(), length) == 0;
      } else {
        return CompareCharsUnsigned(reinterpret_cast<const uint8_t*>(l),
                                    r.ToUC16Vector().data(), length) == 0;
      }
    } else {
      if (r.IsOneByte()) {
        return CompareCharsUnsigned(reinterpret_cast<const uint16_t*>(l),
                                    r.ToOneByteVector().data(), length) == 0;
      } else {
        return CompareCharsUnsigned(reinterpret_cast<const uint16_t*>(l),
                                    r.ToUC16Vector().data(), length) == 0;
      }
    }
  } else {
    return AstRawString::Compare(lookup_key, entry_key.ast_string());
  }
}

uint32_t AstRawStringWrapper::Impl::Hash() const {
  if (FLAG_finalize_streaming_on_background) {
    return heap_string()->Hash();
  } else {
    return ast_string()->Hash();
  }
}

bool AstRawStringWrapper::Impl::IsEmpty() const {
  if (FLAG_finalize_streaming_on_background) {
    return heap_string()->length() == 0;
  } else {
    return ast_string()->IsEmpty();
  }
}

bool AstRawStringWrapper::Impl::IsPrivateName() const {
  if (FLAG_finalize_streaming_on_background) {
    return heap_string()->length() > 0 && heap_string()->Get(0) == '#';
  } else {
    return ast_string()->IsPrivateName();
  }
}

bool AstRawStringWrapper::Impl::IsOneByteEqualTo(const char* s) const {
  if (FLAG_finalize_streaming_on_background) {
    return heap_string()->IsOneByteEqualTo(CStrVector(s));
  } else {
    return ast_string()->IsOneByteEqualTo(s);
  }
}

bool AstRawStringWrapper::Impl::AsArrayIndex(uint32_t* index) const {
  if (FLAG_finalize_streaming_on_background) {
    return heap_string()->AsArrayIndex(index);
  } else {
    return ast_string()->AsArrayIndex(index);
  }
}

int AstRawStringWrapper::Impl::length() const {
  if (FLAG_finalize_streaming_on_background) {
    return heap_string()->length();
  } else {
    return ast_string()->length();
  }
}

int AstRawStringWrapper::Impl::byte_length() const {
  if (FLAG_finalize_streaming_on_background) {
    return heap_string()->IsOneByteRepresentation()
               ? heap_string()->length()
               : 2 * heap_string()->length();
  } else {
    return ast_string()->byte_length();
  }
}

bool AstRawStringWrapper::Impl::is_one_byte() const {
  if (FLAG_finalize_streaming_on_background) {
    return heap_string()->IsOneByteRepresentation();
  } else {
    return ast_string()->is_one_byte();
  }
}

const uint8_t* AstRawStringWrapper::Impl::raw_data() const {
  if (FLAG_finalize_streaming_on_background) {
    // TODO(leszeks): Do this more efficiently, or not at all (e.g. inline the
    // uses of raw_data where the char type is known).
    DisallowHeapAllocation no_alloc;
    String::FlatContent r = heap_string()->GetFlatContent(no_alloc);
    return r.IsOneByte() ? r.ToOneByteVector().data()
                         : Vector<const uint8_t>::cast(r.ToUC16Vector()).data();
  } else {
    return ast_string()->raw_data();
  }
}

uint16_t AstRawStringWrapper::Impl::FirstCharacter() const {
  if (FLAG_finalize_streaming_on_background) {
    return heap_string()->Get(0);
  } else {
    return ast_string()->FirstCharacter();
  }
}

AstConsString* AstConsString::AddString(Zone* zone, AstRawStringWrapper s) {
  if (s->IsEmpty()) return this;
  if (!IsEmpty()) {
    // We're putting the new string to the head of the list, meaning
    // the string segments will be in reverse order.
    Segment* tmp = zone->New<Segment>(segment_);
    segment_.next = tmp;
  }
  segment_.string = s;
  return this;
}

template <typename LocalIsolate>
Handle<String> AstConsString::Allocate(LocalIsolate* isolate) const {
  DCHECK(string_.is_null());

  if (IsEmpty()) {
    return isolate->factory()->empty_string();
  }
  // AstRawStrings are internalized before AstConsStrings are allocated, so
  // AstRawString::string() will just work.
  Handle<String> tmp = segment_.string->string();
  for (AstConsString::Segment* current = segment_.next; current != nullptr;
       current = current->next) {
    tmp = isolate->factory()
              ->NewConsString(current->string->string(), tmp,
                              AllocationType::kOld)
              .ToHandleChecked();
  }
  return tmp;
}
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Handle<String> AstConsString::Allocate<Isolate>(Isolate* isolate) const;
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Handle<String> AstConsString::Allocate<LocalIsolate>(
        LocalIsolate* isolate) const;

template <typename LocalIsolate>
Handle<String> AstConsString::AllocateFlat(LocalIsolate* isolate) const {
  if (IsEmpty()) {
    return isolate->factory()->empty_string();
  }
  if (!segment_.next) {
    return segment_.string->string();
  }

  int result_length = 0;
  bool is_one_byte = true;
  for (const AstConsString::Segment* current = &segment_; current != nullptr;
       current = current->next) {
    result_length += current->string->length();
    is_one_byte = is_one_byte && current->string->is_one_byte();
  }

  if (is_one_byte) {
    Handle<SeqOneByteString> result =
        isolate->factory()
            ->NewRawOneByteString(result_length, AllocationType::kOld)
            .ToHandleChecked();
    DisallowHeapAllocation no_gc;
    uint8_t* dest = result->GetChars(no_gc) + result_length;
    for (const AstConsString::Segment* current = &segment_; current != nullptr;
         current = current->next) {
      int length = current->string->length();
      dest -= length;
      if (FLAG_finalize_streaming_on_background) {
        String::WriteToFlat(*current->string.heap_string(), dest, 0, length);
      } else {
        CopyChars(dest, current->string.ast_string()->raw_data(), length);
      }
    }
    DCHECK_EQ(dest, result->GetChars(no_gc));
    return result;
  }

  Handle<SeqTwoByteString> result =
      isolate->factory()
          ->NewRawTwoByteString(result_length, AllocationType::kOld)
          .ToHandleChecked();
  DisallowHeapAllocation no_gc;
  uint16_t* dest = result->GetChars(no_gc) + result_length;
  for (const AstConsString::Segment* current = &segment_; current != nullptr;
       current = current->next) {
    int length = current->string->length();
    dest -= length;
    if (FLAG_finalize_streaming_on_background) {
      String::WriteToFlat(*current->string.heap_string(), dest, 0, length);
    } else {
      if (current->string->is_one_byte()) {
        CopyChars(dest, current->string.ast_string()->raw_data(), length);
      } else {
        CopyChars(dest,
                  reinterpret_cast<const uint16_t*>(
                      current->string.ast_string()->raw_data()),
                  length);
      }
    }
  }
  DCHECK_EQ(dest, result->GetChars(no_gc));
  return result;
}
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Handle<String> AstConsString::AllocateFlat<Isolate>(Isolate* isolate) const;
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Handle<String> AstConsString::AllocateFlat<LocalIsolate>(
        LocalIsolate* isolate) const;

std::forward_list<AstRawStringWrapper> AstConsString::ToRawStrings() const {
  std::forward_list<AstRawStringWrapper> result;
  if (IsEmpty()) {
    return result;
  }

  result.emplace_front(segment_.string);
  for (AstConsString::Segment* current = segment_.next; current != nullptr;
       current = current->next) {
    result.emplace_front(current->string);
  }
  return result;
}

AstStringConstants::AstStringConstants(Isolate* isolate, uint64_t hash_seed)
    : zone_(isolate->allocator(), ZONE_NAME),
      string_table_(ZoneAllocationPolicy(&zone_)),
      hash_seed_(hash_seed) {
  DCHECK_EQ(ThreadId::Current(), isolate->thread_id());
#define F(name, str)                                                           \
  if (FLAG_finalize_streaming_on_background) {                                 \
    name##_string_ = AstRawStringWrapper(isolate->factory()->name##_string()); \
  } else {                                                                     \
    const char* data = str;                                                    \
    Vector<const uint8_t> literal(reinterpret_cast<const uint8_t*>(data),      \
                                  static_cast<int>(strlen(data)));             \
    uint32_t hash_field = StringHasher::HashSequentialString<uint8_t>(         \
        literal.begin(), literal.length(), hash_seed_);                        \
    AstRawString* name##_string =                                              \
        zone_.New<AstRawString>(true, literal, hash_field);                    \
    /* The Handle returned by the factory is located on the roots */           \
    /* array, not on the temporary HandleScope, so this is safe.  */           \
    name##_string->set_string(isolate->factory()->name##_string());            \
    name##_string_ = AstRawStringWrapper(name##_string);                       \
  }                                                                            \
  string_table_.InsertNew(name##_string_, name##_string_->Hash());
  AST_STRING_CONSTANTS(F)
#undef F
}

AstRawStringWrapper AstValueFactory::GetOneByteStringInternal(
    Vector<const uint8_t> literal) {
  if (literal.length() == 1 && literal[0] < kMaxOneCharStringValue) {
    int key = literal[0];
    if (V8_UNLIKELY(one_character_strings_[key] == nullptr)) {
      uint32_t hash_field = StringHasher::HashSequentialString<uint8_t>(
          literal.begin(), literal.length(), hash_seed_);
      one_character_strings_[key] = GetString(hash_field, true, literal);
    }
    return one_character_strings_[key];
  }
  uint32_t hash_field = StringHasher::HashSequentialString<uint8_t>(
      literal.begin(), literal.length(), hash_seed_);
  return GetString(hash_field, true, literal);
}

AstRawStringWrapper AstValueFactory::GetTwoByteStringInternal(
    Vector<const uint16_t> literal) {
  uint32_t hash_field = StringHasher::HashSequentialString<uint16_t>(
      literal.begin(), literal.length(), hash_seed_);
  return GetString(hash_field, false, Vector<const byte>::cast(literal));
}

AstRawStringWrapper AstValueFactory::GetString(Handle<String> literal) {
  if (FLAG_finalize_streaming_on_background) {
    if (literal->IsInternalizedString()) {
      // Internalize the string first to make the comparison during lookup
      // cheap. literal =
      //     local_isolate_->string_table()->LookupString(local_isolate_,
      //     literal);
      AstRawStringMap::Entry* entry = string_table_.LookupOrInsert(
          literal, literal->Hash(),
          [&]() { return AstRawStringWrapper(literal); },
          []() { return base::NoHashMapValue(); });
      return entry->key;
    } else {
      // Whatever.
      return AstRawStringWrapper(literal);
    }
  }

  DisallowHeapAllocation no_gc;
  String::FlatContent content = literal->GetFlatContent(no_gc);
  if (content.IsOneByte()) {
    return GetOneByteStringInternal(content.ToOneByteVector());
  } else {
    DCHECK(content.IsTwoByte());
    return GetTwoByteStringInternal(content.ToUC16Vector());
  }
}

AstRawStringWrapper AstValueFactory::CloneFromOtherFactory(
    AstRawStringWrapper string) {
  const AstRawString* raw_string = string.ast_string();
  return GetString(
      raw_string->hash_field(), raw_string->is_one_byte(),
      Vector<const byte>(raw_string->raw_data(), raw_string->byte_length()));
}

AstConsString* AstValueFactory::NewConsString() {
  return zone()->New<AstConsString>();
}

AstConsString* AstValueFactory::NewConsString(AstRawStringWrapper str) {
  return NewConsString()->AddString(zone(), str);
}

AstConsString* AstValueFactory::NewConsString(AstRawStringWrapper str1,
                                              AstRawStringWrapper str2) {
  return NewConsString()->AddString(zone(), str1)->AddString(zone(), str2);
}

template <typename LocalIsolate>
void AstValueFactory::Internalize(LocalIsolate* isolate) {
  if (!zone_) return;

  // Strings need to be internalized before values, because values refer to
  // strings.
  for (AstRawString* current = strings_; current != nullptr;) {
    AstRawString* next = current->next();
    current->Internalize(isolate);
    current = next;
  }

  ResetStrings();
  zone_ = nullptr;
}
template EXPORT_TEMPLATE_DEFINE(
    V8_EXPORT_PRIVATE) void AstValueFactory::Internalize(Isolate* isolate);
template EXPORT_TEMPLATE_DEFINE(
    V8_EXPORT_PRIVATE) void AstValueFactory::Internalize(LocalIsolate* isolate);

AstRawStringWrapper AstValueFactory::GetString(
    uint32_t hash_field, bool is_one_byte, Vector<const byte> literal_bytes) {
  // literal_bytes here points to whatever the user passed, and this is OK
  // because we use vector_compare (which checks the contents) to compare
  // against the AstRawStrings which are in the string_table_. We should not
  // return this AstRawString.
  AstRawString key(is_one_byte, literal_bytes, hash_field);
  AstRawStringMap::Entry* entry = string_table_.LookupOrInsert(
      &key, key.Hash(),
      [&]() {
        if (FLAG_finalize_streaming_on_background) {
          key.Internalize(local_isolate_);
          return AstRawStringWrapper(key.string());
        } else {
          // Copy literal contents for later comparison.
          int length = literal_bytes.length();
          byte* new_literal_bytes = zone()->NewArray<byte>(length);
          memcpy(new_literal_bytes, literal_bytes.begin(), length);
          AstRawString* new_string = zone()->New<AstRawString>(
              is_one_byte, Vector<const byte>(new_literal_bytes, length),
              hash_field);
          CHECK_NOT_NULL(new_string);
          AddString(new_string);
          return AstRawStringWrapper(new_string);
        }
      },
      []() { return base::NoHashMapValue(); });
  return entry->key;
}

}  // namespace internal
}  // namespace v8
