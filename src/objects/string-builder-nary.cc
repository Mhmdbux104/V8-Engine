// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/string-builder-nary.h"

#if V8_STRING_BUILDER_NARY_BOOL

#include "src/execution/isolate.h"
#include "src/handles/handles-inl.h"
#include "src/objects/fixed-array-inl.h"
#include "src/objects/objects-inl.h"
#include "src/objects/string-builder-nary-inl.h"

namespace v8::internal {

// static
template <typename IsolateT>
Tagged<StringBuilderNary> NAry::StringAdd(IsolateT* isolate, Handle<String> l,
                                          Handle<String> r,
                                          AllocationType allocation) {
  auto b = SList::New(isolate, l, r, allocation);
  auto encoding = StringShape{*l}.IsOneByte() && StringShape{*r}.IsOneByte()
                      ? StringBuilderNary::kOneByte
                      : StringBuilderNary::kTwoByte;
  return StringBuilderNary::New(isolate, handle(b, isolate),
                                l->length() + r->length(), 0, 2, encoding,
                                allocation);
}

// static
template <typename IsolateT>
Tagged<StringBuilderNary> NAry::StringAdd(IsolateT* isolate,
                                          Handle<StringBuilderNary> l,
                                          Handle<String> r,
                                          StringBuilderNary::Encoding encoding,
                                          AllocationType allocation,
                                          StringBuilderNary::Options options) {
  // TODO
  // - Pass through encoding from Concat.
  // - Remove in-place-flattened special case.
  // - Remove buffer cast/dual type.
  // - Deref r earlier (and reset after alloc).
  // - Inline more of the Concat call chain.
  //    IsAppendableAt
  //    accessors
  //    Append
  //    GrowthStrategy

  DCHECK_NE(*r, GetReadOnlyRoots().empty_string());

  // Append-to-l.
  auto lhs = *l;
  const uint32_t lhs_length = lhs->length();

  Tagged<BufferT> maybe_b = lhs->buffer_or_string();
  Tagged<StringList> b;
  if (lhs->IsFlat(maybe_b)) {
    DCHECK_EQ(lhs->start_index(), 0);
    DCHECK_EQ(lhs->end_index(), 1);
    b = SList::New(isolate, handle(Cast<String>(maybe_b), isolate),
                   AllocationType::kYoung);
    lhs = *l;
  } else {
    b = Cast<StringList>(maybe_b);
  }

  uint16_t start_index = lhs->start_index();
  uint16_t end_index = lhs->end_index();
  WriteBarrierMode mode = UPDATE_WRITE_BARRIER;
  if (V8_UNLIKELY(!SList::IsAppendableAt(b, end_index))) {
    if (V8_LIKELY(allocation == AllocationType::kYoung)) {
      mode = SKIP_WRITE_BARRIER;
    }
    b = SList::New(isolate, l, SList::GrowthStrategy(b), allocation);
    start_index = 0;
    end_index = 1;
    // TODO: Otherwise we get a self-referential structure.
    options = StringBuilderNary::kNone;
  }
  auto rhs = *r;
  SList::Append(b, rhs, end_index, mode);
  uint32_t length = lhs_length + rhs->length();
  if (options == StringBuilderNary::kMutateInputStringBuilder) {
    return StringBuilderNary::Update(isolate, lhs, b, length, start_index,
                                     end_index + 1, encoding);
  }
  return StringBuilderNary::New(isolate, handle(b, isolate), length,
                                start_index, end_index + 1, encoding,
                                allocation);
}

// static
template <typename IsolateT>
Tagged<StringBuilderNary> NAry::StringAdd(IsolateT* isolate, Handle<String> l,
                                          Handle<StringBuilderNary> r,
                                          AllocationType allocation,
                                          StringBuilderNary::Options options) {
  DCHECK_NE(*l, GetReadOnlyRoots().empty_string());

  // Prepend-to-r.
  auto rhs = *r;

  Tagged<BufferT> maybe_b = rhs->buffer_or_string();
  Tagged<StringList> b;
  if (rhs->IsFlat(maybe_b)) {
    Tagged<String> flat = Cast<String>(maybe_b);
    DCHECK_EQ(rhs->start_index(), 0);
    DCHECK_EQ(rhs->end_index(), 1);
    b = SList::New(isolate, handle(flat, isolate), AllocationType::kYoung);
    rhs = *r;
  } else {
    b = Cast<StringList>(maybe_b);
  }

  uint16_t start_index = rhs->start_index();
  uint16_t end_index = rhs->end_index();
  uint32_t length = rhs->length() + l->length();
  WriteBarrierMode mode = UPDATE_WRITE_BARRIER;
  if (V8_UNLIKELY(!SList::IsPrependableAt(b, start_index, SList::start_index(b),
                                          SList::end_index(b)))) {
    if (V8_LIKELY(allocation == AllocationType::kYoung)) {
      mode = SKIP_WRITE_BARRIER;
    }
    b = SList::New(isolate, r, SList::GrowthStrategy(b), allocation);
    start_index = 0;
    end_index = 1;
    // TODO: Otherwise we get a self-referential structure.
    options = StringBuilderNary::kNone;
  }
  uint16_t new_start_index = (start_index - 1) & SList::index_mask(b);
  SList::Prepend(b, *l, start_index, mode);
  auto encoding = StringShape{*l}.IsOneByte() && StringShape{*r}.IsOneByte()
                      ? StringBuilderNary::kOneByte
                      : StringBuilderNary::kTwoByte;
  if (options == StringBuilderNary::kMutateInputStringBuilder) {
    return StringBuilderNary::Update(isolate, rhs, b, length, new_start_index,
                                     end_index, encoding);
  }
  return StringBuilderNary::New(isolate, handle(b, isolate), length,
                                new_start_index, end_index, encoding,
                                allocation);
}

namespace {

template <typename SinkCharT>
SinkCharT* WriteNonConsToFlat2(Tagged<String> src, StringShape shape,
                               SinkCharT* dst, uint32_t src_index,
                               uint32_t length,
                               const SharedStringAccessGuardIfNeeded& aguard,
                               const DisallowGarbageCollection& no_gc) {
  DCHECK(!shape.IsCons());
  DCHECK_LE(src_index + length, src->length());
  DCHECK(shape.IsValidFor(src));

  return shape.DispatchToSpecificType(
      src, base::overloaded{
               [&](Tagged<SeqOneByteString> s) {
                 CopyChars(dst, s->GetChars(no_gc, aguard) + src_index, length);
                 return dst + length;
               },
               [&](Tagged<SeqTwoByteString> s) {
                 CopyChars(dst, s->GetChars(no_gc, aguard) + src_index, length);
                 return dst + length;
               },
               [&](Tagged<ExternalOneByteString> s) {
                 CopyChars(dst, s->GetChars() + src_index, length);
                 return dst + length;
               },
               [&](Tagged<ExternalTwoByteString> s) {
                 CopyChars(dst, s->GetChars() + src_index, length);
                 return dst + length;
               },
               [&](Tagged<SlicedString> s) {
                 Tagged<String> parent = s->parent();
                 return WriteNonConsToFlat2(parent, StringShape{parent}, dst,
                                            src_index + s->offset(), length,
                                            aguard, no_gc);
               },
               [&](Tagged<ThinString> s) {
                 Tagged<String> actual = Cast<ThinString>(src)->actual();
                 return WriteNonConsToFlat2(actual, StringShape{actual}, dst,
                                            src_index, length, aguard, no_gc);
               },
#if V8_STRING_BUILDER_NARY_BOOL
               [&](Tagged<StringBuilderNary>) -> SinkCharT* { UNREACHABLE(); },
#elif V8_STRING_BUILDER_BUFFER_BOOL
               [&](Tagged<StringBuilderNary>) -> SinkCharT* { UNREACHABLE(); },
#endif
               [&](Tagged<ConsString>) -> SinkCharT* { UNREACHABLE(); }});

  UNREACHABLE();
}

enum WriteToFlatImplVariant {
  kWTFSeqOneByte,
  kWTFGeneric,
};

// A SmallVector-based stack with a cached top element. The cached top is vital
// for arm64 performance. This would be more natural within a class, but sadly
// arm64 performance regresses significantly if so, since that also causes the
// cached top to be spilled onto the stack.
struct wtf_stack_elem_t {
  Tagged<StringList> slist;
  uint16_t next_index, end_index;
  bool is_null() const { return slist.is_null(); }
};
using wtf_stack_t = base::SmallVector<wtf_stack_elem_t, 32>;
using wtf_stack_top_t = wtf_stack_elem_t;

V8_INLINE void wtf_push(wtf_stack_top_t& top, wtf_stack_t& stack,
                        const wtf_stack_elem_t& value) {
  if (!top.is_null()) stack.push_back(top);
  top = value;
}

V8_INLINE bool wtf_try_pop(wtf_stack_top_t& top, wtf_stack_t& stack,
                           wtf_stack_elem_t* value) {
  if (V8_LIKELY(!top.is_null())) {
    *value = top;
    top = {};
    return true;
  }
  if (V8_LIKELY(!stack.empty())) {
    *value = stack.back();
    stack.pop_back();
    return true;
  }
  return false;
}

template <WriteToFlatImplVariant kVariant, typename SinkCharT>
V8_INLINE void WriteToFlat2Impl(SinkCharT*& dst, wtf_stack_top_t& top,
                                wtf_stack_t& stack,
                                uint32_t& substring_start_index,
                                uint32_t& substring_length,
                                const SharedStringAccessGuardIfNeeded& aguard,
                                const DisallowGarbageCollection& no_gc) {
  wtf_stack_elem_t s;
  while (V8_LIKELY(wtf_try_pop(top, stack, &s))) {
    Tagged<StringList> slist = s.slist;
    uint16_t start_index = s.next_index;
    uint16_t end_index = s.end_index;

    uint16_t index_mask = SList::index_mask(slist);
    uint16_t i = start_index;
    while (i != end_index) {
      Tagged<SListElemT> elem = SList::get(slist, i);

      // DFS left-to-right traversal.
      while (V8_UNLIKELY(IsStringBuilderNary(elem))) {
        auto nsv = Cast<StringBuilderNary>(elem);
        Tagged<BufferT> maybe_b = nsv->buffer_or_string();
        Tagged<StringList> nsv_buffer;
        if (nsv->IsFlat(maybe_b)) {
          elem = Cast<String>(maybe_b);
          break;
        } else {
          nsv_buffer = Cast<StringList>(maybe_b);
        }

        // TODO: Perhaps elide the push if the remaining list is empty.
        wtf_push(
            top, stack,
            {slist, static_cast<uint16_t>((i + 1) & index_mask), end_index});

        slist = nsv_buffer;
        i = nsv->start_index();
        index_mask = SList::index_mask(slist);
        end_index = nsv->end_index();

        elem = SList::get(slist, i);
      }

      Tagged<String> str = Cast<String>(elem);
      StringShape shape{str};
      const uint32_t length = str->length();

      if constexpr (kVariant == kWTFSeqOneByte) {
        if (!shape.IsSequentialOneByte()) {
          // Exit the specialized variant. Note the caller MUST follow up with
          // the kGeneric variant.
          wtf_push(top, stack, {slist, i, end_index});
          return;
        }
      }

      uint32_t part_start_index = 0;
      uint32_t part_length = length;

      // Fast-forward to the first relevant string part.
      if (V8_UNLIKELY(substring_start_index != 0)) {
        if (substring_start_index < length) {
          part_start_index = substring_start_index;
          substring_start_index = 0;
          part_length -= part_start_index;
        } else {
          substring_start_index -= length;
          i = StringBuilderNary::to_circular_index(i + 1, index_mask);
          continue;
        }
      }

      part_length = std::min(part_length, substring_length);

      if constexpr (kVariant == kWTFSeqOneByte) {
        uint8_t* chars = Cast<SeqOneByteString>(str)->GetChars(no_gc, aguard);
        CopyChars(dst, chars + part_start_index, part_length);
      } else {
        static_assert(kVariant == kWTFGeneric);
        WriteNonConsToFlat2(str, shape, dst, part_start_index, part_length,
                            aguard, no_gc);
      }

      dst += part_length;
      substring_length -= part_length;
      if (substring_length == 0) return;

      i = StringBuilderNary::to_circular_index(i + 1, index_mask);
    }
  }
}

// static
template <typename SinkCharT>
void WTF2(SinkCharT* dst, Tagged<StringBuilderNary> src, uint32_t src_index,
          uint32_t length, const SharedStringAccessGuardIfNeeded& aguard,
          const DisallowGarbageCollection& no_gc) {
  DCHECK_NE(length, 0);
  DCHECK_LE(src_index + length, src->length());

  DCHECK(!src->IsFlat());

  wtf_stack_t stack;
  wtf_stack_top_t top = {src->buffer(), src->start_index(), src->end_index()};

  WriteToFlat2Impl<kWTFSeqOneByte>(dst, top, stack, src_index, length, aguard,
                                   no_gc);
  WriteToFlat2Impl<kWTFGeneric>(dst, top, stack, src_index, length, aguard,
                                no_gc);

  DCHECK_EQ(src_index, 0);
  DCHECK_EQ(length, 0);
}

}  // namespace

// static
Tagged<String> NAry::Flatten(Isolate* isolate, Handle<StringBuilderNary> s,
                             AllocationType allocation) {
  // TODO:
  // - We could simplify more by just making SList a vector instead of
  // some tree-like structure. Growth would copy. BUT, FixedArray::kMaxCapacity
  // is too short to fit String::kMaxLength (~128*1024*1024 vs. ~536.8M chars).
  //
  // Otherwise:
  // - stack element type: {StringList, next_index, end_index}

  auto maybe_b = s->buffer_or_string();
  auto maybe_flat = s->TryGetFlat(maybe_b);
  if (maybe_flat) return maybe_flat.value();

  const uint32_t length = s->length();
  if (StringShape{*s}.IsOneByte()) {
    Handle<SeqOneByteString> flat =
        isolate->factory()
            ->NewRawOneByteString(length, allocation)
            .ToHandleChecked();

    DisallowGarbageCollection no_gc;
    Tagged<StringBuilderNary> raw = *s;
    WTF2(flat->GetChars(no_gc), raw, 0, length,
         SharedStringAccessGuardIfNeeded::NotNeeded(), no_gc);

    // In-place-flatten.
    raw->start_index_ = 0;
    raw->end_index_ = 1;
    raw->set_buffer(*flat, UPDATE_WRITE_BARRIER);
    return *flat;
  }

  Handle<SeqTwoByteString> flat = isolate->factory()
                                      ->NewRawTwoByteString(length, allocation)
                                      .ToHandleChecked();
  DisallowGarbageCollection no_gc;
  Tagged<StringBuilderNary> raw = *s;
  WTF2(flat->GetChars(no_gc), raw, 0, length,
       SharedStringAccessGuardIfNeeded::NotNeeded(), no_gc);

  // In-place-flatten.
  raw->start_index_ = 0;
  raw->end_index_ = 1;
  raw->set_buffer(*flat, UPDATE_WRITE_BARRIER);
  return *flat;
}

// static
template <typename SinkCharT>
void NAry::WriteToFlat(Tagged<StringBuilderNary> source, SinkCharT* sink,
                       uint32_t start, uint32_t length,
                       const SharedStringAccessGuardIfNeeded& access_guard) {
  DisallowGarbageCollection no_gc;
  WTF2(sink, source, start, length, access_guard, no_gc);
}

void StringBuilderNaryIterator::Reset(Tagged<StringBuilderNary> root) {
  if (root.is_null()) return;
  stack_.clear();
  DCHECK_NE(root->start_index(), root->end_index());
  stack_.push_back(
      {root->buffer_or_string(), root->start_index(), root->end_index()});
}

Tagged<String> StringBuilderNaryIterator::Next() {
  if (stack_.empty()) return {};
  elem_t& t = stack_.back();

  Tagged<BufferT> maybe_b = t.slist;
  Tagged<String> s;
  Tagged<StringList> b;
  if (IsString(maybe_b)) {
    stack_.pop_back();
    return Cast<String>(maybe_b);
  } else {
    b = Cast<StringList>(maybe_b);
    s = SList::get(b, t.next_index);
  }

  uint16_t next_next_index = StringBuilderNary::to_circular_index(
      t.next_index + 1, SList::index_mask(b));
  if (next_next_index == t.end_index) {
    stack_.pop_back();
  } else {
    t.next_index = next_next_index;
  }

  while (V8_UNLIKELY(IsStringBuilderNary(s))) {
    auto next_builder = Cast<StringBuilderNary>(s);
    auto maybe_next_buffer = next_builder->buffer_or_string();
    Tagged<StringList> next_buffer;
    if (IsString(maybe_next_buffer)) {
      s = Cast<String>(maybe_next_buffer);
      break;
    } else {
      next_buffer = Cast<StringList>(maybe_next_buffer);
    }

    uint16_t start_index = next_builder->start_index();
    uint16_t end_index = next_builder->end_index();

    s = SList::get(next_buffer, start_index);

    uint16_t next_index = StringBuilderNary::to_circular_index(
        start_index + 1, SList::index_mask(next_buffer));
    if (next_next_index != end_index) {
      stack_.push_back({next_buffer, next_index, end_index});
    }
  }

  return s;
}

template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> StringBuilderNary::Concat(
        Isolate*, Handle<String>, Handle<String>, uint32_t, Encoding,
        AllocationType, StringBuilderNary::Options);
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> StringBuilderNary::Concat(
        LocalIsolate*, Handle<String>, Handle<String>, uint32_t, Encoding,
        AllocationType, StringBuilderNary::Options);
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> StringBuilderNary::New(Isolate*, Handle<BufferT>,
                                                     uint32_t, uint16_t,
                                                     uint16_t, Encoding,
                                                     AllocationType);
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> StringBuilderNary::New(LocalIsolate*,
                                                     Handle<BufferT>, uint32_t,
                                                     uint16_t, uint16_t,
                                                     Encoding, AllocationType);

template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> NAry::StringAdd(Isolate*, Handle<String>,
                                              Handle<String>, AllocationType);
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> NAry::StringAdd(LocalIsolate*, Handle<String>,
                                              Handle<String>, AllocationType);
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> NAry::StringAdd(Isolate*,
                                              Handle<StringBuilderNary>,
                                              Handle<String>,
                                              StringBuilderNary::Encoding,
                                              AllocationType,
                                              StringBuilderNary::Options);
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> NAry::StringAdd(LocalIsolate*,
                                              Handle<StringBuilderNary>,
                                              Handle<String>,
                                              StringBuilderNary::Encoding,
                                              AllocationType,
                                              StringBuilderNary::Options);
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> NAry::StringAdd(Isolate*, Handle<String>,
                                              Handle<StringBuilderNary>,
                                              AllocationType,
                                              StringBuilderNary::Options);
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE)
    Tagged<StringBuilderNary> NAry::StringAdd(LocalIsolate*, Handle<String>,
                                              Handle<StringBuilderNary>,
                                              AllocationType,
                                              StringBuilderNary::Options);

template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE) void NAry::WriteToFlat(
    Tagged<StringBuilderNary>, uint16_t*, uint32_t, uint32_t,
    const SharedStringAccessGuardIfNeeded&);
template EXPORT_TEMPLATE_DEFINE(V8_EXPORT_PRIVATE) void NAry::WriteToFlat(
    Tagged<StringBuilderNary>, uint8_t*, uint32_t, uint32_t,
    const SharedStringAccessGuardIfNeeded&);

}  // namespace v8::internal

#endif  // V8_STRING_BUILDER_NARY_BOOL
