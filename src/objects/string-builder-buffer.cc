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
Tagged<StringBuilderBuffer> StringBuilderBuffer::Concat(
    Isolate* isolate, Handle<String> l, Handle<String> r, uint32_t length,
    Encoding encoding, AllocationType allocation) {
  CHECK_GE(length, kMinLength);
  DCHECK(encoding == kOneByte || encoding == kTwoByte);
  CHECK_NE(encoding, kTwoByte);  // TODO.
  DCHECK_IMPLIES(encoding == kOneByte,
                 l->IsOneByteRepresentation() && r->IsOneByteRepresentation());

  // TODO: Clean this up.
  if (IsStringBuilderBuffer(*l)) {
    return SB::StringAdd(isolate, Cast<StringBuilderBuffer>(l), r, allocation);
  } else if (IsStringBuilderBuffer(*r)) {
    return SB::StringAdd(isolate, l, Cast<StringBuilderBuffer>(r), allocation);
  }

  return SB::StringAdd(isolate, l, r, allocation);
}

// static
Tagged<StringBuilderBuffer> StringBuilderBuffer::New(
    Isolate* isolate, Handle<SBufferT> buffer, uint32_t length,
    uint32_t start_index, uint32_t end_index, Encoding encoding,
    AllocationType allocation) {
  DCHECK(encoding == kOneByte || encoding == kTwoByte);
  CHECK_NE(encoding, kTwoByte);  // TODO.

  ReadOnlyRoots roots{isolate};
  Tagged<Map> map = encoding == kOneByte
                        ? roots.string_builder_buffer_one_byte_map()
                        : roots.string_builder_buffer_two_byte_map();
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

// static
uint32_t SBuffer::GrowthStrategy(Tagged<SBufferT> buffer) {
  static_assert(StringBuilderBuffer::kMaxIndex ==
                std::numeric_limits<uint32_t>::max());
  int buffer_capacity = capacity(buffer);
  DCHECK(base::bits::IsPowerOfTwo(buffer_capacity));
  // TODO Handle very large strings.
  return buffer_capacity * 2;
}

// static
bool SBuffer::IsAppendableAt(Tagged<SBufferT> buffer, uint32_t index,
                             uint32_t length, uint32_t current_start_index,
                             uint32_t current_end_index) {
  DCHECK_EQ(current_start_index, start_index(buffer));
  DCHECK_EQ(current_end_index, end_index(buffer));
  const uint32_t current_capacity = capacity(buffer);
  uint32_t current_length = current_end_index;
  if (current_start_index != 0) {
    current_length += current_capacity - current_start_index;
  }
  // TODO: Disallow an empty length==0 SBuffer.  Then we could allow completely
  // filling the SBuffer.
  return index == current_end_index &&
         current_length + length <= current_capacity - 1;
}

// static
void SBuffer::Append(Tagged<SBufferT> buffer, Tagged<String> s,
                     uint32_t current_end_index) {
  DisallowGarbageCollection no_gc;
  DCHECK_LE(s->length(), capacity(buffer));
  DCHECK_EQ(current_end_index, end_index(buffer));
  const uint32_t end = current_end_index;
  const uint32_t length = s->length();
  DCHECK(IsAppendableAt(buffer, end, length, start_index(buffer), end));
  CopyTo(buffer, end, Cast<SeqOneByteString>(s)->GetChars(no_gc), length);
  set_end_index(buffer, end + length);
}

// static
bool SBuffer::IsPrependableAt(Tagged<SBufferT> buffer, uint32_t index,
                              uint32_t length, uint32_t current_start_index,
                              uint32_t current_end_index) {
  DCHECK_EQ(current_start_index, start_index(buffer));
  DCHECK_EQ(current_end_index, end_index(buffer));
  const uint32_t current_capacity = capacity(buffer);
  uint32_t current_length = current_end_index;
  if (current_start_index != 0) {
    current_length += current_capacity - current_start_index;
  }
  // TODO: Disallow an empty length==0 SBuffer.  Then we could allow completely
  // filling the SBuffer.
  return index == current_start_index &&
         current_length + length <= current_capacity - 1;
}

// static
void SBuffer::Prepend(Tagged<SBufferT> buffer, Tagged<String> s,
                      uint32_t current_start_index) {
  DisallowGarbageCollection no_gc;
  DCHECK_LE(s->length(), capacity(buffer));
  DCHECK_EQ(current_start_index, start_index(buffer));
  const uint32_t start = current_start_index;
  const uint32_t length = s->length();
  DCHECK(IsPrependableAt(buffer, start, length, start, end_index(buffer)));
  const uint32_t new_start = (start - length) & index_mask(buffer);
  CopyTo(buffer, new_start, Cast<SeqOneByteString>(s)->GetChars(no_gc), length);
  set_start_index(buffer, new_start);
}

// static
Tagged<SBufferT> SBuffer::New(Isolate* isolate, Handle<StringBuilderBuffer> fst,
                              Handle<String> snd, AllocationType allocation) {
  const int fst_length = fst->length();
  const int snd_length = snd->length();
  int concat_length = fst_length + snd_length;
  int length = capacity(fst->buffer());
  while (length < concat_length) {
    length = length * 2;  // TODO GrowthStrategy.
  }
  int capacity_log_2 = base::bits::WhichPowerOfTwo(length);
  int raw_length = kFirstCharIndex + length;
  auto xs = *isolate->factory()->NewByteArray(raw_length, allocation);
  DisallowGarbageCollection no_gc;
  set_start_index(xs, 0);
  set_end_index(xs, concat_length);
  set_index_mask(xs, (1 << capacity_log_2) - 1);
  CopyTo(xs, 0, fst->buffer(), fst->start_index(), fst_length);
  CopyTo(xs, fst_length, Cast<SeqOneByteString>(snd)->GetChars(no_gc),
         snd_length);
  return xs;
}

// static
Tagged<SBufferT> SBuffer::New(Isolate* isolate, Handle<String> fst,
                              Handle<StringBuilderBuffer> snd,
                              AllocationType allocation) {
  const int fst_length = fst->length();
  const int snd_length = snd->length();
  int concat_length = fst_length + snd_length;
  int length = capacity(snd->buffer());
  while (length < concat_length) {
    length = length * 2;  // TODO GrowthStrategy.
  }
  int capacity_log_2 = base::bits::WhichPowerOfTwo(length);
  int raw_length = kFirstCharIndex + length;
  auto xs = *isolate->factory()->NewByteArray(raw_length, allocation);
  DisallowGarbageCollection no_gc;
  set_start_index(xs, 0);
  set_end_index(xs, concat_length);
  set_index_mask(xs, (1 << capacity_log_2) - 1);
  CopyTo(xs, 0, Cast<SeqOneByteString>(fst)->GetChars(no_gc), fst_length);
  CopyTo(xs, fst_length, snd->buffer(), snd->start_index(), snd_length);
  return xs;
}

// static
Tagged<SBufferT> SBuffer::New(Isolate* isolate, Handle<String> fst,
                              Handle<String> snd, AllocationType allocation) {
  const int fst_length = fst->length();
  const int snd_length = snd->length();
  int concat_length = fst_length + snd_length;
  int length = kInitialCapacity;
  while (length < concat_length) {
    length = length * 2;  // TODO GrowthStrategy.
  }
  int capacity_log_2 = base::bits::WhichPowerOfTwo(length);
  int raw_length = kFirstCharIndex + length;
  auto xs = *isolate->factory()->NewByteArray(raw_length, allocation);
  DisallowGarbageCollection no_gc;
  set_start_index(xs, 0);
  set_end_index(xs, concat_length);
  set_index_mask(xs, (1 << capacity_log_2) - 1);
  CopyTo(xs, 0, Cast<SeqOneByteString>(fst)->GetChars(no_gc), fst_length);
  CopyTo(xs, fst_length, Cast<SeqOneByteString>(fst)->GetChars(no_gc),
         snd_length);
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
uint16_t SBuffer::index_mask(Tagged<SBufferT> buffer) {
  return buffer->get_int(kIndexMaskIndex);
}

// static
void SBuffer::set_index_mask(Tagged<SBufferT> buffer, uint16_t value) {
  return buffer->set_int(kIndexMaskIndex, value);
}

// static
uint8_t* SBuffer::char_begin(Tagged<SBufferT> buffer) {
  return buffer->begin() + kFirstCharIndex;
}

// static
void SBuffer::CopyTo(Tagged<SBufferT> dst, uint32_t dst_index,
                     const uint8_t* src, uint32_t length) {
  // Copying across dst end is disallowed.
  DCHECK_LE(dst_index + length, capacity(dst));
  CopyChars(char_begin(dst) + dst_index, src, length);
}

// static
void SBuffer::CopyTo(Tagged<SBufferT> dst, uint32_t dst_index,
                     Tagged<SBufferT> src, uint32_t src_index,
                     uint32_t length) {
  // Copying across dst end is disallowed.
  DCHECK_LE(dst_index + length, capacity(dst));
  int src_start_index = start_index(src);
  int src_end_index = end_index(src);
  if (src_start_index == 0 || src_end_index == 0) {
    CopyChars(char_begin(dst) + dst_index, char_begin(src) + src_index, length);
  } else {
    // Circular contents.
    const int first_length = capacity(src) - src_start_index;
    DCHECK_GT(first_length, 0);
    DCHECK_LT(first_length, length);
    CopyChars(char_begin(dst) + dst_index, char_begin(src) + src_index,
              first_length);
    CopyChars(char_begin(dst) + dst_index + first_length, char_begin(src) + 0,
              length - first_length);
  }
}

// static
Tagged<StringBuilderBuffer> SB::StringAdd(Isolate* isolate, Handle<String> l,
                                          Handle<String> r,
                                          AllocationType allocation) {
  auto b = SBuffer::New(isolate, l, r, allocation);
  uint32_t concat_length = l->length() + r->length();
  auto encoding = StringShape{*l}.IsOneByte() && StringShape{*r}.IsOneByte()
                      ? StringBuilderBuffer::kOneByte
                      : StringBuilderBuffer::kTwoByte;
  return StringBuilderBuffer::New(isolate, handle(b, isolate), concat_length, 0,
                                  concat_length, encoding, allocation);
}

// static
Tagged<StringBuilderBuffer> SB::StringAdd(Isolate* isolate,
                                          Handle<StringBuilderBuffer> l,
                                          Handle<String> r,
                                          AllocationType allocation) {
  auto lhs = *l;
  // TODO handled flattened.
  Tagged<SBufferT> b = lhs->buffer();
  uint16_t start_index = lhs->start_index();
  uint16_t end_index = lhs->end_index();
  uint32_t r_length = r->length();
  uint32_t length = lhs->length() + r_length;
  if (V8_UNLIKELY(!SBuffer::IsAppendableAt(b, end_index, r_length,
                                           SBuffer::start_index(b),
                                           SBuffer::end_index(b)))) {
    b = SBuffer::New(isolate, l, r, allocation);
    start_index = 0;
    end_index = length;
  } else {
    SBuffer::Append(b, *r, end_index);
    end_index += r_length;
  }
  auto encoding = StringShape{*l}.IsOneByte() && StringShape{*r}.IsOneByte()
                      ? StringBuilderBuffer::kOneByte
                      : StringBuilderBuffer::kTwoByte;
  return StringBuilderBuffer::New(isolate, handle(b, isolate), length,
                                  start_index, end_index, encoding, allocation);
}

// static
Tagged<StringBuilderBuffer> SB::StringAdd(Isolate* isolate, Handle<String> l,
                                          Handle<StringBuilderBuffer> r,
                                          AllocationType allocation) {
  auto rhs = *r;
  // TODO handled flattened.
  Tagged<SBufferT> b = rhs->buffer();
  uint16_t start_index = rhs->start_index();
  uint16_t end_index = rhs->end_index();
  uint32_t l_length = l->length();
  uint32_t length = rhs->length() + l_length;
  if (V8_UNLIKELY(!SBuffer::IsPrependableAt(b, start_index, l_length,
                                            SBuffer::start_index(b),
                                            SBuffer::end_index(b)))) {
    b = SBuffer::New(isolate, l, r, allocation);
    start_index = 0;
    end_index = length;
  } else {
    SBuffer::Prepend(b, *l, start_index);
    start_index = (start_index - l_length) & SBuffer::index_mask(b);
  }
  auto encoding = StringShape{*l}.IsOneByte() && StringShape{*r}.IsOneByte()
                      ? StringBuilderBuffer::kOneByte
                      : StringBuilderBuffer::kTwoByte;
  return StringBuilderBuffer::New(isolate, handle(b, isolate), length,
                                  start_index, end_index, encoding, allocation);
}

// static
Tagged<String> SB::Flatten(Isolate* isolate, Handle<StringBuilderBuffer> s,
                           AllocationType allocation) {
  int start_index = s->start_index();
  int end_index = s->end_index();
  if (start_index == 0 || end_index == 0) {
    base::Vector<const uint8_t> v{
        SBuffer::char_begin(s->buffer()) + start_index, s->length()};
    return *isolate->factory()
                ->NewStringFromOneByte(v, allocation)
                .ToHandleChecked();
  }
  // Circular contents.
  auto b = s->buffer();
  const int length = s->length();
  const int first_length = SBuffer::capacity(b) - start_index;
  DCHECK_GT(first_length, 0);
  DCHECK_LT(first_length, length);

  Handle<SeqOneByteString> result =
      isolate->factory()
          ->NewRawOneByteString(length, allocation)
          .ToHandleChecked();

  DisallowGarbageCollection no_gc;
  uint8_t* result_chars = result->GetChars(no_gc);
  CopyChars(result_chars + 0, SBuffer::char_begin(b) + start_index,
            first_length);
  CopyChars(result_chars + first_length, SBuffer::char_begin(b) + 0,
            length - first_length);
  return *result;
}

}  // namespace v8::internal
