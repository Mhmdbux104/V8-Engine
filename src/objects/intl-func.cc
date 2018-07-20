// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/intl-func.h"

#include "src/intl.h"
#include "src/objects-inl.h"
#include "src/objects/intl-objects.h"
#include "src/objects/string-inl.h"
#include "src/objects/string.h"

#include "unicode/coll.h"
#include "unicode/ucol.h"
#include "unicode/unistr.h"
#include "unicode/unum.h"
#include "unicode/uversion.h"

namespace v8 {
namespace internal {

namespace {
// The following are temporary function calling back into js code in
// src/js/intl.js to call pre-existing functions until they are all moved to C++
// under src/objects/*.
// TODO(ftang) remove these temp function after bstell move them from js into
// C++
MaybeHandle<String> GetDefaultICULocaleJS(Isolate* isolate) {
  Handle<Object> result;
  Handle<Object> undefined_value(ReadOnlyRoots(isolate).undefined_value(),
                                 isolate);
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, result,
      Execution::Call(isolate, isolate->get_default_icu_locale_js(),
                      undefined_value, 0, {}),
      String);
  return Handle<String>::cast(result);
}

MaybeHandle<String> CanonicalizeLanguageTag(Isolate* isolate,
                                            Handle<Object> tag) {
  Handle<Object> result;
  Handle<Object> undefined_value(ReadOnlyRoots(isolate).undefined_value(),
                                 isolate);
  Handle<Object> args[] = {tag};
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, result,
      Execution::Call(isolate, isolate->canonicalize_language_tag(),
                      undefined_value, arraysize(args), args),
      String);
  return Handle<String>::cast(result);
}

MaybeHandle<JSObject> InitializeLocaleList(Isolate* isolate,
                                           Handle<Object> list) {
  Handle<Object> result;
  Handle<Object> undefined_value(ReadOnlyRoots(isolate).undefined_value(),
                                 isolate);
  Handle<Object> args[] = {list};
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, result,
      Execution::Call(isolate, isolate->initialize_locale_list(),
                      undefined_value, arraysize(args), args),
      JSArray);
  return Handle<JSObject>::cast(result);
}

MaybeHandle<JSObject> CachedOrNewService(Isolate* isolate,
                                         Handle<String> service,
                                         Handle<Object> locales,
                                         Handle<Object> options) {
  Handle<Object> result;
  Handle<Object> undefined_value(ReadOnlyRoots(isolate).undefined_value(),
                                 isolate);
  Handle<Object> args[] = {service, locales, options};
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, result,
      Execution::Call(isolate, isolate->cached_or_new_service(),
                      undefined_value, arraysize(args), args),
      JSArray);
  return Handle<JSObject>::cast(result);
}

}  // namespace

Object* IntlFunc::StringLocaleConvertCase(Isolate* isolate, Handle<String> s,
                                          bool is_upper,
                                          Handle<Object> locales) {
  Factory* factory = isolate->factory();
  Handle<String> lang_arg;
  if (locales->IsNullOrUndefined()) {
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, lang_arg,
                                       GetDefaultICULocaleJS(isolate));
  } else if (locales->IsString()) {
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, lang_arg,
                                       Object::ToString(isolate, locales));
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, lang_arg, CanonicalizeLanguageTag(isolate, lang_arg));
  } else {
    Handle<JSObject> list;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, list,
                                       InitializeLocaleList(isolate, locales));
    Handle<Object> length;
    ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
        isolate, length, Object::GetLengthFromArrayLike(isolate, list));
    if (length->Number() > 0) {
      Handle<Object> element;
      ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
          isolate, element,
          JSObject::GetPropertyOrElement(
              isolate, list, factory->NumberToString(factory->NewNumber(0))));
      ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, lang_arg,
                                         Object::ToString(isolate, element));
    } else {
      ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, lang_arg,
                                         GetDefaultICULocaleJS(isolate));
    }
  }
  int dash = String::IndexOf(isolate, lang_arg,
                             factory->NewStringFromStaticChars("-"), 0);
  if (dash > 0) {
    lang_arg = factory->NewSubString(lang_arg, 0, dash);
  }

  // Primary language tag can be up to 8 characters long in theory.
  // https://tools.ietf.org/html/bcp47#section-2.2.1
  DCHECK_LE(lang_arg->length(), 8);
  lang_arg = String::Flatten(isolate, lang_arg);
  s = String::Flatten(isolate, s);

  // All the languages requiring special-handling have two-letter codes.
  // Note that we have to check for '!= 2' here because private-use language
  // tags (x-foo) or grandfathered irregular tags (e.g. i-enochian) would have
  // only 'x' or 'i' when they get here.
  if (V8_UNLIKELY(lang_arg->length() != 2))
    return ConvertCase(s, is_upper, isolate);

  char c1, c2;
  {
    DisallowHeapAllocation no_gc;
    String::FlatContent lang = lang_arg->GetFlatContent();
    c1 = lang.Get(0);
    c2 = lang.Get(1);
  }
  // TODO(jshin): Consider adding a fast path for ASCII or Latin-1. The fastpath
  // in the root locale needs to be adjusted for az, lt and tr because even case
  // mapping of ASCII range characters are different in those locales.
  // Greek (el) does not require any adjustment.
  if (V8_UNLIKELY(c1 == 't' && c2 == 'r'))
    return LocaleConvertCase(s, isolate, is_upper, "tr");
  if (V8_UNLIKELY(c1 == 'e' && c2 == 'l'))
    return LocaleConvertCase(s, isolate, is_upper, "el");
  if (V8_UNLIKELY(c1 == 'l' && c2 == 't'))
    return LocaleConvertCase(s, isolate, is_upper, "lt");
  if (V8_UNLIKELY(c1 == 'a' && c2 == 'z'))
    return LocaleConvertCase(s, isolate, is_upper, "az");

  return ConvertCase(s, is_upper, isolate);
}

Object* IntlFunc::StringLocaleCompare(Isolate* isolate, Handle<String> string1,
                                      Handle<String> string2,
                                      Handle<Object> locales,
                                      Handle<Object> options) {
  Factory* factory = isolate->factory();
  Handle<JSObject> collator_holder;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, collator_holder,
      CachedOrNewService(isolate, factory->NewStringFromStaticChars("collator"),
                         locales, options));
  return IntlFunc::InternalCompare(isolate, collator_holder, string1, string2);
}

Object* IntlFunc::InternalCompare(Isolate* isolate,
                                  Handle<JSObject> collator_holder,
                                  Handle<String> string1,
                                  Handle<String> string2) {
  Factory* factory = isolate->factory();
  icu::Collator* collator = Collator::UnpackCollator(collator_holder);
  CHECK_NOT_NULL(collator);

  string1 = String::Flatten(isolate, string1);
  string2 = String::Flatten(isolate, string2);

  UCollationResult result;
  UErrorCode status = U_ZERO_ERROR;
  {
    DisallowHeapAllocation no_gc;
    int32_t length1 = string1->length();
    int32_t length2 = string2->length();
    String::FlatContent flat1 = string1->GetFlatContent();
    String::FlatContent flat2 = string2->GetFlatContent();
    std::unique_ptr<uc16[]> sap1;
    std::unique_ptr<uc16[]> sap2;
    icu::UnicodeString string_val1(
        FALSE, GetUCharBufferFromFlat(flat1, &sap1, length1), length1);
    icu::UnicodeString string_val2(
        FALSE, GetUCharBufferFromFlat(flat2, &sap2, length2), length2);
    result = collator->compare(string_val1, string_val2, status);
  }
  if (U_FAILURE(status)) return isolate->ThrowIllegalOperation();

  return *factory->NewNumberFromInt(result);
}

Object* IntlFunc::NumberToLocaleString(Isolate* isolate, Handle<Object> num,
                                       Handle<Object> locales,
                                       Handle<Object> options) {
  Factory* factory = isolate->factory();
  Handle<JSObject> number_format_holder;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(
      isolate, number_format_holder,
      CachedOrNewService(isolate,
                         factory->NewStringFromStaticChars("numberformat"),
                         locales, options));
  Handle<Object> number_obj;
  ASSIGN_RETURN_FAILURE_ON_EXCEPTION(isolate, number_obj,
                                     Object::ToNumber(isolate, num));

  // Spec treats -0 and +0 as 0.
  double number = number_obj->Number() + 0;
  RETURN_RESULT_OR_FAILURE(isolate, NumberFormat::FormatNumber(
                                        isolate, number_format_holder, number));
}

}  // namespace internal
}  // namespace v8
