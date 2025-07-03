// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_STRING_BUILDER_NARY_INL_H_
#define V8_OBJECTS_STRING_BUILDER_NARY_INL_H_

#include "src/objects/string-builder-nary.h"

#if V8_STRING_BUILDER_NARY_BOOL

#include "src/objects/string-inl.h"
#include "src/objects/tagged-field-inl.h"

namespace v8::internal {

uint16_t StringBuilderNary::to_circular_index(uint16_t i) const {
  return to_circular_index(i, SList::index_mask(buffer()));
}

// static
constexpr uint16_t StringBuilderNary::to_circular_index(uint16_t i,
                                                        uint16_t index_mask) {
  DCHECK(base::bits::IsPowerOfTwo(index_mask + 1));
  return i & index_mask;
}

bool StringBuilderNary::IsFlat() const { return IsFlat(buffer_or_string()); }

bool StringBuilderNary::IsFlat(Tagged<BufferT> buffer) const {
  DCHECK_EQ(buffer, this->buffer_or_string());
  return IsString(buffer);
}

std::optional<Tagged<String>> StringBuilderNary::TryGetFlat() const {
  return TryGetFlat(buffer_or_string());
}

std::optional<Tagged<String>> StringBuilderNary::TryGetFlat(
    Tagged<BufferT> buffer) const {
  DCHECK_EQ(buffer, this->buffer_or_string());
  if (IsString(buffer)) {
    return Cast<String>(buffer);
  }
  return {};
}

Tagged<String> StringBuilderNary::GetFlatChecked() const {
  return TryGetFlat().value();
}

Tagged<BufferT> StringBuilderNary::buffer_or_string() const {
  return buffer_.load();
}

Tagged<StringList> StringBuilderNary::buffer() const {
  DCHECK(!IsFlat());
  return Cast<StringList>(buffer_.load());
}

void StringBuilderNary::set_buffer(Tagged<BufferT> value,
                                   WriteBarrierMode mode) {
  buffer_.store(this, value, mode);
}

uint16_t StringBuilderNary::Get(
    uint32_t index, const SharedStringAccessGuardIfNeeded& access_guard) const {
  DCHECK(index >= 0 && index < length());

  Tagged<StringBuilderNary> nary = this;
  while (true) {
    Tagged<BufferT> maybe_b = nary->buffer_or_string();
    if (nary->IsFlat(maybe_b)) {
      return Cast<String>(maybe_b)->Get(index, access_guard);
    }

    Tagged<StringList> b = Cast<StringList>(maybe_b);

    // Since the length of each string part is not known in advance, we have
    // to iterate left-to-right.

    Tagged<String> string;
    uint16_t i = nary->start_index();
    const uint16_t limit = nary->end_index();
    const uint16_t mask = SList::index_mask(b);
    while (V8_LIKELY(i != limit)) {
      Tagged<String> s = SList::get(b, i);
      uint32_t s_length = s->length();
      if (s_length > index) {
        string = s;
        break;
      }
      index -= s_length;
      i = (i + 1) & mask;
    }

    if (V8_LIKELY(!IsStringBuilderNary(string))) {
      return string->Get(index, access_guard);
    }

    nary = Cast<StringBuilderNary>(string);
  }

  UNREACHABLE();
}

// static
template <typename IsolateT>
Tagged<StringBuilderNary> StringBuilderNary::Concat(
    IsolateT* isolate, Handle<String> l, Handle<String> r, uint32_t length,
    Encoding encoding, AllocationType allocation, Options options) {
  DCHECK_GE(length, kMinLength);
  DCHECK(encoding == kOneByte || encoding == kTwoByte);
  DCHECK_IMPLIES(encoding == kOneByte,
                 l->IsOneByteRepresentation() && r->IsOneByteRepresentation());

  if (V8_UNLIKELY(v8_flags.string_builder_always_mutate_lhs)) {
    // Invalid in general.
    options = StringBuilderNary::kMutateInputStringBuilder;
  }

  // TODO: Clean this up.
  if (IsStringBuilderNary(*l)) {
    if (V8_UNLIKELY(v8_flags.trace_string_builder)) {
      printf("SBN::Concat append-to-lhs %u %s\n", length,
             encoding == kOneByte ? "one-byte" : "two-byte");
      i::Print(*l);
      printf("\n");
      i::Print(*r);
      printf("\n");
    }
    return NAry::StringAdd(isolate, Cast<StringBuilderNary>(l), r, encoding,
                           allocation, options);
  } else if (IsStringBuilderNary(*r) &&
             options != StringBuilderNary::kMutateInputStringBuilder) {
    // TODO: Rename that option to kMutateLhsStringBuilder and add a Rhs / both
    // operands variant.
    if (V8_UNLIKELY(v8_flags.trace_string_builder)) {
      printf("SBN::Concat append-to-rhs %u %s\n", length,
             encoding == kOneByte ? "one-byte" : "two-byte");
      i::Print(*l);
      printf("\n");
      i::Print(*r);
      printf("\n");
    }
    return NAry::StringAdd(isolate, l, Cast<StringBuilderNary>(r), allocation,
                           options);
  }

  if (V8_UNLIKELY(v8_flags.trace_string_builder)) {
    printf("SBN::Concat new-nary %u %s\n", length,
           encoding == kOneByte ? "one-byte" : "two-byte");
    i::Print(*l);
    printf("\n");
    i::Print(*r);
    printf("\n");
  }
  return NAry::StringAdd(isolate, l, r, allocation);
}

// static
template <typename IsolateT>
Tagged<StringBuilderNary> StringBuilderNary::New(
    IsolateT* isolate, Handle<BufferT> buffer, uint32_t length,
    uint16_t start_index, uint16_t end_index, Encoding encoding,
    AllocationType allocation) {
  DCHECK_GE(length, kMinLength);
  DCHECK(encoding == kOneByte || encoding == kTwoByte);
  DCHECK(IsFixedArray(*buffer));

  ReadOnlyRoots roots{isolate};
  Tagged<Map> map = encoding == kOneByte
                        ? roots.string_builder_nary_one_byte_map()
                        : roots.string_builder_nary_two_byte_map();
  // TODO: Figure out Cast / CastTraits, also below.
  Tagged<StringBuilderNary> result = UncheckedCast<StringBuilderNary>(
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
template <typename IsolateT>
Tagged<StringBuilderNary> StringBuilderNary::Update(
    IsolateT* isolate, Tagged<StringBuilderNary> sbn, Tagged<BufferT> buffer,
    uint32_t length, uint16_t start_index, uint16_t end_index,
    Encoding encoding) {
  DCHECK_GE(length, kMinLength);
  DCHECK(encoding == kOneByte || encoding == kTwoByte);
  DCHECK(IsFixedArray(buffer));
  DisallowGarbageCollection no_gc;

  ReadOnlyRoots roots{isolate};
  Tagged<Map> map = encoding == kOneByte
                        ? roots.string_builder_nary_one_byte_map()
                        : roots.string_builder_nary_two_byte_map();
  Tagged<StringBuilderNary> result = sbn;

  WriteBarrierMode write_barrier_mode = result->GetWriteBarrierMode(no_gc);
  if (map != sbn->map()) {
    if constexpr (std::is_same_v<IsolateT, Isolate>) {
      result->set_map(isolate, map);
    } else {
      result->set_map(isolate, map, kReleaseStore);
    }
  }
  result->set_length(length);
  result->start_index_ = start_index;
  result->end_index_ = end_index;
  if (buffer != result->buffer_or_string()) {
    result->set_buffer(buffer, write_barrier_mode);
  }

  return result;
}

// static
uint32_t SList::GrowthStrategy(Tagged<StringList> buffer) {
  static_assert(StringBuilderNary::kMaxIndex ==
                std::numeric_limits<uint16_t>::max());
  int buffer_capacity = capacity(buffer);
  DCHECK(base::bits::IsPowerOfTwo(buffer_capacity));
  if (buffer_capacity == StringBuilderNary::kMaxIndex) return buffer_capacity;
  return buffer_capacity * 2;
}

// static
bool SList::IsAppendableAt(Tagged<StringList> buffer, uint16_t index) {
  return IsAppendableAt(buffer, index, start_index(buffer), end_index(buffer));
}

// static
void SList::Append(Tagged<StringList> buffer, Tagged<SListElemT> s,
                   WriteBarrierMode mode) {
  Append(buffer, s, end_index(buffer), mode);
}

// static
bool SList::IsAppendableAt(Tagged<StringList> buffer, uint16_t index,
                           uint16_t current_start_index,
                           uint16_t current_end_index) {
  DCHECK_EQ(current_start_index, start_index(buffer));
  DCHECK_EQ(current_end_index, end_index(buffer));
  // SList is never empty. To make iteration easier, ensure there's always one
  // empty slot between end and start.
  return index == current_end_index &&
         ((index + 1) & index_mask(buffer)) != current_start_index;
}

// static
void SList::Append(Tagged<StringList> buffer, Tagged<SListElemT> s,
                   uint16_t current_end_index, WriteBarrierMode mode) {
  DCHECK_EQ(current_end_index, end_index(buffer));
  const uint16_t end = current_end_index;
  DCHECK(IsAppendableAt(buffer, end));
  set(buffer, end, s, mode);
  set_end_index(buffer, end + 1);
}

// static
bool SList::IsPrependableAt(Tagged<StringList> buffer, uint16_t index,
                            uint16_t current_start_index,
                            uint16_t current_end_index) {
  DCHECK_EQ(current_start_index, start_index(buffer));
  DCHECK_EQ(current_end_index, end_index(buffer));
  // SList is never empty. To make iteration easier, ensure there's always one
  // empty slot between end and start.
  return index == current_start_index &&
         ((index - 1) & index_mask(buffer)) != current_end_index;
}

// static
void SList::Prepend(Tagged<StringList> buffer, Tagged<SListElemT> s,
                    uint16_t current_start_index, WriteBarrierMode mode) {
  DCHECK_EQ(current_start_index, start_index(buffer));
  DCHECK(IsPrependableAt(buffer, current_start_index, start_index(buffer),
                         end_index(buffer)));
  uint16_t start = (current_start_index - 1) & index_mask(buffer);
  set(buffer, start, s, mode);
  set_start_index(buffer, start);
}

// static
template <typename IsolateT>
Tagged<StringList> SList::New(IsolateT* isolate,
                              Handle<StringBuilderNary> initial_contents,
                              uint32_t capacity, AllocationType allocation) {
  // TODO: Pass this in.
  int capacity_log_2 = base::bits::WhichPowerOfTwo(capacity);
  int raw_length = kFirstStringIndex + capacity;
  auto xs = *isolate->factory()->NewFixedArray(raw_length, allocation);
  DisallowGarbageCollection no_gc;
  WriteBarrierMode mode = V8_LIKELY(allocation == AllocationType::kYoung)
                              ? SKIP_WRITE_BARRIER
                              : UPDATE_WRITE_BARRIER;
  // TODO support in-place flattened views.
  // TODO try a fully flattened SList structure.
  Tagged<StringBuilderNary> raw_initial_contents = *initial_contents;
  set_start_index(xs, 0);
  set_end_index(xs, 1);
  set_index_mask(xs, (1 << capacity_log_2) - 1);
  set(xs, 0, raw_initial_contents, mode);
  // FixedArray::CopyElements(isolate, xs, kFirstStringIndex, b,
  // kFirstStringIndex,
  //                          length, mode);
  return xs;
}

// static
template <typename IsolateT>
Tagged<StringList> SList::New(IsolateT* isolate, Handle<String> fst,
                              AllocationType allocation) {
  // TODO: Pass this in.
  int capacity_log_2 = base::bits::WhichPowerOfTwo(kInitialCapacity);
  int raw_length = kFirstStringIndex + kInitialCapacity;
  auto xs = *isolate->factory()->NewFixedArray(raw_length, allocation);
  DisallowGarbageCollection no_gc;
  WriteBarrierMode mode = allocation == AllocationType::kYoung
                              ? SKIP_WRITE_BARRIER
                              : UPDATE_WRITE_BARRIER;
  set_start_index(xs, 0);
  set_end_index(xs, 1);
  set_index_mask(xs, (1 << capacity_log_2) - 1);
  set(xs, 0, *fst, mode);
  return xs;
}

// static
template <typename IsolateT>
Tagged<StringList> SList::New(IsolateT* isolate, Handle<String> fst,
                              Handle<String> snd, AllocationType allocation) {
  // TODO: Pass this in.
  int capacity_log_2 = base::bits::WhichPowerOfTwo(kInitialCapacity);
  int raw_length = kFirstStringIndex + kInitialCapacity;
  auto xs = *isolate->factory()->NewFixedArray(raw_length, allocation);
  DisallowGarbageCollection no_gc;
  WriteBarrierMode mode = allocation == AllocationType::kYoung
                              ? SKIP_WRITE_BARRIER
                              : UPDATE_WRITE_BARRIER;
  set_start_index(xs, 0);
  set_end_index(xs, 2);
  set_index_mask(xs, (1 << capacity_log_2) - 1);
  set(xs, 0, *fst, mode);
  set(xs, 1, *snd, mode);
  return xs;
}

// static
uint32_t SList::capacity(Tagged<StringList> buffer) {
  DCHECK_GE(buffer->length(), kFirstStringIndex);
  return buffer->length() - kFirstStringIndex;
  ;
}

// static
uint16_t SList::start_index(Tagged<StringList> buffer) {
  return Cast<Smi>(buffer->get(kStartIndexIndex)).value();
}

// static
void SList::set_start_index(Tagged<StringList> buffer, uint16_t value) {
  buffer->set(kStartIndexIndex, Smi::FromInt(value));
}

// static
uint16_t SList::end_index(Tagged<StringList> buffer) {
  return Cast<Smi>(buffer->get(kEndIndexIndex)).value();
}

// static
void SList::set_end_index(Tagged<StringList> buffer, uint16_t value) {
  buffer->set(kEndIndexIndex, Smi::FromInt(value));
}

// static
uint16_t SList::index_mask(Tagged<StringList> buffer) {
  return Cast<Smi>(buffer->get(kIndexMaskIndex)).value();
}

// static
void SList::set_index_mask(Tagged<StringList> buffer, uint16_t value) {
  buffer->set(kIndexMaskIndex, Smi::FromInt(value));
}

// static
Tagged<SListElemT> SList::get(Tagged<StringList> buffer, int index) {
  return Cast<SListElemT>(buffer->get(kFirstStringIndex + index));
}

// static
void SList::set(Tagged<StringList> buffer, int index, Tagged<SListElemT> value,
                WriteBarrierMode mode) {
  buffer->set(kFirstStringIndex + index, value, mode);
}

}  // namespace v8::internal

#endif  // V8_STRING_BUILDER_NARY_BOOL
#endif  // V8_OBJECTS_STRING_BUILDER_NARY_INL_H_
