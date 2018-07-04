// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/js-list-format.h"

#include <map>
#include <memory>
#include <string>

#include "src/api.h"
#include "src/elements.h"
#include "src/global-handles.h"
#include "src/heap/factory.h"
#include "src/isolate.h"
#include "src/objects-inl.h"
#include "src/objects/js-list-format-inl.h"
#include "unicode/listformatter.h"
#include "unicode/locid.h"
#include "unicode/unistr.h"
#include "unicode/uvernum.h"
#include "unicode/uversion.h"

#if U_ICU_VERSION_MAJOR_NUM >= 59
#include "unicode/char16ptr.h"
#endif

namespace v8 {
namespace internal {

namespace {
const char* kStandard = "standard";
const char* kOr = "or";
const char* kUnit = "unit";
const char* kStandardShort = "standard-short";
const char* kOrShort = "or-short";
const char* kUnitShort = "unit-short";
const char* kStandardNarrow = "standard-narrow";
const char* kOrNarrow = "or-narrow";
const char* kUnitNarrow = "unit-narrow";

const char* GetIcuStyleString(JSListFormat::Style style,
                              JSListFormat::Type type) {
  switch (style) {
    case JSListFormat::STYLE_LONG:
      switch (type) {
        case JSListFormat::TYPE_CONJUNCTION:
          return kStandard;
        case JSListFormat::TYPE_DISJUNCTION:
          return kOr;
        case JSListFormat::TYPE_UNIT:
          return kUnit;
        default:
          UNREACHABLE();
      }
    case JSListFormat::STYLE_SHORT:
      switch (type) {
        case JSListFormat::TYPE_CONJUNCTION:
          return kStandardShort;
        case JSListFormat::TYPE_DISJUNCTION:
          return kOrShort;
        case JSListFormat::TYPE_UNIT:
          return kUnitShort;
        default:
          UNREACHABLE();
      }
    case JSListFormat::STYLE_NARROW:
      switch (type) {
        case JSListFormat::TYPE_CONJUNCTION:
          return kStandardNarrow;
        case JSListFormat::TYPE_DISJUNCTION:
          return kOrNarrow;
        case JSListFormat::TYPE_UNIT:
          return kUnitNarrow;
        default:
          UNREACHABLE();
      }
    default:
      UNREACHABLE();
  }
}
}  // namespace

MaybeHandle<JSListFormat> JSListFormat::InitializeListFormat(
    Isolate* isolate, Handle<JSListFormat> list_format_holder,
    Handle<Object> input_locales, Handle<Object> input_options) {
  Factory* factory = isolate->factory();
  // Local scope for temporary handles.
  HandleScope handle_scope(isolate);

  // 1. Let requestedLocales be ? CanonicalizeLocaleList(locales).
  // TODO(ftang): Replace the following with the correct Locale canonicalization
  // algorithm once it's ported to C++.
  Handle<String> locale = factory->NewStringFromAsciiChecked("en");
  if (input_locales->IsString()) {
    locale = Handle<String>::cast(input_locales);
  } else {
    Maybe<bool> is_array = Object::IsArray(input_locales);
    if (is_array.IsJust() && is_array.ToChecked()) {
      Handle<JSArray> array = Handle<JSArray>::cast(input_locales);
      if (array->GetElementsAccessor()->NumberOfElements(*array) > 0) {
        Handle<Object> first = array->GetElementsAccessor()->Get(array, 0);
        if (!first.is_null() && first->IsString()) {
          locale = Handle<String>::cast(first);
        }
      }
    }
  }

  Handle<JSReceiver> options;
  // 2. If options is undefined, then
  if (input_options->IsUndefined(isolate)) {
    //  a. Let options be ObjectCreate(null).
    options = isolate->factory()->NewJSObjectWithNullProto();
    // 3. Else
  } else {
    //  a. Let options be ? ToObject(options).
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(isolate, options,
                                     Object::ToObject(isolate, input_options),
                                     MaybeHandle<JSListFormat>());
  }
  // 4. Let opt be a new Record.

  Handle<String> service =
      factory->NewStringFromAsciiChecked("InitializeListFormat");
  Handle<String> type_str = factory->NewStringFromAsciiChecked("type");
  Handle<String> conjunction_str =
      factory->NewStringFromAsciiChecked("conjunction");
  Handle<String> disjunction_str =
      factory->NewStringFromAsciiChecked("disjunction");
  Handle<String> unit_str = factory->NewStringFromAsciiChecked("unit");
  Handle<FixedArray> type_values = factory->NewFixedArray(3, TENURED);
  type_values->set(0, *conjunction_str);
  type_values->set(1, *disjunction_str);
  type_values->set(2, *unit_str);

  // 5. Let t be GetOption(options, "type", "string", «"conjunction",
  //    "disjunction", "unit"», "conjunction").
  Handle<Object> type_object;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, type_object,
      Object::GetOption(isolate, options, type_str, Object::OptionType::String,
                        type_values, conjunction_str, service),
      MaybeHandle<JSListFormat>());
  Handle<String> t = Handle<String>::cast(type_object);
  Type type_enum =
      t->Equals(*conjunction_str)
          ? TYPE_CONJUNCTION
          : (t->Equals(*disjunction_str) ? TYPE_DISJUNCTION : TYPE_UNIT);
  // 6. Set listFormat.[[Type]] to t.
  list_format_holder->set_type(type_enum);

  Handle<String> long_str = factory->NewStringFromAsciiChecked("long");
  Handle<String> short_str = factory->NewStringFromAsciiChecked("short");
  Handle<String> narrow_str = factory->NewStringFromAsciiChecked("narrow");
  Handle<FixedArray> style_values = factory->NewFixedArray(3, TENURED);
  style_values->set(0, *long_str);
  style_values->set(1, *short_str);
  style_values->set(2, *narrow_str);

  // 7. Let s be ? GetOption(options, "style", "string",
  //                          «"long", "short", "narrow"», "long").
  Handle<Object> style_object;
  Handle<String> style_str = factory->NewStringFromAsciiChecked("style");
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, style_object,
      Object::GetOption(isolate, options, style_str, Object::OptionType::String,
                        style_values, long_str, service),
      MaybeHandle<JSListFormat>());
  Handle<String> s = Handle<String>::cast(style_object);

  // 15. Set listFormat.[[Style]] to s.
  Style style_enum = s->Equals(*long_str)
                         ? STYLE_LONG
                         : (s->Equals(*short_str) ? STYLE_SHORT : STYLE_NARROW);
  list_format_holder->set_style(style_enum);

  // 18. Set listFormat.[[Locale]] to the value of r.[[Locale]].
  list_format_holder->set_locale(*locale);

  UErrorCode status = U_ZERO_ERROR;

  std::unique_ptr<char[]> locale_name = locale->ToCString();
  icu::Locale icu_locale(locale_name.get());

  icu::ListFormatter* formatter = icu::ListFormatter::createInstance(
      icu_locale, GetIcuStyleString(style_enum, type_enum), status);
  // If cannot create a narrow list format, fallback to short list format.
  if (style_enum == STYLE_NARROW) {
    if (formatter == nullptr || U_FAILURE(status)) {
      status = U_ZERO_ERROR;
      style_enum = STYLE_SHORT;
      formatter = icu::ListFormatter::createInstance(
          icu_locale, GetIcuStyleString(style_enum, type_enum), status);
    }
  }
  // If cannot create a short list format, fallback to long list format.
  if (style_enum == STYLE_SHORT) {
    if (formatter == nullptr || U_FAILURE(status)) {
      status = U_ZERO_ERROR;
      style_enum = STYLE_LONG;
      formatter = icu::ListFormatter::createInstance(
          icu_locale, GetIcuStyleString(style_enum, type_enum), status);
    }
  }

  if (formatter == nullptr || U_FAILURE(status)) {
    THROW_NEW_ERROR(isolate,
                    NewRangeError(MessageTemplate::kLocaleBadParameters),
                    JSListFormat);
  }

  Handle<Managed<icu::ListFormatter>> managed_formatter =
      Managed<icu::ListFormatter>::FromRawPtr(isolate, 0, formatter);

  list_format_holder->set_formatter(*managed_formatter);
  return list_format_holder;
}

Handle<JSObject> JSListFormat::ResolvedOptions(
    Isolate* isolate, Handle<JSListFormat> format_holder) {
  Factory* factory = isolate->factory();
  Handle<JSObject> result = factory->NewJSObject(isolate->object_function());
  Handle<String> locale(format_holder->locale(), isolate);
  JSObject::AddProperty(isolate, result,
                        factory->NewStringFromAsciiChecked("locale"), locale,
                        NONE);
  JSObject::AddProperty(isolate, result,
                        factory->NewStringFromAsciiChecked("style"),
                        format_holder->StyleAsString(isolate), NONE);
  JSObject::AddProperty(isolate, result,
                        factory->NewStringFromAsciiChecked("type"),
                        format_holder->TypeAsString(isolate), NONE);
  return result;
}

icu::ListFormatter* JSListFormat::UnpackFormatter(Isolate* isolate,
                                                  Handle<JSListFormat> holder) {
  return Managed<icu::ListFormatter>::cast(holder->formatter())->raw();
}

Handle<String> JSListFormat::StyleAsString(Isolate* isolate) const {
  Factory* factory = isolate->factory();
  switch (style()) {
    case STYLE_LONG:
      return factory->NewStringFromAsciiChecked("long");
    case STYLE_SHORT:
      return factory->NewStringFromAsciiChecked("short");
    case STYLE_NARROW:
      return factory->NewStringFromAsciiChecked("narrow");
    default:
      UNREACHABLE();
  }
}

Handle<String> JSListFormat::TypeAsString(Isolate* isolate) const {
  Factory* factory = isolate->factory();
  switch (type()) {
    case TYPE_CONJUNCTION:
      return factory->NewStringFromAsciiChecked("conjunction");
    case TYPE_DISJUNCTION:
      return factory->NewStringFromAsciiChecked("disjunction");
    case TYPE_UNIT:
      return factory->NewStringFromAsciiChecked("unit");
    default:
      UNREACHABLE();
  }
}

}  // namespace internal
}  // namespace v8
