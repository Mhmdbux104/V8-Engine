// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/intl-func.h"

#include "src/execution.h"
#include "src/global-handles.h"
#include "src/heap/factory.h"
#include "src/intl.h"
#include "src/objects/string-inl.h"
#include "src/objects/string.h"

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

}  // namespace internal
}  // namespace v8
