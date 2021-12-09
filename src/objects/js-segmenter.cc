// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/js-segmenter.h"

#include <map>
#include <memory>
#include <string>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/intl-objects.h"
#include "src/objects/js-segmenter-inl.h"
#include "src/objects/managed-inl.h"
#include "src/objects/objects-inl.h"
#include "src/objects/option-utils.h"
#include "unicode/brkiter.h"

namespace v8 {
namespace internal {

namespace {
std::string ToLineBreakStyleString(
    JSSegmenter::LineBreakStyle line_break_style) {
  switch (line_break_style) {
    case JSSegmenter::LineBreakStyle::STRICT:
      return "strict";
    case JSSegmenter::LineBreakStyle::NORMAL:
      return "normal";
    case JSSegmenter::LineBreakStyle::LOOSE:
      return "loose";
    default:
      UNREACHABLE();
  }
}
}  // namespace

MaybeHandle<JSSegmenter> JSSegmenter::New(Isolate* isolate, Handle<Map> map,
                                          Handle<Object> locales,
                                          Handle<Object> input_options) {
  // 4. Let requestedLocales be ? CanonicalizeLocaleList(locales).
  Maybe<std::vector<std::string>> maybe_requested_locales =
      Intl::CanonicalizeLocaleList(isolate, locales);
  MAYBE_RETURN(maybe_requested_locales, Handle<JSSegmenter>());
  std::vector<std::string> requested_locales =
      maybe_requested_locales.FromJust();

  Handle<JSReceiver> options;
  const char* service = "Intl.Segmenter";
  // 5. Let options be GetOptionsObject(_options_).
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, input_options, service),
                             JSSegmenter);

  // 7. Let opt be a new Record.
  // 8. Let matcher be ? GetOption(options, "localeMatcher", "string",
  // « "lookup", "best fit" », "best fit").
  // 9. Set opt.[[localeMatcher]] to matcher.
  Maybe<Intl::MatcherOption> maybe_locale_matcher =
      Intl::GetLocaleMatcher(isolate, options, service);
  MAYBE_RETURN(maybe_locale_matcher, MaybeHandle<JSSegmenter>());
  Intl::MatcherOption matcher = maybe_locale_matcher.FromJust();

  // x. Let lineBreakStyle be ? GetOption(options, "lineBreakStyle", "string", «
  // "strict", "normal", "loose" », "normal").
  LineBreakStyle line_break_style = LineBreakStyle::NORMAL;
  if (FLAG_harmony_intl_segmenter_v2) {
    Maybe<LineBreakStyle> maybe_line_break_style =
        GetStringOption<LineBreakStyle>(
            isolate, options, "lineBreakStyle", service,
            {"strict", "normal", "loose"},
            {LineBreakStyle::STRICT, LineBreakStyle::NORMAL,
             LineBreakStyle::LOOSE},
            LineBreakStyle::NORMAL);
    MAYBE_RETURN(maybe_line_break_style, MaybeHandle<JSSegmenter>());
    line_break_style = maybe_line_break_style.FromJust();
  }

  // 10. Let localeData be %Segmenter%.[[LocaleData]].

  std::set<std::string> relevant_extension_keys;
  if (FLAG_harmony_intl_segmenter_v2) {
    relevant_extension_keys.insert("lb");
  }

  // 11. Let r be ResolveLocale(%Segmenter%.[[AvailableLocales]],
  // requestedLocales, opt, %Segmenter%.[[RelevantExtensionKeys]]).
  Maybe<Intl::ResolvedLocale> maybe_resolve_locale =
      Intl::ResolveLocale(isolate, JSSegmenter::GetAvailableLocales(),
                          requested_locales, matcher, relevant_extension_keys);
  if (maybe_resolve_locale.IsNothing()) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kIcuError),
                    JSSegmenter);
  }
  Intl::ResolvedLocale r = maybe_resolve_locale.FromJust();

  std::string lbString;
  if (FLAG_harmony_intl_segmenter_v2) {
    lbString = ToLineBreakStyleString(line_break_style);
  }
  UErrorCode status = U_ZERO_ERROR;
  icu::Locale icu_locale = r.icu_locale;
  DCHECK(!icu_locale.isBogus());
  if (FLAG_harmony_intl_segmenter_v2) {
    auto lb_extension_it = r.extensions.find("lb");
    if (lb_extension_it != r.extensions.end() &&
        lbString != lb_extension_it->second) {
      icu_locale.setUnicodeKeywordValue("lb", nullptr, status);
      DCHECK(U_SUCCESS(status));
    }
  }
  icu::Locale resolved_locale(icu_locale);
  if (FLAG_harmony_intl_segmenter_v2) {
    if (!lbString.empty() && lbString != "normal") {
      icu_locale.setUnicodeKeywordValue("lb", lbString, status);
    }
  }

  // 12. Set segmenter.[[Locale]] to the value of r.[[locale]].
  Maybe<std::string> maybe_locale_str = Intl::ToLanguageTag(resolved_locale);
  MAYBE_RETURN(maybe_locale_str, MaybeHandle<JSSegmenter>());
  Handle<String> locale_str = isolate->factory()->NewStringFromAsciiChecked(
      maybe_locale_str.FromJust().c_str());

  // 13. Let granularity be ? GetOption(options, "granularity", "string", «
  // "grapheme", "word", "sentence", "line" », "grapheme").
  std::vector<const char*> granularity_str_values(
      {"grapheme", "word", "sentence"});
  std::vector<Granularity> granularity_enum_values(
      {Granularity::GRAPHEME, Granularity::WORD, Granularity::SENTENCE});
  if (FLAG_harmony_intl_segmenter_v2) {
    granularity_str_values.push_back("line");
    granularity_enum_values.push_back(Granularity::LINE);
  }
  Maybe<Granularity> maybe_granularity = GetStringOption<Granularity>(
      isolate, options, "granularity", service, granularity_str_values,
      granularity_enum_values, Granularity::GRAPHEME);
  MAYBE_RETURN(maybe_granularity, MaybeHandle<JSSegmenter>());
  Granularity granularity_enum = maybe_granularity.FromJust();

  std::unique_ptr<icu::BreakIterator> icu_break_iterator;

  switch (granularity_enum) {
    case Granularity::GRAPHEME:
      icu_break_iterator.reset(
          icu::BreakIterator::createCharacterInstance(icu_locale, status));
      break;
    case Granularity::WORD:
      icu_break_iterator.reset(
          icu::BreakIterator::createWordInstance(icu_locale, status));
      break;
    case Granularity::SENTENCE:
      icu_break_iterator.reset(
          icu::BreakIterator::createSentenceInstance(icu_locale, status));
      break;
    case Granularity::LINE:
      icu_break_iterator.reset(
          icu::BreakIterator::createLineInstance(icu_locale, status));
      break;
  }

  DCHECK(U_SUCCESS(status));
  DCHECK_NOT_NULL(icu_break_iterator.get());

  Handle<Managed<icu::BreakIterator>> managed_break_iterator =
      Managed<icu::BreakIterator>::FromUniquePtr(isolate, 0,
                                                 std::move(icu_break_iterator));

  // Now all properties are ready, so we can allocate the result object.
  Handle<JSSegmenter> segmenter = Handle<JSSegmenter>::cast(
      isolate->factory()->NewFastOrSlowJSObjectFromMap(map));
  DisallowGarbageCollection no_gc;
  segmenter->set_flags(0);

  // 12. Set segmenter.[[Locale]] to the value of r.[[Locale]].
  segmenter->set_locale(*locale_str);

  // 14. Set segmenter.[[SegmenterGranularity]] to granularity.
  segmenter->set_granularity(granularity_enum);

  // 16. If granularity is "line", then
  if (granularity_enum == Granularity::LINE) {
    // a. Set segmenter.[[SegmenterLineBreakStyle]] to lineBreakStyle.
    segmenter->set_line_break_style(line_break_style);
  }

  segmenter->set_icu_break_iterator(*managed_break_iterator);

  // 15. Return segmenter.
  return segmenter;
}

// ecma402 #sec-Intl.Segmenter.prototype.resolvedOptions
Handle<JSObject> JSSegmenter::ResolvedOptions(Isolate* isolate,
                                              Handle<JSSegmenter> segmenter) {
  Factory* factory = isolate->factory();
  // 3. Let options be ! ObjectCreate(%ObjectPrototype%).
  Handle<JSObject> result = factory->NewJSObject(isolate->object_function());
  // 4. For each row of Table 1, except the header row, do
  // a. Let p be the Property value of the current row.
  // b. Let v be the value of pr's internal slot whose name is the Internal Slot
  //    value of the current row.
  //
  // c. If v is not undefined, then
  //  i. Perform ! CreateDataPropertyOrThrow(options, p, v).
  //    Table 1: Resolved Options of Segmenter Instances
  //     Internal Slot                 Property
  //     [[Locale]]                    "locale"
  //     [[SegmenterGranularity]]      "granularity"
  //     [[SegmenterLineBreakStyle]]   "lineBreakStyle"

  Handle<String> locale(segmenter->locale(), isolate);
  JSObject::AddProperty(isolate, result, factory->locale_string(), locale,
                        NONE);
  JSObject::AddProperty(isolate, result, factory->granularity_string(),
                        segmenter->GranularityAsString(isolate), NONE);
  if (segmenter->granularity() == Granularity::LINE) {
    JSObject::AddProperty(isolate, result, factory->lineBreakStyle_string(),
                          segmenter->LineBreakStyleAsString(isolate), NONE);
  }
  // 5. Return options.
  return result;
}

Handle<String> JSSegmenter::GranularityAsString(Isolate* isolate) const {
  return GetGranularityString(isolate, granularity());
}

Handle<String> JSSegmenter::LineBreakStyleAsString(Isolate* isolate) const {
  return GetLineBreakStyleString(isolate, line_break_style());
}

Handle<String> JSSegmenter::GetGranularityString(Isolate* isolate,
                                                 Granularity granularity) {
  Factory* factory = isolate->factory();
  switch (granularity) {
    case Granularity::GRAPHEME:
      return factory->grapheme_string();
    case Granularity::WORD:
      return factory->word_string();
    case Granularity::SENTENCE:
      return factory->sentence_string();
    case Granularity::LINE:
      return factory->line_string();
  }
  UNREACHABLE();
}

Handle<String> JSSegmenter::GetLineBreakStyleString(
    Isolate* isolate, LineBreakStyle line_break_style) {
  Factory* factory = isolate->factory();
  switch (line_break_style) {
    case LineBreakStyle::STRICT:
      return factory->strict_string();
    case LineBreakStyle::NORMAL:
      return factory->normal_string();
    case LineBreakStyle::LOOSE:
      return factory->loose_string();
  }
  UNREACHABLE();
}

const std::set<std::string>& JSSegmenter::GetAvailableLocales() {
  return Intl::GetAvailableLocales();
}

}  // namespace internal
}  // namespace v8
