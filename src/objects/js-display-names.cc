// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTL_SUPPORT
#error Internationalization is expected to be enabled.
#endif  // V8_INTL_SUPPORT

#include "src/objects/js-display-names.h"
#include "src/objects/js-display-names-inl.h"

#include <memory>
#include <vector>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/intl-objects.h"
#include "src/objects/managed.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

// ecma402 #sec-Intl.DisplayNames
MaybeHandle<JSDisplayNames> JSDisplayNames::New(Isolate* isolate,
                                                Handle<Map> map,
                                                Handle<Object> locales,
                                                Handle<Object> input_options) {
  Handle<JSDisplayNames> display_names = Handle<JSDisplayNames>::cast(
      isolate->factory()->NewFastOrSlowJSObjectFromMap(map));
  DisallowHeapAllocation no_gc;
  display_names->set_flags(0);
  // display_names->set_type(type_enum);
  // display_names->set_style(style_enum);

  return display_names;
}

// ecma402 #sec-Intl.DisplayNames.prototype.resolvedOptions
Handle<JSObject> JSDisplayNames::ResolvedOptions(
    Isolate* isolate, Handle<JSDisplayNames> format) {
  Factory* factory = isolate->factory();
  // 4. Let options be ! ObjectCreate(%ObjectPrototype%).
  Handle<JSObject> result = factory->NewJSObject(isolate->object_function());

  // 5.  For each row of Table 1, except the header row, do
  //  Table 1: Resolved Options of DisplayNames Instances
  //  Internal Slot    Property
  //  [[Locale]]       "locale"
  //  [[Style]]        "style"
  //  [[Type]]         "type"
  //  [[Fallback]]     "fallback"
  Handle<String> locale(format->locale(), isolate);
  JSObject::AddProperty(isolate, result, factory->locale_string(), locale,
                        NONE);
  JSObject::AddProperty(isolate, result, factory->type_string(),
                        format->TypeAsString(), NONE);
  JSObject::AddProperty(isolate, result, factory->style_string(),
                        format->StyleAsString(), NONE);
  JSObject::AddProperty(isolate, result, factory->fallback_string(),
                        format->FallbackAsString(), NONE);
  // 6. Return options.
  return result;
}

Handle<String> JSDisplayNames::StyleAsString() const {
  switch (style()) {
    case Style::kLong:
      return GetReadOnlyRoots().long_string_handle();
    case Style::kShort:
      return GetReadOnlyRoots().short_string_handle();
    case Style::kNarrow:
      return GetReadOnlyRoots().narrow_string_handle();
  }
  UNREACHABLE();
}

Handle<String> JSDisplayNames::TypeAsString() const {
  switch (type()) {
    case Type::kLanguage:
      return GetReadOnlyRoots().language_string_handle();
    case Type::kRegion:
      return GetReadOnlyRoots().region_string_handle();
    case Type::kScript:
      return GetReadOnlyRoots().script_string_handle();
    case Type::kCurrency:
      return GetReadOnlyRoots().currency_string_handle();
    case Type::kWeekday:
      return GetReadOnlyRoots().weekday_string_handle();
    case Type::kMonth:
      return GetReadOnlyRoots().month_string_handle();
    case Type::kQuarter:
      return GetReadOnlyRoots().quarter_string_handle();
    case Type::kDayPeriod:
      return GetReadOnlyRoots().dayPeriod_string_handle();
    case Type::kDateTimeField:
      return GetReadOnlyRoots().dateTimeField_string_handle();
  }
  UNREACHABLE();
}

Handle<String> JSDisplayNames::FallbackAsString() const {
  switch (fallback()) {
    case Fallback::kCode:
      return GetReadOnlyRoots().code_string_handle();
    case Fallback::kNone:
      return GetReadOnlyRoots().none_string_handle();
  }
  UNREACHABLE();
}

// ecma402 #sec-Intl.DisplayNames.prototype.of
MaybeHandle<String> JSDisplayNames::Of(Isolate* isolate,
                                       Handle<JSDisplayNames> holder,
                                       Handle<Object> code) {
  icu::UnicodeString ret("hello");
  return Intl::ToString(isolate, ret);
}

namespace {

struct CheckCalendar {
  static const char* key() { return "calendar"; }
  static const char* path() { return nullptr; }
};

}  // namespace

const std::set<std::string>& JSDisplayNames::GetAvailableLocales() {
  static base::LazyInstance<
      Intl::AvailableLocales<icu::Locale, CheckCalendar>>::type
      available_locales = LAZY_INSTANCE_INITIALIZER;
  return available_locales.Pointer()->Get();
}

}  // namespace internal
}  // namespace v8
