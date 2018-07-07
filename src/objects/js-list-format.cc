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
#include "src/objects/intl-objects.h"
#include "src/objects/js-list-format-inl.h"
#include "unicode/listformatter.h"
#include "unicode/locid.h"
#include "unicode/unistr.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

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
    case JSListFormat::Style::LONG:
      switch (type) {
        case JSListFormat::Type::CONJUNCTION:
          return kStandard;
        case JSListFormat::Type::DISJUNCTION:
          return kOr;
        case JSListFormat::Type::UNIT:
          return kUnit;
        case JSListFormat::Type::COUNT:
          UNREACHABLE();
      }
    case JSListFormat::Style::SHORT:
      switch (type) {
        case JSListFormat::Type::CONJUNCTION:
          return kStandardShort;
        case JSListFormat::Type::DISJUNCTION:
          return kOrShort;
        case JSListFormat::Type::UNIT:
          return kUnitShort;
        case JSListFormat::Type::COUNT:
          UNREACHABLE();
      }
    case JSListFormat::Style::NARROW:
      switch (type) {
        case JSListFormat::Type::CONJUNCTION:
          return kStandardNarrow;
        case JSListFormat::Type::DISJUNCTION:
          return kOrNarrow;
        case JSListFormat::Type::UNIT:
          return kUnitNarrow;
        case JSListFormat::Type::COUNT:
          UNREACHABLE();
      }
    case JSListFormat::Style::COUNT:
      UNREACHABLE();
  }
}

JSListFormat::Style getStyle(const char* str) {
  if (strcmp(str, "long") == 0) return JSListFormat::Style::LONG;
  if (strcmp(str, "short") == 0) return JSListFormat::Style::SHORT;
  if (strcmp(str, "narrow") == 0) return JSListFormat::Style::NARROW;
  UNREACHABLE();
}

JSListFormat::Type getType(const char* str) {
  if (strcmp(str, "conjunction") == 0) return JSListFormat::Type::CONJUNCTION;
  if (strcmp(str, "disjunction") == 0) return JSListFormat::Type::DISJUNCTION;
  if (strcmp(str, "unit") == 0) return JSListFormat::Type::UNIT;
  UNREACHABLE();
}

}  // namespace

MaybeHandle<JSListFormat> JSListFormat::InitializeListFormat(
    Isolate* isolate, Handle<JSListFormat> list_format_holder,
    Handle<Object> input_locales, Handle<Object> input_options) {
  Factory* factory = isolate->factory();

  Handle<JSReceiver> options;
  // 2. If options is undefined, then
  if (input_options->IsUndefined(isolate)) {
    // a. Let options be ObjectCreate(null).
    options = isolate->factory()->NewJSObjectWithNullProto();
    // 3. Else
  } else {
    // a. Let options be ? ToObject(options).
    ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                               Object::ToObject(isolate, input_options),
                               JSListFormat);
  }

  // 5. Let t be GetOption(options, "type", "string", «"conjunction",
  //    "disjunction", "unit"», "conjunction").
  std::unique_ptr<char[]> type_str = nullptr;
  std::vector<const char*> type_values = {"conjunction", "disjunction", "unit"};
  Maybe<bool> maybe_found_type = Intl::GetStringOption(
      isolate, options, "type", type_values, "Intl.ListFormat", &type_str);
  Type type_enum = Type::CONJUNCTION;
  MAYBE_RETURN(maybe_found_type, MaybeHandle<JSListFormat>());
  if (maybe_found_type.FromJust()) {
    DCHECK_NOT_NULL(type_str.get());
    type_enum = getType(type_str.get());
  }
  // 6. Set listFormat.[[Type]] to t.
  list_format_holder->set_type(type_enum);

  // 7. Let s be ? GetOption(options, "style", "string",
  //                          «"long", "short", "narrow"», "long").
  std::unique_ptr<char[]> style_str = nullptr;
  std::vector<const char*> style_values = {"long", "short", "narrow"};
  Maybe<bool> maybe_found_style = Intl::GetStringOption(
      isolate, options, "style", style_values, "Intl.ListFormat", &style_str);
  Style style_enum = Style::LONG;
  MAYBE_RETURN(maybe_found_style, MaybeHandle<JSListFormat>());
  if (maybe_found_style.FromJust()) {
    DCHECK_NOT_NULL(style_str.get());
    style_enum = getStyle(style_str.get());
  }
  // 15. Set listFormat.[[Style]] to s.
  list_format_holder->set_style(style_enum);

  // 10. Let r be ResolveLocale(%ListFormat%.[[AvailableLocales]],
  // requestedLocales, opt, undefined, localeData).
  Handle<JSObject> r;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, r,
      Intl::ResolveLocale(isolate, "listformat", input_locales, options),
      JSListFormat);
  Handle<String> locale;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, locale,
      Object::ToString(isolate,
                       JSObject::GetDataProperty(r, factory->locale_string())),
      JSListFormat);

  // 18. Set listFormat.[[Locale]] to the value of r.[[Locale]].
  list_format_holder->set_locale(*locale);

  std::unique_ptr<char[]> locale_name = locale->ToCString();
  icu::Locale icu_locale(locale_name.get());
  UErrorCode status = U_ZERO_ERROR;
  icu::ListFormatter* formatter = icu::ListFormatter::createInstance(
      icu_locale, GetIcuStyleString(style_enum, type_enum), status);
  // If cannot create a narrow list format, fallback to short list format.
  if (style_enum == Style::NARROW) {
    if (formatter == nullptr || U_FAILURE(status)) {
      status = U_ZERO_ERROR;
      style_enum = Style::SHORT;
      formatter = icu::ListFormatter::createInstance(
          icu_locale, GetIcuStyleString(style_enum, type_enum), status);
    }
  }
  // If cannot create a short list format, fallback to long list format.
  if (style_enum == Style::SHORT) {
    if (formatter == nullptr || U_FAILURE(status)) {
      status = U_ZERO_ERROR;
      style_enum = Style::LONG;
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
  JSObject::AddProperty(isolate, result, factory->locale_string(), locale,
                        NONE);
  JSObject::AddProperty(isolate, result, factory->style_string(),
                        format_holder->StyleAsString(isolate), NONE);
  JSObject::AddProperty(isolate, result, factory->type_string(),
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
    case Style::LONG:
      return factory->long_string();
    case Style::SHORT:
      return factory->short_string();
    case Style::NARROW:
      return factory->narrow_string();
    case Style::COUNT:
      UNREACHABLE();
  }
}

Handle<String> JSListFormat::TypeAsString(Isolate* isolate) const {
  Factory* factory = isolate->factory();
  switch (type()) {
    case Type::CONJUNCTION:
      return factory->conjunction_string();
    case Type::DISJUNCTION:
      return factory->disjunction_string();
    case Type::UNIT:
      return factory->unit_string();
    case Type::COUNT:
      UNREACHABLE();
  }
}

void JSListFormat::set_style(Style style) {
  DCHECK_GT(Style::COUNT, style);
  int value = static_cast<int>(style);
  WRITE_FIELD(this, kStyleOffset, Smi::FromInt(value));
}

JSListFormat::Style JSListFormat::style() const {
  Object* value = READ_FIELD(this, kStyleOffset);
  int style = Smi::ToInt(value);
  DCHECK_LE(0, style);
  DCHECK_GT(static_cast<int>(Style::COUNT), style);
  return static_cast<Style>(style);
}

void JSListFormat::set_type(Type type) {
  DCHECK_GT(Type::COUNT, type);
  int value = static_cast<int>(type);
  WRITE_FIELD(this, kTypeOffset, Smi::FromInt(value));
}

JSListFormat::Type JSListFormat::type() const {
  Object* value = READ_FIELD(this, kTypeOffset);
  int type = Smi::ToInt(value);
  DCHECK_LE(0, type);
  DCHECK_GT(static_cast<int>(Type::COUNT), type);
  return static_cast<Type>(type);
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"
