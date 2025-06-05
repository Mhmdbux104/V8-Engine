// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_STRING_BUILDER_NARY_H_
#define V8_OBJECTS_STRING_BUILDER_NARY_H_

#include "src/objects/string.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8::internal {

// TODO:
// - StringList is a dedicated type.
// - Remove BufferT now that it's always a StringList.
using StringList = FixedArray;
using BufferT = UnionOf<StringList, String>;

V8_OBJECT class StringBuilderNary : public String {
 public:
  static constexpr int kMaxIndex = std::numeric_limits<uint16_t>::max();

  enum Encoding {
    kOneByte,
    kTwoByte,
  };

  enum Options {
    kNone,
    kMutateInputStringBuilder,
  };

  template <typename IsolateT>
  static inline Tagged<StringBuilderNary> Concat(
      IsolateT* isolate, Handle<String> l, Handle<String> r, uint32_t length,
      Encoding encoding, AllocationType allocation = AllocationType::kYoung,
      Options options = kNone);

  template <typename IsolateT>
  static inline Tagged<StringBuilderNary> New(
      IsolateT* isolate, Handle<BufferT> buffer, uint32_t length,
      uint16_t start_index, uint16_t end_index, Encoding encoding,
      AllocationType allocation = AllocationType::kYoung);

  template <typename IsolateT>
  static inline Tagged<StringBuilderNary> Update(
      IsolateT* isolate, Tagged<StringBuilderNary> sbn, Tagged<BufferT> buffer,
      uint32_t length, uint16_t start_index, uint16_t end_index,
      Encoding encoding);

  // Returns the character at index.
  // Note: MUST be implemented to override default behavior in String::Get.
  inline uint16_t Get(
      uint32_t index,
      const SharedStringAccessGuardIfNeeded& access_guard) const;

  uint16_t start_index() const { return start_index_; }
  uint16_t end_index() const { return end_index_; }
  void set_start_index(uint16_t value) { start_index_ = value; }
  void set_end_index(uint16_t value) { end_index_ = value; }

  // Whether the string has been in-place-flattened.
  V8_INLINE bool IsFlat() const;
  V8_INLINE bool IsFlat(Tagged<BufferT> buffer) const;
  V8_INLINE std::optional<Tagged<String>> TryGetFlat() const;
  V8_INLINE std::optional<Tagged<String>> TryGetFlat(
      Tagged<BufferT> buffer) const;
  V8_INLINE Tagged<String> GetFlatChecked() const;

  inline Tagged<BufferT> buffer_or_string() const;
  inline Tagged<StringList> buffer() const;
  inline void set_buffer(Tagged<BufferT> value, WriteBarrierMode mode);

  // The modulo arithmetic..:
  V8_INLINE uint16_t to_circular_index(uint16_t i) const;
  static constexpr uint16_t to_circular_index(uint16_t i, uint16_t index_mask);

  DECL_PRINTER(StringBuilderNary)
  DECL_VERIFIER(StringBuilderNary)
  static constexpr int AllocatedSize() { return sizeof(StringBuilderNary); }

  // TODO: Like ConsString.
  static constexpr uint32_t kMinLength = 13;

 private:
  // Indices into the circular buffer.
  uint16_t start_index_;
  uint16_t end_index_;  // Exclusive.
  TaggedMember<BufferT> buffer_;

  friend struct ObjectTraits<StringBuilderNary>;
  friend class TorqueGeneratedStringBuilderNaryAsserts;
  friend class NAry;
  friend class NaryAssembler;
  friend class CodeStubAssembler;
  friend class StringBuiltinsAssembler;
  friend class ToDirectStringAssembler;
} V8_OBJECT_END;

template <>
struct ObjectTraits<StringBuilderNary> {
  using BodyDescriptor =
      FixedBodyDescriptor<offsetof(StringBuilderNary, buffer_),
                          sizeof(StringBuilderNary), sizeof(StringBuilderNary)>;
};

// TODO: This will collapse to just `String` once StringBuilderNary derives from
// String.
// TODO: Rename or remove.
using SListElemT = String;

// TODO: There are two main strategies to try:
// - The generic n-ary tree.
// - A flat vector, i.e. all elements must be flat.
class SList : public AllStatic {
 public:
  static V8_INLINE uint32_t GrowthStrategy(Tagged<StringList> buffer);

  static V8_INLINE bool IsAppendableAt(Tagged<StringList> buffer,
                                       uint16_t index,
                                       uint16_t current_start_index,
                                       uint16_t current_end_index);
  static V8_INLINE void Append(Tagged<StringList> buffer, Tagged<SListElemT> s,
                               uint16_t current_end_index,
                               WriteBarrierMode mode);
  static V8_INLINE bool IsAppendableAt(Tagged<StringList> buffer,
                                       uint16_t index);
  static V8_INLINE void Append(Tagged<StringList> buffer, Tagged<SListElemT> s,
                               WriteBarrierMode mode);
  static V8_INLINE bool IsPrependableAt(Tagged<StringList> buffer,
                                        uint16_t index,
                                        uint16_t current_start_index,
                                        uint16_t current_end_index);
  static V8_INLINE void Prepend(Tagged<StringList> buffer, Tagged<SListElemT> s,
                                uint16_t current_start_index,
                                WriteBarrierMode mode);
  template <typename IsolateT>
  static V8_INLINE Tagged<StringList> New(
      IsolateT* isolate, Handle<StringBuilderNary> initial_contents,
      uint32_t capacity, AllocationType allocation);
  template <typename IsolateT>
  static V8_INLINE Tagged<StringList> New(IsolateT* isolate, Handle<String> fst,
                                          AllocationType allocation);
  template <typename IsolateT>
  static V8_INLINE Tagged<StringList> New(IsolateT* isolate, Handle<String> fst,
                                          Handle<String> snd,
                                          AllocationType allocation);
  static V8_INLINE uint32_t capacity(Tagged<StringList> buffer);
  static V8_INLINE uint16_t start_index(Tagged<StringList> buffer);
  static V8_INLINE void set_start_index(Tagged<StringList> buffer,
                                        uint16_t value);
  static V8_INLINE uint16_t end_index(Tagged<StringList> buffer);
  static V8_INLINE void set_end_index(Tagged<StringList> buffer,
                                      uint16_t value);
  static V8_INLINE uint16_t index_mask(Tagged<StringList> buffer);
  static V8_INLINE void set_index_mask(Tagged<StringList> buffer,
                                       uint16_t value);
  static V8_INLINE Tagged<SListElemT> get(Tagged<StringList> buffer, int index);
  static V8_INLINE void set(Tagged<StringList> buffer, int index,
                            Tagged<SListElemT> value, WriteBarrierMode mode);

  static constexpr int kInitialCapacity = 4;

  static constexpr int kStartIndexIndex = 0;
  static constexpr int kEndIndexIndex = 1;
  static constexpr int kIndexMaskIndex = 2;
  static constexpr int kFirstStringIndex = 3;
};

class NAry : public AllStatic {
 public:
  template <typename IsolateT>
  static Tagged<StringBuilderNary> StringAdd(IsolateT* isolate,
                                             Handle<String> l, Handle<String> r,
                                             AllocationType allocation);
  template <typename IsolateT>
  static Tagged<StringBuilderNary> StringAdd(
      IsolateT* isolate, Handle<StringBuilderNary> l, Handle<String> r,
      StringBuilderNary::Encoding encoding, AllocationType allocation,
      StringBuilderNary::Options options);
  template <typename IsolateT>
  static Tagged<StringBuilderNary> StringAdd(
      IsolateT* isolate, Handle<String> l, Handle<StringBuilderNary> r,
      AllocationType allocation, StringBuilderNary::Options options);
  static Tagged<String> Flatten(Isolate* isolate, Handle<StringBuilderNary> s,
                                AllocationType allocation);

  // We have to provide this API since it's used in a bunch of places; i.e. we
  // must provide a way to flatten *a substring* of the given string into the
  // provided buffer.
  template <typename SinkCharT>
  static void WriteToFlat(Tagged<StringBuilderNary> source, SinkCharT* sink,
                          uint32_t start, uint32_t length,
                          const SharedStringAccessGuardIfNeeded& access_guard);
};

extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> StringBuilderNary::Concat(
        Isolate*, Handle<String>, Handle<String>, uint32_t, Encoding,
        AllocationType, StringBuilderNary::Options);
extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> StringBuilderNary::Concat(
        LocalIsolate*, Handle<String>, Handle<String>, uint32_t, Encoding,
        AllocationType, StringBuilderNary::Options);
extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> StringBuilderNary::New(Isolate*, Handle<BufferT>,
                                                     uint32_t, uint16_t,
                                                     uint16_t, Encoding,
                                                     AllocationType);
extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> StringBuilderNary::New(LocalIsolate*,
                                                     Handle<BufferT>, uint32_t,
                                                     uint16_t, uint16_t,
                                                     Encoding, AllocationType);

extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> NAry::StringAdd(Isolate*, Handle<String>,
                                              Handle<String>, AllocationType);
extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> NAry::StringAdd(LocalIsolate*, Handle<String>,
                                              Handle<String>, AllocationType);
extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> NAry::StringAdd(Isolate*,
                                              Handle<StringBuilderNary>,
                                              Handle<String>,
                                              StringBuilderNary::Encoding,
                                              AllocationType,
                                              StringBuilderNary::Options);
extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> NAry::StringAdd(LocalIsolate*,
                                              Handle<StringBuilderNary>,
                                              Handle<String>,
                                              StringBuilderNary::Encoding,
                                              AllocationType,
                                              StringBuilderNary::Options);
extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> NAry::StringAdd(Isolate*, Handle<String>,
                                              Handle<StringBuilderNary>,
                                              AllocationType,
                                              StringBuilderNary::Options);
extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> NAry::StringAdd(LocalIsolate*, Handle<String>,
                                              Handle<StringBuilderNary>,
                                              AllocationType,
                                              StringBuilderNary::Options);

extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE) void NAry::
    WriteToFlat(Tagged<StringBuilderNary>, uint8_t*, uint32_t, uint32_t,
                const SharedStringAccessGuardIfNeeded&);
extern template EXPORT_TEMPLATE_DECLARE(V8_EXPORT_PRIVATE) void NAry::
    WriteToFlat(Tagged<StringBuilderNary>, uint16_t*, uint32_t, uint32_t,
                const SharedStringAccessGuardIfNeeded&);

class StringBuilderNaryIterator {
 public:
  inline StringBuilderNaryIterator() = default;
  inline explicit StringBuilderNaryIterator(Tagged<StringBuilderNary> root) {
    Reset(root);
  }

  StringBuilderNaryIterator(const StringBuilderNaryIterator&) = delete;
  StringBuilderNaryIterator& operator=(const StringBuilderNaryIterator&) =
      delete;

  void Reset(Tagged<StringBuilderNary> root);

  // Returns nullptr when complete.
  Tagged<String> Next();

 private:
  // This implementation is similar to the internal wtf_stack_t.
  struct elem_t {
    Tagged<BufferT> slist;
    uint16_t next_index, end_index;
    bool is_null() const { return slist.is_null(); }
  };
  using stack_t = base::SmallVector<elem_t, 32>;

  stack_t stack_;
  const DisallowGarbageCollection no_gc;
};

}  // namespace v8::internal

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_STRING_BUILDER_NARY_H_
