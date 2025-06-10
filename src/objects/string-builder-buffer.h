// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_STRING_BUILDER_BUFFER_H_
#define V8_OBJECTS_STRING_BUILDER_BUFFER_H_

#include "src/objects/string.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8::internal {

using SBufferT = ByteArray;

V8_OBJECT class StringBuilderBuffer : public String {
 public:
  static constexpr int kMaxIndex = std::numeric_limits<uint32_t>::max();

  // TODO: TwoByte support.
  enum Encoding {
    kOneByte,
    kTwoByte,
  };

  static Tagged<StringBuilderBuffer> Concat(
      Isolate* isolate, Handle<String> l, Handle<String> r, uint32_t length,
      Encoding encoding, AllocationType allocation = AllocationType::kYoung);

  static Tagged<StringBuilderBuffer> New(
      Isolate* isolate, Handle<SBufferT> buffer, uint32_t length,
      uint32_t start_index, uint32_t end_index, Encoding encoding,
      AllocationType allocation = AllocationType::kYoung);

  inline uint32_t start_index() const { return start_index_; }
  inline uint32_t end_index() const { return end_index_; }

  inline Tagged<SBufferT> buffer() const;
  inline void set_buffer(Tagged<SBufferT> value, WriteBarrierMode mode);

  DECL_PRINTER(StringBuilderBuffer)
  DECL_VERIFIER(StringBuilderBuffer)
  static constexpr int AllocatedSize() { return sizeof(StringBuilderBuffer); }

  // TODO: Like ConsString.
  // TODO: Consider re-enabling value 13.
  static constexpr uint32_t kMinLength = 0;

 private:
  // Indices into the circular buffer.
  uint32_t start_index_;
  uint32_t end_index_;
  TaggedMember<SBufferT> buffer_;

  friend struct ObjectTraits<StringBuilderBuffer>;
  friend class TorqueGeneratedStringBuilderBufferAsserts;
} V8_OBJECT_END;

template <>
struct ObjectTraits<StringBuilderBuffer> {
  using BodyDescriptor =
      FixedBodyDescriptor<offsetof(StringBuilderBuffer, buffer_),
                          sizeof(StringBuilderBuffer),
                          sizeof(StringBuilderBuffer)>;
};

class SBuffer : public AllStatic {
 public:
  static uint32_t GrowthStrategy(Tagged<SBufferT> buffer);

  static bool IsAppendableAt(Tagged<SBufferT> buffer, uint32_t index,
                             uint32_t length, uint32_t current_start_index,
                             uint32_t current_end_index);
  static void Append(Tagged<SBufferT> buffer, Tagged<String> s,
                     uint32_t current_end_index);
  static bool IsPrependableAt(Tagged<SBufferT> buffer, uint32_t index,
                              uint32_t length, uint32_t current_start_index,
                              uint32_t current_end_index);
  static void Prepend(Tagged<SBufferT> buffer, Tagged<String> s,
                      uint32_t current_start_index);
  static Tagged<SBufferT> New(Isolate* isolate, Handle<StringBuilderBuffer> fst,
                              Handle<String> snd, AllocationType allocation);
  static Tagged<SBufferT> New(Isolate* isolate, Handle<String> fst,
                              Handle<StringBuilderBuffer> snd,
                              AllocationType allocation);
  static Tagged<SBufferT> New(Isolate* isolate, Handle<String> fst,
                              Handle<String> snd, AllocationType allocation);
  static uint32_t capacity(Tagged<SBufferT> buffer);
  static uint32_t start_index(Tagged<SBufferT> buffer);
  static void set_start_index(Tagged<SBufferT> buffer, uint32_t value);
  static uint32_t end_index(Tagged<SBufferT> buffer);
  static void set_end_index(Tagged<SBufferT> buffer, uint32_t value);
  static uint16_t index_mask(Tagged<SBufferT> buffer);
  static void set_index_mask(Tagged<SBufferT> buffer, uint16_t value);
  static uint8_t* char_begin(Tagged<SBufferT> buffer);
  static void CopyTo(Tagged<SBufferT> dst, uint32_t dst_index,
                     const uint8_t* src, uint32_t length);
  static void CopyTo(Tagged<SBufferT> dst, uint32_t dst_index,
                     Tagged<SBufferT> src, uint32_t src_index, uint32_t length);

  static constexpr int kInitialCapacity = 32;
  static constexpr int kStartIndexIndex = 0;  // 4 bytes.
  static constexpr int kEndIndexIndex = 4;    // 4 bytes.
  static constexpr int kIndexMaskIndex = 8;   // 4 bytes.
  static constexpr int kFirstCharIndex = 12;
};

class SB : public AllStatic {
 public:
  static Tagged<StringBuilderBuffer> StringAdd(Isolate* isolate,
                                               Handle<String> l,
                                               Handle<String> r,
                                               AllocationType allocation);
  static Tagged<StringBuilderBuffer> StringAdd(Isolate* isolate,
                                               Handle<StringBuilderBuffer> l,
                                               Handle<String> r,
                                               AllocationType allocation);
  static Tagged<StringBuilderBuffer> StringAdd(Isolate* isolate,
                                               Handle<String> l,
                                               Handle<StringBuilderBuffer> r,
                                               AllocationType allocation);
  static Tagged<String> Flatten(Isolate* isolate, Handle<StringBuilderBuffer> s,
                                AllocationType allocation);
};

}  // namespace v8::internal

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_STRING_BUILDER_BUFFER_H_
