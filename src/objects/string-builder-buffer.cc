// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/string-builder-buffer.h"

#include "src/execution/isolate.h"
#include "src/handles/handles-inl.h"
#include "src/objects/fixed-array-inl.h"
#include "src/objects/objects-inl.h"
#include "src/objects/string-builder-buffer-inl.h"

namespace v8::internal {

// static
template <typename IsolateT>
Tagged<StringBuilderBuffer> StringBuilderBuffer::Concat(
    IsolateT* isolate, Handle<String> l, Handle<String> r, uint32_t length,
    Encoding encoding, AllocationType allocation) {
  DCHECK_GE(length, kMinLength);
  DCHECK(encoding == kOneByte || encoding == kTwoByte);
  DCHECK_NE(encoding, kTwoByte);  // TODO.
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);
  DCHECK_IMPLIES(encoding == kOneByte,
                 l->IsOneByteRepresentation() && r->IsOneByteRepresentation());

  // TODO: Handle 2 byte strings.
  // TODO: Clean this up.
  StringShape l_shape{*l}, r_shape{*r};
  if (l_shape.IsStringBuilderBuffer()) {
    if (V8_UNLIKELY(r_shape.IsStringBuilderBuffer())) {
      return SB::StringAdd(isolate, Cast<StringBuilderBuffer>(l),
                           Cast<StringBuilderBuffer>(r), allocation);
    } else {
      return SB::StringAdd(isolate, Cast<StringBuilderBuffer>(l), r,
                           allocation);
    }
  } else if (r_shape.IsStringBuilderBuffer()) {
    DCHECK(!l_shape.IsStringBuilderBuffer());
    return SB::StringAdd(isolate, l, Cast<StringBuilderBuffer>(r), allocation);
  }

  return SB::StringAdd(isolate, l, r, allocation);
}

namespace {

template <typename IsolateT>
Tagged<Map> MapFor(IsolateT* isolate, StringBuilderBuffer::Encoding encoding,
                   StringBuilderBuffer::Structure structure) {
  ReadOnlyRoots roots{isolate};
  return encoding == StringBuilderBuffer::kOneByte
             ? (structure == StringBuilderBuffer::kContiguous
                    ? roots.string_builder_buffer_direct_one_byte_map()
                    : roots.string_builder_buffer_indirect_one_byte_map())
             : (structure == StringBuilderBuffer::kContiguous
                    ? roots.string_builder_buffer_direct_two_byte_map()
                    : roots.string_builder_buffer_indirect_two_byte_map());
}

}  // namespace

// static
template <typename IsolateT>
Tagged<StringBuilderBuffer> StringBuilderBuffer::New(
    IsolateT* isolate, Handle<SBufferT> buffer, uint32_t length,
    uint32_t start_index, uint32_t end_index, Encoding encoding,
    Structure structure, AllocationType allocation) {
  DCHECK(encoding == kOneByte || encoding == kTwoByte);
  DCHECK_NE(encoding, kTwoByte);  // TODO.
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);

  Tagged<Map> map = MapFor(isolate, encoding, structure);
  // TODO: Figure out Cast / CastTraits, also below.
  Tagged<StringBuilderBuffer> result = UncheckedCast<StringBuilderBuffer>(
      isolate->factory()->NewWithImmortalMap_ForStringBuilder(map, allocation));

  DisallowGarbageCollection no_gc;
  WriteBarrierMode write_barrier_mode = result->GetWriteBarrierMode(no_gc);
  result->set_raw_hash_field(String::kEmptyHashField);
  result->set_length(length);
  result->start_index_ = start_index;
  result->end_index_ = end_index;
  result->set_buffer(*buffer, write_barrier_mode);

  return result;
}

namespace {

bool RegionIsContiguous(uint32_t start_index, uint32_t end_index) {
  return start_index < end_index || end_index == 0;
}

bool BufferIsContiguous(Tagged<SBufferT> buffer, uint32_t start_index,
                        uint32_t end_index) {
  DCHECK_EQ(start_index, SBuffer::start_index(buffer));
  DCHECK(end_index == SBuffer::end_index(buffer));
  return RegionIsContiguous(start_index, end_index);
}

uint32_t BufferLength(Tagged<SBufferT> buffer, uint32_t start_index,
                      uint32_t end_index, uint32_t capacity) {
  DCHECK_EQ(start_index, SBuffer::start_index(buffer));
  DCHECK_EQ(end_index, SBuffer::end_index(buffer));
  DCHECK_EQ(capacity, SBuffer::capacity(buffer));
  if (BufferIsContiguous(buffer, start_index, end_index)) {
    // The data range is contiguous.
    if (end_index == 0) end_index = capacity;
    return end_index - start_index;
  }
  // The non-data range is contiguous;
  return capacity - (start_index - end_index);

  // Alternative:
  // length = capacity + end_index - start_index;
  // if (length > capacity) length -= capacity;
  // Alternative:
  // return (end_index > start_index)
  //   ? end_index - start_index
  //   : capacity + end_index - start_index;
}

}  // namespace

// static
bool SBuffer::IsAppendableAt(Tagged<SBufferT> buffer, uint32_t index,
                             uint32_t length, uint32_t current_start_index,
                             uint32_t current_end_index) {
  DCHECK_EQ(current_start_index, start_index(buffer));
  DCHECK_EQ(current_end_index, end_index(buffer));
  if (index != current_end_index) return false;
  const uint32_t current_capacity = capacity(buffer);
  const uint32_t current_length = BufferLength(
      buffer, current_start_index, current_end_index, current_capacity);
  return current_length + length <= current_capacity;
}

// static
uint32_t SBuffer::Append(Tagged<SBufferT> buffer, Tagged<String> s,
                         uint32_t current_end_index) {
  DisallowGarbageCollection no_gc;
  const uint32_t end = current_end_index;
  const uint32_t length = s->length();
  DCHECK(IsAppendableAt(buffer, end, length, start_index(buffer), end));
  uint32_t new_end = CopyTo(buffer, end, s, 0, length);
  set_end_index(buffer, new_end);
  return new_end;
}

// static
bool SBuffer::IsPrependableAt(Tagged<SBufferT> buffer, uint32_t index,
                              uint32_t length, uint32_t current_start_index,
                              uint32_t current_end_index) {
  DCHECK_EQ(current_start_index, start_index(buffer));
  DCHECK_EQ(current_end_index, end_index(buffer));
  if (index != current_start_index) return false;
  const uint32_t current_capacity = capacity(buffer);
  const uint32_t current_length = BufferLength(
      buffer, current_start_index, current_end_index, current_capacity);
  return current_length + length <= current_capacity;
}

// static
uint32_t SBuffer::Prepend(Tagged<SBufferT> buffer, Tagged<String> s,
                          uint32_t current_start_index) {
  DisallowGarbageCollection no_gc;
  const uint32_t start = current_start_index;
  const uint32_t length = s->length();
  DCHECK(IsPrependableAt(buffer, start, length, start, end_index(buffer)));
  const uint32_t new_start = (start - length) & index_mask(buffer);
  const uint32_t new_end = CopyTo(buffer, new_start, s, 0, length);
  USE(new_end);
  DCHECK_EQ((new_start + length) & index_mask(buffer), new_end);
  set_start_index(buffer, new_start);
  return new_start;
}

// static
uint32_t SBuffer::GrowthStrategy(uint32_t current_capacity,
                                 uint32_t data_byte_length) {
  // TODO: Cap max capacity.
  // TODO Handle very large strings.

  // Over-reserve so the buffer is extensible.
  // TODO: A real heuristic.
  const uint32_t reserved_byte_length =
      data_byte_length + (data_byte_length >> 2);
  DCHECK(base::bits::IsPowerOfTwo(current_capacity));
  uint32_t new_capacity = current_capacity;
  while (new_capacity < reserved_byte_length) {
    new_capacity = new_capacity * 2;
  }
  return new_capacity;
}

// static
template <typename IsolateT>
Tagged<SBufferT> SBuffer::New(IsolateT* isolate,
                              Handle<StringBuilderBuffer> fst,
                              Handle<String> snd, AllocationType allocation) {
  const uint32_t fst_length = fst->length();
  const uint32_t snd_length = snd->length();
  const uint32_t length = fst_length + snd_length;
  DCHECK_GT(length, 0);
  const uint32_t new_capacity = GrowthStrategy(capacity(fst->buffer()), length);
  DCHECK_GT(new_capacity, length);
  int capacity_log_2 = base::bits::WhichPowerOfTwo(new_capacity);
  int byte_array_capacity = kFirstCharIndex + new_capacity;
  auto xs = *isolate->factory()->NewByteArray(byte_array_capacity, allocation);
  DisallowGarbageCollection no_gc;
  // Assume we're in an append-chain. Write contents to start.
  set_start_index(xs, 0);
  set_end_index(xs, length);
  set_index_mask(xs, (1 << capacity_log_2) - 1);

  const uint32_t new_end0 =
      CopyTo(xs, 0, fst->buffer(), fst->start_index(), fst_length);
  DCHECK_EQ(new_end0, fst_length);
  const uint32_t new_end1 = CopyTo(xs, fst_length, *snd, 0, snd_length);
  DCHECK(new_end1 == length || (new_end1 == 0 && length == new_capacity));
  USE(new_end0, new_end1);

  // Zero unused regions.
  int padding_size = new_capacity - length;
  memset(xs->begin() + kFirstCharIndex + new_end1, 0, padding_size);

  return xs;
}

// static
template <typename IsolateT>
Tagged<SBufferT> SBuffer::New(IsolateT* isolate, Handle<String> fst,
                              Handle<StringBuilderBuffer> snd,
                              AllocationType allocation) {
  const uint32_t fst_length = fst->length();
  const uint32_t snd_length = snd->length();
  const uint32_t length = fst_length + snd_length;
  DCHECK_GT(length, 0);
  const uint32_t new_capacity = GrowthStrategy(capacity(snd->buffer()), length);
  DCHECK_GT(new_capacity, length);
  int capacity_log_2 = base::bits::WhichPowerOfTwo(new_capacity);
  int byte_array_capacity = kFirstCharIndex + new_capacity;
  auto xs = *isolate->factory()->NewByteArray(byte_array_capacity, allocation);
  DisallowGarbageCollection no_gc;
  // Assume we're in a prepend-chain. Write contents to end.
  uint32_t start = new_capacity - length;
  set_start_index(xs, start);
  set_end_index(xs, 0);
  set_index_mask(xs, (1 << capacity_log_2) - 1);

  const uint32_t new_end0 = CopyTo(xs, start, *fst, 0, fst_length);
  DCHECK_EQ(new_end0, start + fst_length);
  const uint32_t new_end1 = CopyTo(xs, start + fst_length, snd->buffer(),
                                   snd->start_index(), snd_length);
  DCHECK_EQ(new_end1, 0);
  USE(new_end0, new_end1);

  // Zero unused regions.
  int padding_size = new_capacity - length;
  memset(xs->begin() + kFirstCharIndex, 0, padding_size);

  return xs;
}

// static
template <typename IsolateT>
Tagged<SBufferT> SBuffer::New(IsolateT* isolate, Handle<String> fst,
                              Handle<String> snd, AllocationType allocation) {
  const uint32_t fst_length = fst->length();
  const uint32_t snd_length = snd->length();
  const uint32_t length = fst_length + snd_length;
  DCHECK_GT(length, 0);
  const int new_capacity = GrowthStrategy(kInitialCapacity, length);
  DCHECK_GT(new_capacity, length);
  int capacity_log_2 = base::bits::WhichPowerOfTwo(new_capacity);
  int byte_array_capacity = kFirstCharIndex + new_capacity;
  auto xs = *isolate->factory()->NewByteArray(byte_array_capacity, allocation);
  DisallowGarbageCollection no_gc;
  set_start_index(xs, 0);
  set_end_index(xs, length);
  set_index_mask(xs, (1 << capacity_log_2) - 1);

  // Append, prepend, who knows. Write contents to start.
  const uint32_t new_end0 = CopyTo(xs, 0, *fst, 0, fst_length);
  DCHECK_EQ(new_end0, fst_length);
  const uint32_t new_end1 = CopyTo(xs, fst_length, *snd, 0, snd_length);
  DCHECK_EQ(new_end1, length);
  USE(new_end0, new_end1);

  // Zero unused regions.
  int padding_size = new_capacity - length;
  memset(xs->begin() + kFirstCharIndex + new_end1, 0, padding_size);

  return xs;
}

// static
template <typename IsolateT>
Tagged<SBufferT> SBuffer::New(IsolateT* isolate,
                              Handle<StringBuilderBuffer> fst,
                              AllocationType allocation) {
  const int length = fst->length();
  DCHECK_GT(length, 0);
  int new_capacity = capacity(fst->buffer());
  int capacity_log_2 = base::bits::WhichPowerOfTwo(new_capacity);
  int byte_array_capacity = kFirstCharIndex + new_capacity;
  auto xs = *isolate->factory()->NewByteArray(byte_array_capacity, allocation);
  DisallowGarbageCollection no_gc;
  set_start_index(xs, 0);
  auto mask = (1 << capacity_log_2) - 1;
  set_end_index(xs, length & mask);
  set_index_mask(xs, mask);

  // Append, prepend, who knows. Write contents to start.
  const uint32_t new_end =
      CopyTo(xs, 0, fst->buffer(), fst->start_index(), length);
  DCHECK_EQ(new_end, length & index_mask(xs));
  USE(new_end);

  // Zero unused regions.
  int padding_size = new_capacity - length;
  memset(xs->begin() + kFirstCharIndex + new_end, 0, padding_size);

  return xs;
}

// static
uint32_t SBuffer::capacity(Tagged<SBufferT> buffer) {
  return buffer->capacity() - kFirstCharIndex;
}

// static
uint32_t SBuffer::start_index(Tagged<SBufferT> buffer) {
  return buffer->get_int(kStartIndexIndex);
}

// static
void SBuffer::set_start_index(Tagged<SBufferT> buffer, uint32_t value) {
  return buffer->set_int(kStartIndexIndex, value);
}

// static
uint32_t SBuffer::end_index(Tagged<SBufferT> buffer) {
  return buffer->get_int(kEndIndexIndex);
}

// static
void SBuffer::set_end_index(Tagged<SBufferT> buffer, uint32_t value) {
  return buffer->set_int(kEndIndexIndex, value);
}

// static
uint32_t SBuffer::index_mask(Tagged<SBufferT> buffer) {
  return buffer->get_int(kIndexMaskIndex);
}

// static
void SBuffer::set_index_mask(Tagged<SBufferT> buffer, uint32_t value) {
  return buffer->set_int(kIndexMaskIndex, value);
}

// static
uint8_t* SBuffer::char_begin(Tagged<SBufferT> buffer) {
  return buffer->begin() + kFirstCharIndex;
}

// static
uint32_t SBuffer::CopyTo(Tagged<SBufferT> dst, uint32_t dst_index,
                         Tagged<String> src, uint32_t src_index,
                         uint32_t length) {
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);
  DCHECK(StringShape{src}.IsOneByte());

  if (V8_UNLIKELY(v8_flags.trace_string_builder)) {
    printf("CopyTo %u\n", length);
  }

  const uint32_t new_dst_index = (dst_index + length) & index_mask(dst);
  if (V8_LIKELY(new_dst_index > dst_index || new_dst_index == 0)) {
    // Copying to a single contiguous region.
    String::WriteToFlat(src, SBuffer::char_begin(dst) + dst_index, src_index,
                        length, SharedStringAccessGuardIfNeeded::NotNeeded());
  } else {
    // Copying across the buffer end.
    uint32_t cap = capacity(dst);
    uint32_t fst_length = cap - dst_index;
    DCHECK_LT(fst_length, length);
    String::WriteToFlat(src, SBuffer::char_begin(dst) + dst_index, src_index,
                        fst_length,
                        SharedStringAccessGuardIfNeeded::NotNeeded());
    uint32_t snd_length = length - fst_length;
    String::WriteToFlat(src, SBuffer::char_begin(dst) + 0,
                        src_index + fst_length, snd_length,
                        SharedStringAccessGuardIfNeeded::NotNeeded());
  }

  return new_dst_index;
}

// static
uint32_t SBuffer::CopyTo(Tagged<SBufferT> dst, uint32_t dst_index,
                         const uint8_t* src, uint32_t length) {
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);

  if (V8_UNLIKELY(v8_flags.trace_string_builder)) {
    printf("CopyTo %u\n", length);
  }

  const uint32_t new_dst_index = (dst_index + length) & index_mask(dst);
  if (V8_LIKELY(RegionIsContiguous(dst_index, new_dst_index))) {
    // Copying to a single contiguous region.
    CopyChars(char_begin(dst) + dst_index, src, length);
  } else {
    // Copying across the buffer end.
    uint32_t cap = capacity(dst);
    uint32_t fst_length = cap - dst_index;
    DCHECK_LT(fst_length, length);
    CopyChars(char_begin(dst) + dst_index, src, fst_length);
    uint32_t snd_length = length - fst_length;
    CopyChars(char_begin(dst) + 0, src + dst_index, snd_length);
    DCHECK_EQ(new_dst_index, snd_length);
  }

  return new_dst_index;
}

// static
uint32_t SBuffer::CopyTo(Tagged<SBufferT> dst, uint32_t dst_index,
                         Tagged<SBufferT> src, uint32_t src_index,
                         uint32_t length) {
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);

  if (V8_UNLIKELY(v8_flags.trace_string_builder)) {
    printf("CopyTo %u\n", length);
  }

  // Note both src and dst regions may be non-contiguous.

  const uint32_t src_end_index = (src_index + length) & index_mask(src);
  if (V8_LIKELY(RegionIsContiguous(src_index, src_end_index))) {
    // The src region is contiguous.
    return CopyTo(dst, dst_index, char_begin(src) + src_index, length);
  }

  // The src region is noncontiguous.
  uint32_t fst_length = capacity(src) - src_index;
  uint32_t snd_length = length - fst_length;
  DCHECK_NE(fst_length, 0);
  DCHECK_NE(snd_length, 0);

  CopyTo(dst, dst_index, char_begin(src) + src_index, fst_length);
  const uint32_t snd_dst_index = (dst_index + fst_length) & index_mask(dst);
  return CopyTo(dst, snd_dst_index, char_begin(src) + 0, snd_length);
}

// static
template <typename IsolateT>
Tagged<StringBuilderBuffer> SB::StringAdd(IsolateT* isolate, Handle<String> l,
                                          Handle<String> r,
                                          AllocationType allocation) {
  auto b = SBuffer::New(isolate, l, r, allocation);
  uint32_t concat_length = l->length() + r->length();
  auto encoding = StringShape{*l}.IsOneByte() && StringShape{*r}.IsOneByte()
                      ? StringBuilderBuffer::kOneByte
                      : StringBuilderBuffer::kTwoByte;
  if (V8_UNLIKELY(v8_flags.trace_string_builder)) {
    printf("SB::StringAdd(str,str) new-builder %u %s contiguous\n",
           concat_length,
           encoding == StringBuilderBuffer::kOneByte ? "one-byte" : "two-byte");
    if (v8_flags.trace_string_builder_verbose) {
      auto l_cstr = l->ToCString();
      printf("  l: %s\n", l_cstr.get());
      auto r_cstr = r->ToCString();
      printf("  r: %s\n", r_cstr.get());
    }
  }
  return StringBuilderBuffer::New(isolate, handle(b, isolate), concat_length, 0,
                                  concat_length, encoding,
                                  StringBuilderBuffer::kContiguous, allocation);
}

// static
template <typename IsolateT>
Tagged<StringBuilderBuffer> SB::StringAdd(IsolateT* isolate,
                                          Handle<StringBuilderBuffer> l,
                                          Handle<String> r,
                                          AllocationType allocation) {
  auto lhs = *l;
  // TODO handled flattened.
  Tagged<SBufferT> b = lhs->buffer();
  uint32_t start_index = lhs->start_index();
  uint32_t end_index = lhs->end_index();
  uint32_t r_length = r->length();
  uint32_t length = lhs->length() + r_length;
  auto structure = StringBuilderBuffer::kContiguous;
  auto encoding = StringShape{*l}.IsOneByte() && StringShape{*r}.IsOneByte()
                      ? StringBuilderBuffer::kOneByte
                      : StringBuilderBuffer::kTwoByte;
  if (V8_UNLIKELY(!SBuffer::IsAppendableAt(b, end_index, r_length,
                                           SBuffer::start_index(b),
                                           SBuffer::end_index(b)))) {
    if (V8_UNLIKELY(v8_flags.trace_string_builder)) {
      printf(
          "SB::StringAdd(builder,str) extend-lhs %u %s %s\n", length,
          encoding == StringBuilderBuffer::kOneByte ? "one-byte" : "two-byte",
          structure == StringBuilderBuffer::kContiguous ? "contiguous"
                                                        : "noncontiguous");
      if (v8_flags.trace_string_builder_verbose) {
        auto l_cstr = l->ToCString();
        printf("  l: %s\n", l_cstr.get());
        auto r_cstr = r->ToCString();
        printf("  r: %s\n", r_cstr.get());
      }
    }
    b = SBuffer::New(isolate, l, r, allocation);
    start_index = 0;
    end_index = length;
  } else {
    end_index = SBuffer::Append(b, *r, end_index);
    if (!BufferIsContiguous(b, start_index, end_index)) {
      structure = StringBuilderBuffer::kNoncontiguous;
    }
    if (V8_UNLIKELY(v8_flags.trace_string_builder)) {
      printf(
          "SB::StringAdd(builder,str) append-to-lhs %u %s %s\n", length,
          encoding == StringBuilderBuffer::kOneByte ? "one-byte" : "two-byte",
          structure == StringBuilderBuffer::kContiguous ? "contiguous"
                                                        : "noncontiguous");
      if (v8_flags.trace_string_builder_verbose) {
        auto l_cstr = l->ToCString();
        printf("  l: %s\n", l_cstr.get());
        auto r_cstr = r->ToCString();
        printf("  r: %s\n", r_cstr.get());
      }
    }
  }
  return StringBuilderBuffer::New(isolate, handle(b, isolate), length,
                                  start_index, end_index, encoding, structure,
                                  allocation);
}

// static
template <typename IsolateT>
Tagged<StringBuilderBuffer> SB::StringAdd(IsolateT* isolate, Handle<String> l,
                                          Handle<StringBuilderBuffer> r,
                                          AllocationType allocation) {
  auto rhs = *r;
  // TODO handled flattened.
  Tagged<SBufferT> b = rhs->buffer();
  uint32_t start_index = rhs->start_index();
  uint32_t end_index = rhs->end_index();
  uint32_t l_length = l->length();
  uint32_t length = rhs->length() + l_length;
  auto structure = StringBuilderBuffer::kContiguous;
  auto encoding = StringShape{*l}.IsOneByte() && StringShape{*r}.IsOneByte()
                      ? StringBuilderBuffer::kOneByte
                      : StringBuilderBuffer::kTwoByte;
  if (V8_UNLIKELY(!SBuffer::IsPrependableAt(b, start_index, l_length,
                                            SBuffer::start_index(b),
                                            SBuffer::end_index(b)))) {
    // TODO: New should return {b,start,end}.
    b = SBuffer::New(isolate, l, r, allocation);
    uint32_t capacity = SBuffer::capacity(b);
    end_index = 0;  // `capacity & index_mask`.
    start_index = capacity - length;
    if (V8_UNLIKELY(v8_flags.trace_string_builder)) {
      printf(
          "SB::StringAdd(builder,str) extend-rhs %u %s %s\n", length,
          encoding == StringBuilderBuffer::kOneByte ? "one-byte" : "two-byte",
          structure == StringBuilderBuffer::kContiguous ? "contiguous"
                                                        : "noncontiguous");
      if (v8_flags.trace_string_builder_verbose) {
        auto l_cstr = l->ToCString();
        printf("  l: %s\n", l_cstr.get());
        auto r_cstr = r->ToCString();
        printf("  r: %s\n", r_cstr.get());
      }
    }
  } else {
    start_index = SBuffer::Prepend(b, *l, start_index);
    if (!BufferIsContiguous(b, start_index, end_index)) {
      structure = StringBuilderBuffer::kNoncontiguous;
    }
    if (V8_UNLIKELY(v8_flags.trace_string_builder)) {
      printf(
          "SB::StringAdd(builder,str) prepend-to-rhs %u %s %s\n", length,
          encoding == StringBuilderBuffer::kOneByte ? "one-byte" : "two-byte",
          structure == StringBuilderBuffer::kContiguous ? "contiguous"
                                                        : "noncontiguous");
      if (v8_flags.trace_string_builder_verbose) {
        auto l_cstr = l->ToCString();
        printf("  l: %s\n", l_cstr.get());
        auto r_cstr = r->ToCString();
        printf("  r: %s\n", r_cstr.get());
      }
    }
  }
  return StringBuilderBuffer::New(isolate, handle(b, isolate), length,
                                  start_index, end_index, encoding, structure,
                                  allocation);
}

// static
template <typename IsolateT>
Tagged<StringBuilderBuffer> SB::StringAdd(IsolateT* isolate,
                                          Handle<StringBuilderBuffer> l,
                                          Handle<StringBuilderBuffer> r,
                                          AllocationType allocation) {
  // TODO: Consider also taking the structure into account, and avoid making
  // builders kNonContiguous.
  {
    auto lhs = *l;
    Tagged<SBufferT> b = lhs->buffer();
    uint32_t end_index = lhs->end_index();
    uint32_t r_length = r->length();
    if (V8_LIKELY(SBuffer::IsAppendableAt(b, end_index, r_length,
                                          SBuffer::start_index(b),
                                          SBuffer::end_index(b)))) {
      // Append-to-left.
      // TODO: Avoid these hacky casts.
      return SB::StringAdd(isolate, l, Cast<String>(r), allocation);
    }
  }
  {
    auto rhs = *r;
    Tagged<SBufferT> b = rhs->buffer();
    uint32_t start_index = rhs->start_index();
    uint32_t l_length = l->length();
    if (V8_LIKELY(SBuffer::IsPrependableAt(b, start_index, l_length,
                                           SBuffer::start_index(b),
                                           SBuffer::end_index(b)))) {
      // Append-to-right.
      // TODO: Avoid these hacky casts.
      return SB::StringAdd(isolate, Cast<String>(l), r, allocation);
    }
  }
  // Otherwise extend the left buffer and append-to-left.
  return SB::StringAdd(isolate, l, Cast<String>(r), allocation);
}

// static
Tagged<String> SB::Flatten(Isolate* isolate, Handle<StringBuilderBuffer> s,
                           AllocationType allocation) {
  DCHECK_EQ(s->map(), MapFor(isolate, StringBuilderBuffer::kOneByte,
                             StringBuilderBuffer::kNoncontiguous));

  Tagged<SBufferT> b = SBuffer::New(isolate, s, allocation);

  DisallowGarbageCollection no_gc;
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);
  Tagged<Map> target_map = MapFor(isolate, StringBuilderBuffer::kOneByte,
                                  StringBuilderBuffer::kContiguous);
  Tagged<StringBuilderBuffer> result = *s;
  result->set_map_safe_transition(isolate, target_map, kReleaseStore);
  result->start_index_ = 0;
  result->end_index_ = s->length();
  result->set_buffer(b, UPDATE_WRITE_BARRIER);

  return result;
}

// static
Tagged<String> SB::ToSequential(Isolate* isolate, Handle<StringBuilderBuffer> s,
                                AllocationType allocation) {
  DCHECK(StringShape{*s}.IsOneByte());
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);

  uint32_t length = s->length();
  Handle<SeqOneByteString> flat = isolate->factory()
                                      ->NewRawOneByteString(length, allocation)
                                      .ToHandleChecked();

  DisallowGarbageCollection no_gc;
  SB::WriteToFlat(*s, flat->GetChars(no_gc), 0, length,
                  SharedStringAccessGuardIfNeeded::NotNeeded());

  return *flat;
}

// static
template <typename SinkCharT>
void SB::WriteToFlat(Tagged<StringBuilderBuffer> source, SinkCharT* sink,
                     uint32_t start, uint32_t length,
                     const SharedStringAccessGuardIfNeeded& access_guard) {
  DisallowGarbageCollection no_gc;

  static_assert(!StringBuilderBuffer::kSupportsTwoByte);
  DCHECK_LE(start + length, source->length());

  auto fst = source->first_part();
  if (source->IsFlat()) {
    CopyChars(sink + 0, fst.data() + start, length);
    return;
  }

  // Circular contents.
  bool copy_from_fst = start < fst.size();
  uint32_t fst_length =
      copy_from_fst
          ? std::min(length, static_cast<uint32_t>(fst.size() - start))
          : 0;
  uint32_t snd_length = length - fst_length;
  bool copy_from_snd = snd_length != 0;

  if (copy_from_fst) {
    CopyChars(sink + 0, fst.data() + start, fst_length);
  }
  if (copy_from_snd) {
    auto snd = source->second_part();
    uint32_t snd_start =
        copy_from_fst ? 0 : static_cast<uint32_t>(start - fst.size());
    CopyChars(sink + fst_length, snd.data() + snd_start, snd_length);
  }
}

template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE) void SB::WriteToFlat(
    Tagged<StringBuilderBuffer>, uint16_t*, uint32_t, uint32_t,
    const SharedStringAccessGuardIfNeeded&);
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE) void SB::WriteToFlat(
    Tagged<StringBuilderBuffer>, uint8_t*, uint32_t, uint32_t,
    const SharedStringAccessGuardIfNeeded&);

uint8_t* StringBuilderBuffer::GetChars(const DisallowGarbageCollection& no_gc) {
  DCHECK(IsFlat());
  return SBuffer::char_begin(buffer()) + start_index();
}

base::Vector<uint8_t> StringBuilderBuffer::first_part() const {
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);
  auto b = buffer();
  uint32_t start = start_index();
  uint32_t first_length =
      (start == 0) ? length() : SBuffer::capacity(b) - start;
  return base::VectorOf(SBuffer::char_begin(b) + start, first_length);
}

base::Vector<uint8_t> StringBuilderBuffer::second_part() const {
  static_assert(!StringBuilderBuffer::kSupportsTwoByte);
  auto b = buffer();
  uint32_t start = start_index();
  if (start == 0) {
    DCHECK(IsFlat());
    return {};
  }
  uint32_t first_length = SBuffer::capacity(b) - start;
  return base::VectorOf(SBuffer::char_begin(b) + 0, length() - first_length);
}

uint16_t StringBuilderBuffer::Get(
    uint32_t index, const SharedStringAccessGuardIfNeeded& access_guard) const {
  DCHECK_LT(index, length());
  auto fst = first_part();
  if (index < fst.size()) return static_cast<uint16_t>(fst[index]);
  return static_cast<uint16_t>(second_part()[index - fst.size()]);
}

#define DEF_TEMPLATE(F) template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE) F;
ISOLATE_TEMPLATE_FUNCTION_LIST(DEF_TEMPLATE, Isolate)
ISOLATE_TEMPLATE_FUNCTION_LIST(DEF_TEMPLATE, LocalIsolate)
#undef DECL_TEMPLATE

}  // namespace v8::internal
