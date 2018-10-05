// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/js-segment-iterator.h"

#include <map>
#include <memory>
#include <string>

#include "src/heap/factory.h"
#include "src/intl.h"
#include "src/isolate.h"
#include "src/objects-inl.h"
#include "src/objects/js-segment-iterator-inl.h"
#include "src/objects/managed.h"
#include "unicode/brkiter.h"

namespace v8 {
namespace internal {

Handle<String> JSSegmentIterator::GranularityAsString() const {
  switch (granularity()) {
    case JSSegmenter::Granularity::GRAPHEME:
      return GetReadOnlyRoots().grapheme_string_handle();
    case JSSegmenter::Granularity::WORD:
      return GetReadOnlyRoots().word_string_handle();
    case JSSegmenter::Granularity::SENTENCE:
      return GetReadOnlyRoots().sentence_string_handle();
    case JSSegmenter::Granularity::LINE:
      return GetReadOnlyRoots().line_string_handle();
    case JSSegmenter::Granularity::COUNT:
      UNREACHABLE();
  }
}

MaybeHandle<JSSegmentIterator> JSSegmentIterator::Create(
    Isolate* isolate, icu::BreakIterator* break_iterator,
    JSSegmenter::Granularity granularity, Handle<String> text) {
  CHECK_NOT_NULL(break_iterator);
  // 1. Let iterator be ObjectCreate(%SegmentIteratorPrototype%).
  Handle<Map> map = Handle<Map>(
      isolate->native_context()->intl_segment_iterator_map(), isolate);
  Handle<JSObject> result = isolate->factory()->NewJSObjectFromMap(map);

  Handle<JSSegmentIterator> segment_iterator_holder =
      Handle<JSSegmentIterator>::cast(result);

  segment_iterator_holder->set_flags(0);
  segment_iterator_holder->set_granularity(granularity);
  // 2. Let iterator.[[SegmentIteratorSegmenter]] be segmenter.
  std::unique_ptr<icu::BreakIterator> icu_break_iterator(break_iterator);
  Handle<Managed<icu::BreakIterator>> managed_break_iterator =
      Managed<icu::BreakIterator>::FromUniquePtr(isolate, 0,
                                                 std::move(icu_break_iterator));
  segment_iterator_holder->set_icu_break_iterator(*managed_break_iterator);

  // 3. Let iterator.[[SegmentIteratorString]] be string.
  icu::UnicodeString* u_text;
  int length = text->length();
  text = String::Flatten(isolate, text);
  {
    DisallowHeapAllocation no_gc;
    String::FlatContent flat = text->GetFlatContent();
    std::unique_ptr<uc16[]> sap;
    const UChar* text_value = GetUCharBufferFromFlat(flat, &sap, length);
    u_text = new icu::UnicodeString(text_value, length);
  }

  Handle<Managed<icu::UnicodeString>> new_u_text =
      Managed<icu::UnicodeString>::FromRawPtr(isolate, 0, u_text);
  segment_iterator_holder->set_unicode_string(*new_u_text);

  segment_iterator_holder->icu_break_iterator()->raw()->setText(*u_text);

  // 4. Let iterator.[[SegmentIteratorPosition]] be 0.
  // 5. Let iterator.[[SegmentIteratorBreakType]] be an implementation-dependent
  // string representing a break at the edge of a string.

  return segment_iterator_holder;
}

// ecma402 #sec-segment-iterator-prototype-breakType
Handle<String> JSSegmentIterator::BreakTypeAsString() const {
  icu::BreakIterator* break_iterator = icu_break_iterator()->raw();
  int32_t rule_status = break_iterator->getRuleStatus();
  switch (granularity()) {
    case JSSegmenter::Granularity::GRAPHEME:
      return GetReadOnlyRoots().undefined_string_handle();
    case JSSegmenter::Granularity::WORD:
      if (rule_status >= UBRK_WORD_NONE && rule_status < UBRK_WORD_NONE_LIMIT) {
        // "words" that do not fit into any of other categories. Includes spaces
        // and most punctuation.
        return GetReadOnlyRoots().none_string_handle();
      } else {
        // words that appear to be numbers, letters, kana characters,
        // ideographic characters, etc
        DCHECK((rule_status >= UBRK_WORD_NUMBER &&
                rule_status < UBRK_WORD_NUMBER_LIMIT) ||
               (rule_status >= UBRK_WORD_LETTER &&
                rule_status < UBRK_WORD_LETTER_LIMIT) ||
               (rule_status >= UBRK_WORD_KANA &&
                rule_status < UBRK_WORD_KANA_LIMIT) ||
               (rule_status >= UBRK_WORD_IDEO &&
                rule_status < UBRK_WORD_IDEO_LIMIT));
        return GetReadOnlyRoots().word_string_handle();
      }
    case JSSegmenter::Granularity::LINE:
      if (rule_status >= UBRK_LINE_SOFT && rule_status < UBRK_LINE_SOFT_LIMIT) {
        // soft line breaks, positions at which a line break is acceptable but
        // not required
        return GetReadOnlyRoots().soft_string_handle();
      } else {
        // hard, or mandatory line breaks
        DCHECK((rule_status >= UBRK_LINE_HARD &&
                rule_status < UBRK_LINE_HARD_LIMIT));
        return GetReadOnlyRoots().hard_string_handle();
      }
    case JSSegmenter::Granularity::SENTENCE:
      if (rule_status >= UBRK_SENTENCE_TERM &&
          rule_status < UBRK_SENTENCE_TERM_LIMIT) {
        // sentences ending with a sentence terminator ('.', '?', '!', etc.)
        // character, possibly followed by a hard separator (CR, LF, PS, etc.)
        return GetReadOnlyRoots().term_string_handle();
      } else {
        // sentences that do not contain an ending sentence terminator ('.',
        // '?', '!', etc.) character, but are ended only by a hard separator
        // (CR, LF, PS, etc.) hard, or mandatory line breaks
        DCHECK((rule_status >= UBRK_SENTENCE_SEP &&
                rule_status < UBRK_SENTENCE_SEP_LIMIT));
        return GetReadOnlyRoots().sep_string_handle();
      }
    case JSSegmenter::Granularity::COUNT:
      UNREACHABLE();
  }
}

// ecma402 #sec-segment-iterator-prototype-position
Handle<Object> JSSegmentIterator::Position(
    Isolate* isolate, Handle<JSSegmentIterator> segment_iterator_holder) {
  icu::BreakIterator* icu_break_iterator =
      segment_iterator_holder->icu_break_iterator()->raw();
  CHECK_NOT_NULL(icu_break_iterator);
  return isolate->factory()->NewNumberFromInt(icu_break_iterator->current());
}

// ecma402 #sec-segment-iterator-prototype-next
MaybeHandle<Object> JSSegmentIterator::Next(
    Isolate* isolate, Handle<JSSegmentIterator> segment_iterator_holder) {
  icu::BreakIterator* icu_break_iterator =
      segment_iterator_holder->icu_break_iterator()->raw();
  icu_break_iterator->next();
  return isolate->factory()->undefined_value();
}

// ecma402 #sec-segment-iterator-prototype-following
Maybe<bool> JSSegmentIterator::Following(
    Isolate* isolate, Handle<JSSegmentIterator> segment_iterator_holder,
    Handle<Object> from_obj) {
  icu::BreakIterator* icu_break_iterator =
      segment_iterator_holder->icu_break_iterator()->raw();
  // 3. If from is not undefined,
  if (!from_obj->IsUndefined()) {
    // a. Let from be ? ToIndex(from).
    int32_t from = NumberToInt32(*from_obj);
    // b. If from ≥ iterator.[[SegmentIteratorString]], throw a RangeError
    // exception.
    if (from >= icu_break_iterator->getText().getLength()) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(
              MessageTemplate::kParameterOfFunctionOutOfRange,
              isolate->factory()->NewStringFromStaticChars("from"),
              isolate->factory()->NewStringFromStaticChars("following"),
              from_obj),
          Nothing<bool>());
    }
    // c. Let iterator.[[SegmentIteratorPosition]] be from.
    // 4. return AdvanceSegmentIterator(iterator, forward).
    icu_break_iterator->following(from);
    return Just(false);
  }
  // 4. return AdvanceSegmentIterator(iterator, forward).
  icu_break_iterator->next();
  return Just(false);
}

// ecma402 #sec-segment-iterator-prototype-preceding
Maybe<bool> JSSegmentIterator::Preceding(
    Isolate* isolate, Handle<JSSegmentIterator> segment_iterator_holder,
    Handle<Object> from_obj) {
  icu::BreakIterator* icu_break_iterator =
      segment_iterator_holder->icu_break_iterator()->raw();
  // 3. If from is not undefined,
  if (!from_obj->IsUndefined()) {
    // a. Let from be ? ToIndex(from).
    int32_t from = NumberToInt32(*from_obj);
    // b. If from > iterator.[[SegmentIteratorString]] or from = 0, throw a
    // RangeError exception.
    if (from > icu_break_iterator->getText().getLength() || from == 0) {
      THROW_NEW_ERROR_RETURN_VALUE(
          isolate,
          NewRangeError(
              MessageTemplate::kParameterOfFunctionOutOfRange,
              isolate->factory()->NewStringFromStaticChars("from"),
              isolate->factory()->NewStringFromStaticChars("preceding"),
              from_obj),
          Nothing<bool>());
    }
    // c. Let iterator.[[SegmentIteratorPosition]] be from.
    icu_break_iterator->preceding(from);
    return Just(false);
  }
  // 4. return AdvanceSegmentIterator(iterator, backwards).
  icu_break_iterator->previous();
  return Just(false);
}

}  // namespace internal
}  // namespace v8
