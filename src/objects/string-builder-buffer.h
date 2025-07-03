// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_STRING_BUILDER_BUFFER_H_
#define V8_OBJECTS_STRING_BUILDER_BUFFER_H_

#include "src/objects/string.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8::internal {

namespace maglev {
class MaglevAssembler;
}

using SBufferT = ByteArray;

// TODO: kMaxFixedArrayCapacity is MUCH too low to fit String::kMaxSize. Fix it.
// TODO: CSA allocation may exceed IsValidPositiveSmi.
// TODO: 2-byte support.
// TODO: IsInPlaceInternalizableString -> Figure out our internalization story.
// Ideally we should be able to in-place internalize just like seq strings.

V8_OBJECT class StringBuilderBuffer : public String {
 public:
  static constexpr int kMaxIndex = std::numeric_limits<uint32_t>::max();

  // TODO: TwoByte support.
  static constexpr bool kSupportsTwoByte = false;

  enum Encoding {
    kOneByte,
    kTwoByte,
  };

  enum Structure {
    kContiguous,     // Char contents are continguous.
    kNoncontiguous,  // Two slices: [start_index..capacity], [0..end_index].
  };

  template <typename IsolateT>
  static Tagged<StringBuilderBuffer> Concat(
      IsolateT* isolate, Handle<String> l, Handle<String> r, uint32_t length,
      Encoding encoding, AllocationType allocation = AllocationType::kYoung);

  template <typename IsolateT>
  static Tagged<StringBuilderBuffer> New(
      IsolateT* isolate, Handle<SBufferT> buffer, uint32_t length,
      uint32_t start_index, uint32_t end_index, Encoding encoding,
      Structure variant, AllocationType allocation = AllocationType::kYoung);

  V8_INLINE bool IsFlat() const;

  inline uint32_t start_index() const { return start_index_; }
  inline uint32_t end_index() const { return end_index_; }

  inline Tagged<SBufferT> buffer() const;
  inline void set_buffer(Tagged<SBufferT> value, WriteBarrierMode mode);

  // TODO: TwoByte.
  uint8_t* GetChars(const DisallowGarbageCollection& no_gc);
  base::Vector<uint8_t> first_part() const;
  base::Vector<uint8_t> second_part() const;

  // Returns the character at index.
  // Note: MUST be implemented to override default behavior in String::Get.
  uint16_t Get(uint32_t index,
               const SharedStringAccessGuardIfNeeded& access_guard) const;

  DECL_PRINTER(StringBuilderBuffer)
  DECL_VERIFIER(StringBuilderBuffer)
  static constexpr int AllocatedSize() { return sizeof(StringBuilderBuffer); }

  // TODO: Like ConsString.
  // TODO: Consider re-enabling value 13.
  static constexpr uint32_t kMinLength = 0;

  // TODO: Dump end_index_ since we already have start and length.
  // TODO: Inplace flatten - allow packing into buffer_?
 private:
  // Indices into the circular buffer.
  uint32_t start_index_;
  uint32_t end_index_;
  TaggedMember<SBufferT> buffer_;

  friend struct ObjectTraits<StringBuilderBuffer>;
  friend class TorqueGeneratedStringBuilderBufferAsserts;
  friend class maglev::MaglevAssembler;
  friend class CodeStubAssembler;
  friend class SB;
  friend class StringBuilderBufferAssembler;
  friend class StringBuiltinsAssembler;
  friend class ToDirectStringAssembler;
} V8_OBJECT_END;

template <>
struct ObjectTraits<StringBuilderBuffer> {
  using BodyDescriptor =
      FixedBodyDescriptor<offsetof(StringBuilderBuffer, buffer_),
                          sizeof(StringBuilderBuffer),
                          sizeof(StringBuilderBuffer)>;
};

// - A circular buffer, i.e. data may cross the buffer start- and end points.
// - `start_index` is inclusive, `end_index` is exclusive.
// - The buffer is now allowed to be empty. That means that the edge case of
//   `start_index == end_index` represents a fully-filled buffer.
// - The buffer is contiguous iff `start_index < end_index`. Otherwise it is
//   disjunct and consists of two parts that are themselves contiguous,
//   first: [start_index, capacity] and second: [0, end_index].
class SBuffer : public AllStatic {
 public:
  static uint32_t GrowthStrategy(uint32_t current_capacity,
                                 uint32_t data_byte_length);

  static bool IsAppendableAt(Tagged<SBufferT> buffer, uint32_t index,
                             uint32_t length, uint32_t current_start_index,
                             uint32_t current_end_index);
  static uint32_t Append(Tagged<SBufferT> buffer, Tagged<String> s,
                         uint32_t current_end_index);
  static bool IsPrependableAt(Tagged<SBufferT> buffer, uint32_t index,
                              uint32_t length, uint32_t current_start_index,
                              uint32_t current_end_index);
  static uint32_t Prepend(Tagged<SBufferT> buffer, Tagged<String> s,
                          uint32_t current_start_index);
  template <typename IsolateT>
  static Tagged<SBufferT> New(IsolateT* isolate,
                              Handle<StringBuilderBuffer> fst,
                              Handle<String> snd, AllocationType allocation);
  template <typename IsolateT>
  static Tagged<SBufferT> New(IsolateT* isolate, Handle<String> fst,
                              Handle<StringBuilderBuffer> snd,
                              AllocationType allocation);
  template <typename IsolateT>
  static Tagged<SBufferT> New(IsolateT* isolate, Handle<String> fst,
                              Handle<String> snd, AllocationType allocation);
  template <typename IsolateT>
  static Tagged<SBufferT> New(IsolateT* isolate,
                              Handle<StringBuilderBuffer> fst,
                              AllocationType allocation);
  static uint32_t capacity(Tagged<SBufferT> buffer);
  static uint32_t start_index(Tagged<SBufferT> buffer);
  static void set_start_index(Tagged<SBufferT> buffer, uint32_t value);
  static uint32_t end_index(Tagged<SBufferT> buffer);
  static void set_end_index(Tagged<SBufferT> buffer, uint32_t value);
  static uint32_t index_mask(Tagged<SBufferT> buffer);
  static void set_index_mask(Tagged<SBufferT> buffer, uint32_t value);
  static uint8_t* char_begin(Tagged<SBufferT> buffer);
  // These return the next dst_index after copying the given range.
  static uint32_t CopyTo(Tagged<SBufferT> dst, uint32_t dst_index,
                         Tagged<String> src, uint32_t src_index,
                         uint32_t length);
  static uint32_t CopyTo(Tagged<SBufferT> dst, uint32_t dst_index,
                         const uint8_t* src, uint32_t length);
  static uint32_t CopyTo(Tagged<SBufferT> dst, uint32_t dst_index,
                         Tagged<SBufferT> src, uint32_t src_index,
                         uint32_t length);

  static constexpr int kInitialCapacity = 32;  // TODO: Tweak.
  static constexpr int kStartIndexIndex = 0;   // 4 bytes.
  static constexpr int kEndIndexIndex = 4;     // 4 bytes.
  static constexpr int kIndexMaskIndex = 8;    // 4 bytes.
  static constexpr int kFirstCharIndex = 12;
};

class SB : public AllStatic {
 public:
  template <typename IsolateT>
  static Tagged<StringBuilderBuffer> StringAdd(IsolateT* isolate,
                                               Handle<String> l,
                                               Handle<String> r,
                                               AllocationType allocation);
  template <typename IsolateT>
  static Tagged<StringBuilderBuffer> StringAdd(IsolateT* isolate,
                                               Handle<StringBuilderBuffer> l,
                                               Handle<String> r,
                                               AllocationType allocation);
  template <typename IsolateT>
  static Tagged<StringBuilderBuffer> StringAdd(IsolateT* isolate,
                                               Handle<String> l,
                                               Handle<StringBuilderBuffer> r,
                                               AllocationType allocation);
  template <typename IsolateT>
  static Tagged<StringBuilderBuffer> StringAdd(IsolateT* isolate,
                                               Handle<StringBuilderBuffer> l,
                                               Handle<StringBuilderBuffer> r,
                                               AllocationType allocation);
  static Tagged<String> Flatten(Isolate* isolate, Handle<StringBuilderBuffer> s,
                                AllocationType allocation);

  // For the rare case when we actually need a SeqString.
  static Tagged<String> ToSequential(Isolate* isolate,
                                     Handle<StringBuilderBuffer> s,
                                     AllocationType allocation);

  // We have to provide this API since it's used in a bunch of places; i.e. we
  // must provide a way to flatten *a substring* of the given string into the
  // provided buffer.
  template <typename SinkCharT>
  static void WriteToFlat(Tagged<StringBuilderBuffer> source, SinkCharT* sink,
                          uint32_t start, uint32_t length,
                          const SharedStringAccessGuardIfNeeded& access_guard);
};

extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE) void SB::WriteToFlat(
    Tagged<StringBuilderBuffer>, uint8_t*, uint32_t, uint32_t,
    const SharedStringAccessGuardIfNeeded&);
extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE) void SB::WriteToFlat(
    Tagged<StringBuilderBuffer>, uint16_t*, uint32_t, uint32_t,
    const SharedStringAccessGuardIfNeeded&);

#define Y(...) __VA_ARGS__
#define ISOLATE_TEMPLATE_FUNCTION_LIST(V, ISOLATE_T)                         \
  V(Y(Tagged<StringBuilderBuffer> StringBuilderBuffer::Concat(               \
      ISOLATE_T*, Handle<String>, Handle<String>, uint32_t, Encoding,        \
      AllocationType)))                                                      \
  V(Y(Tagged<StringBuilderBuffer> StringBuilderBuffer::New(                  \
      ISOLATE_T*, Handle<SBufferT>, uint32_t, uint32_t, uint32_t, Encoding,  \
      Structure, AllocationType)))                                           \
  V(Y(Tagged<SBufferT> SBuffer::New(ISOLATE_T*, Handle<StringBuilderBuffer>, \
                                    Handle<String>, AllocationType)))        \
  V(Y(Tagged<SBufferT> SBuffer::New(ISOLATE_T*, Handle<String>,              \
                                    Handle<StringBuilderBuffer>,             \
                                    AllocationType)))                        \
  V(Y(Tagged<SBufferT> SBuffer::New(ISOLATE_T*, Handle<String>,              \
                                    Handle<String>, AllocationType)))        \
  V(Y(Tagged<SBufferT> SBuffer::New(ISOLATE_T*, Handle<StringBuilderBuffer>, \
                                    AllocationType)))                        \
  V(Y(Tagged<StringBuilderBuffer> SB::StringAdd(                             \
      ISOLATE_T*, Handle<String>, Handle<String>, AllocationType)))          \
  V(Y(Tagged<StringBuilderBuffer> SB::StringAdd(                             \
      ISOLATE_T*, Handle<StringBuilderBuffer>, Handle<String>,               \
      AllocationType)))                                                      \
  V(Y(Tagged<StringBuilderBuffer> SB::StringAdd(ISOLATE_T*, Handle<String>,  \
                                                Handle<StringBuilderBuffer>, \
                                                AllocationType)))            \
  V(Y(Tagged<StringBuilderBuffer> SB::StringAdd(                             \
      ISOLATE_T*, Handle<StringBuilderBuffer>, Handle<StringBuilderBuffer>,  \
      AllocationType)))

#define DECL_TEMPLATE(F) \
  extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE) F;
ISOLATE_TEMPLATE_FUNCTION_LIST(DECL_TEMPLATE, Isolate)
ISOLATE_TEMPLATE_FUNCTION_LIST(DECL_TEMPLATE, LocalIsolate)
#undef DECL_TEMPLATE

}  // namespace v8::internal

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_STRING_BUILDER_BUFFER_H_
