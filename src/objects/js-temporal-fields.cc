// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <iomanip>
#include <sstream>

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-temporal.h"

namespace v8 {
namespace internal {
namespace temporal {
namespace fields {

// #sec-temporal-preparetemporalfields
MaybeHandle<JSReceiver> PrepareTemporalFields(Isolate* isolate,
                                              Handle<JSReceiver> fields,
                                              Handle<Object> field_names,
                                              bool require_day,
                                              bool require_time_zone) {
  Handle<FixedArray> names;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, names,
      Object::CreateListFromArrayLike(isolate, field_names,
                                      ElementTypes::kStringAndSymbol),
      JSReceiver);
  return PrepareTemporalFields(isolate, fields, names, require_day,
                               require_time_zone);
}

V8_WARN_UNUSED_RESULT MaybeHandle<JSReceiver> PrepareTemporalFields(
    Isolate* isolate, Handle<JSReceiver> fields, Handle<FixedArray> field_names,
    bool require_day, bool require_time_zone) {
  Factory* factory = isolate->factory();
  // 1. Assert: Type(fields) is Object.
  // 2. Let result be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> result = isolate->factory()->NewJSObjectWithNullProto();
  // 3. For each value property of fieldNames, do
  int length = field_names->length();
  for (int i = 0; i < length; i++) {
    Handle<Object> property_obj = Handle<Object>(field_names->get(i), isolate);
    CHECK(property_obj->IsString());
    Handle<String> property;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, property, Object::ToString(isolate, property_obj), JSReceiver);

    // a. Let value be ? Get(fields, property).
    Handle<Object> value;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, value, Object::GetPropertyOrElement(isolate, fields, property),
        JSReceiver);

    // b. If value is undefined, then
    if (value->IsUndefined()) {
      // i. If requiredFields contains property, then
      if ((require_day && property->Equals(*(factory->day_string()))) ||
          (require_time_zone &&
           property->Equals(*(factory->timeZone_string())))) {
        // 1. Throw a TypeError exception.
        THROW_NEW_ERROR(isolate,
                        NewRangeError(MessageTemplate::kInvalidTimeValue),
                        JSReceiver);
      }
      // ii. Else,
      // 1. If property is in the Property column of Table 13, then
      // a. Set value to the corresponding Default value of the same row.
      if (property->Equals(*(factory->hour_string())) ||
          property->Equals(*(factory->minute_string())) ||
          property->Equals(*(factory->second_string())) ||
          property->Equals(*(factory->millisecond_string())) ||
          property->Equals(*(factory->microsecond_string())) ||
          property->Equals(*(factory->nanosecond_string()))) {
        value = Handle<Object>(Smi::zero(), isolate);
      }
    } else {
      // c. Else,
      // i. If property is in the Property column of Table 13 and there is a
      // Conversion value in the same row, then
      // 1. Let Conversion represent the abstract operation named by the
      // Conversion value of the same row.
      // 2. Set value to ? Conversion(value).
      if (property->Equals(*(factory->month_string())) ||
          property->Equals(*(factory->day_string()))) {
        ASSIGN_RETURN_ON_EXCEPTION(
            isolate, value, ToPositiveInteger(isolate, value), JSReceiver);
      } else if (property->Equals(*(factory->year_string())) ||
                 property->Equals(*(factory->hour_string())) ||
                 property->Equals(*(factory->minute_string())) ||
                 property->Equals(*(factory->second_string())) ||
                 property->Equals(*(factory->millisecond_string())) ||
                 property->Equals(*(factory->microsecond_string())) ||
                 property->Equals(*(factory->nanosecond_string())) ||
                 property->Equals(*(factory->eraYear_string()))) {
        ASSIGN_RETURN_ON_EXCEPTION(isolate, value,
                                   ToIntegerThrowOnInfinity(isolate, value),
                                   JSReceiver);
      } else if (property->Equals(*(factory->monthCode_string())) ||
                 property->Equals(*(factory->offset_string())) ||
                 property->Equals(*(factory->era_string()))) {
        ASSIGN_RETURN_ON_EXCEPTION(
            isolate, value, Object::ToString(isolate, value), JSReceiver);
      }
    }
    // d. Perform ! CreateDataPropertyOrThrow(result, property, value).
    JSObject::AddProperty(isolate, result, property, value, NONE);
  }
  // 4. Return result.
  return result;
}

}  // namespace fields
}  // namespace temporal
}  // namespace internal
}  // namespace v8
