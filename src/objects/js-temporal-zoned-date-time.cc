// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-zoned-date-time.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-calendar-op.h"
#include "src/objects/js-temporal-calendar.h"
#include "src/objects/js-temporal-create-object.h"
#include "src/objects/js-temporal-inl.h"
#include "src/objects/js-temporal-instant.h"
#include "src/objects/js-temporal-options.h"
#include "src/objects/js-temporal-plain-date-time-inl.h"
#include "src/objects/js-temporal-time-zone.h"
#include "src/objects/js-temporal-to-object.h"
#include "src/objects/js-temporal-zoned-date-time-inl.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

using temporal::calendar_op::CalendarEquals;
using temporal::converter::CompareEpochNanoseconds;
using temporal::converter::SystemZonedDateTime;
using temporal::converter::ToTemporalZonedDateTime;
using temporal::creator::BuiltinTimeZoneGetOffsetStringFor;
using temporal::creator::BuiltinTimeZoneGetPlainDateTimeFor;
using temporal::creator::CreateTemporalInstant;
using temporal::creator::CreateTemporalZonedDateTime;
using temporal::options::Disambiguation;
using temporal::options::GetOptionsObject;
using temporal::options::Offset;
using temporal::options::ShowOverflow;
using temporal::options::ToTemporalDisambiguation;
using temporal::options::ToTemporalOffset;
using temporal::options::ToTemporalOverflow;

// #sec-temporal.zoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> epoch_nanoseconds, Handle<Object> time_zone_like,
    Handle<Object> calendar_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}

// #sec-temporal.now.zoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::Now(
    Isolate* isolate, Handle<Object> calendar,
    Handle<Object> temporal_time_zone_like) {
  const char* method = "Temporal.Now.zonedDateTime";
  // 1. Return ? SystemZonedDateTime(temporalTimeZoneLike, calendar).
  return SystemZonedDateTime(isolate, temporal_time_zone_like, calendar,
                             method);
}

// #sec-temporal.now.zoneddatetimeiso
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::NowISO(
    Isolate* isolate, Handle<Object> temporal_time_zone_like) {
  const char* method = "Temporal.Now.zonedDateTimeISO";
  // 1. Let calendar be ! GetISO8601Calendar().
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar,
                             JSTemporalCalendar::GetISO8601Calendar(isolate),
                             JSTemporalZonedDateTime);
  // 2. Return ? SystemZonedDateTime(temporalTimeZoneLike, calendar).
  return SystemZonedDateTime(isolate, temporal_time_zone_like, calendar,
                             method);
}

// #sec-temporal.zoneddatetime.from
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::From(
    Isolate* isolate, Handle<Object> item, Handle<Object> input_options) {
  const char* method = "Temporal.ZonedDateTime.from";
  // 1. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, input_options, method),
                             JSTemporalZonedDateTime);

  // 2. If Type(item) is Object and item has an
  // [[InitializedTemporalZonedDateTime]] internal slot, then
  if (item->IsJSTemporalZonedDateTime()) {
    // a. Perform ? ToTemporalOverflow(options).
    Maybe<ShowOverflow> maybe_overflow =
        ToTemporalOverflow(isolate, options, method);
    MAYBE_RETURN(maybe_overflow, Handle<JSTemporalZonedDateTime>());

    // b. Perform ? ToTemporalDisambiguation(options).
    Maybe<Disambiguation> maybe_disambiguation =
        ToTemporalDisambiguation(isolate, options, method);
    MAYBE_RETURN(maybe_disambiguation, Handle<JSTemporalZonedDateTime>());

    // c. Perform ? ToTemporalOffset(options, "reject").
    auto maybe_offset =
        ToTemporalOffset(isolate, options, Offset::kReject, method);
    MAYBE_RETURN(maybe_offset, Handle<JSTemporalZonedDateTime>());

    // d. Return ? CreateTemporalZonedDateTime(item.[[Nanoseconds]],
    // item.[[TimeZone]], item.[[Calendar]]).
    Handle<JSTemporalZonedDateTime> zoned_date_time =
        Handle<JSTemporalZonedDateTime>::cast(item);
    return CreateTemporalZonedDateTime(
        isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate),
        Handle<JSReceiver>(zoned_date_time->time_zone(), isolate),
        Handle<JSReceiver>(zoned_date_time->calendar(), isolate));
  }
  // 3. Return ? ToTemporalZonedDateTime(item, options).
  return ToTemporalZonedDateTime(isolate, item, options, method);
}

// #sec-temporal.zoneddatetime.compare
MaybeHandle<Smi> JSTemporalZonedDateTime::Compare(Isolate* isolate,
                                                  Handle<Object> one_obj,
                                                  Handle<Object> two_obj) {
  const char* method = "Temporal.ZonedDateTime.compare";
  // 1. Set one to ? ToTemporalZonedDateTime(one).
  Handle<JSTemporalZonedDateTime> one;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, one, ToTemporalZonedDateTime(isolate, one_obj, method), Smi);
  // 2. Set two to ? ToTemporalZonedDateTime(two).
  Handle<JSTemporalZonedDateTime> two;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, two, ToTemporalZonedDateTime(isolate, two_obj, method), Smi);
  // 3. Return 𝔽(! CompareEpochNanoseconds(one.[[Nanoseconds]],
  // two.[[Nanoseconds]])).
  return CompareEpochNanoseconds(isolate,
                                 Handle<BigInt>(one->nanoseconds(), isolate),
                                 Handle<BigInt>(two->nanoseconds(), isolate));
}

// #sec-get-temporal.zoneddatetime.prototype.hoursinday
MaybeHandle<Smi> JSTemporalZonedDateTime::HoursInDay(
    Isolate* isolate,
    Handle<JSTemporalZonedDateTime> handle){TEMPORAL_UNIMPLEMENTED(Smi)}
// #sec-get-temporal.zoneddatetime.prototype.offsetnanoseconds
MaybeHandle<Smi> JSTemporalZonedDateTime::OffsetNanoseconds(
    Isolate* isolate,
    Handle<JSTemporalZonedDateTime> handle){TEMPORAL_UNIMPLEMENTED(Smi)}
// #sec-get-temporal.zoneddatetime.prototype.offset
MaybeHandle<String> JSTemporalZonedDateTime::Offset(
    Isolate* isolate,
    Handle<JSTemporalZonedDateTime> handle){TEMPORAL_UNIMPLEMENTED(String)}
// #sec-temporal.zoneddatetime.prototype.with
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::With(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> temporal_zoned_date_time_like,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}
// #sec-temporal.zoneddatetime.prototype.withplaintimne
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::WithPlainTime(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> plain_time_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}
// #sec-temporal.zoneddatetime.prototype.withplaindate
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::WithPlainDate(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> plain_date_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}
// #sec-temporal.zoneddatetime.prototype.withtimezone
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::WithTimeZone(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> time_zone_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}
// #sec-temporal.zoneddatetime.prototype.withcalendar
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::WithCalendar(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> calendar_like) {
  TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)
}

namespace {
// #sec-temporal.zoneddatetime.prototype.add
// #sec-temporal.zoneddatetime.prototype.subtract
MaybeHandle<JSTemporalZonedDateTime> AddOrSubtract(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> temporal_duration_like, Handle<Object> options, int factor) {
  TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)
}
}  // namespace

// #sec-temporal.zoneddatetime.prototype.add
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::Add(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> temporal_duration_like, Handle<Object> options) {
  return AddOrSubtract(isolate, handle, temporal_duration_like, options, 1);
}
// #sec-temporal.zoneddatetime.prototype.subtract
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::Subtract(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> temporal_duration_like, Handle<Object> options) {
  return AddOrSubtract(isolate, handle, temporal_duration_like, options, -1);
}
// #sec-temporal.zoneddatetime.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalZonedDateTime::Until(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}
// #sec-temporal.zoneddatetime.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalZonedDateTime::Since(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> other,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalDuration)}
// #sec-temporal.zoneddatetime.prototype.round
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::Round(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}
// #sec-temporal.zoneddatetime.prototype.equals
MaybeHandle<Oddball> JSTemporalZonedDateTime::Equals(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> other_obj) {
  const char* method = "Temporal.ZonedDateTime.prototype.equals";
  Factory* factory = isolate->factory();
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Set other to ? ToTemporalZonedDateTime(other).
  Handle<JSTemporalZonedDateTime> other;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, other, ToTemporalZonedDateTime(isolate, other_obj, method),
      Oddball);
  // 4. If zonedDateTime.[[Nanoseconds]] ≠ other.[[Nanoseconds]], return false.
  Maybe<bool> maybe_nanoseconds_equals =
      BigInt::Equals(isolate, Handle<BigInt>(handle->nanoseconds(), isolate),
                     Handle<BigInt>(other->nanoseconds(), isolate));
  MAYBE_RETURN(maybe_nanoseconds_equals, Handle<Oddball>());
  if (!maybe_nanoseconds_equals.FromJust()) {
    return factory->false_value();
  }
  // 5. If ? TimeZoneEquals(zonedDateTime.[[TimeZone]], other.[[TimeZone]]) is
  // false, return false.
  Maybe<bool> maybe_time_zone_equals = JSTemporalTimeZone::TimeZoneEquals(
      isolate, Handle<JSReceiver>(handle->time_zone(), isolate),
      Handle<JSReceiver>(other->time_zone(), isolate));
  MAYBE_RETURN(maybe_time_zone_equals, Handle<Oddball>());
  if (!maybe_time_zone_equals.FromJust()) {
    return factory->false_value();
  }
  // 6. Return ? CalendarEquals(zonedDateTime.[[Calendar]], other.[[Calendar]]).
  return CalendarEquals(isolate,
                        Handle<JSReceiver>(handle->calendar(), isolate),
                        Handle<JSReceiver>(other->calendar(), isolate));
}
// #sec-temporal.zoneddatetime.prototype.startofday
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::StartOfDay(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle){
    TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}
// #sec-temporal.zoneddatetime.prototype.toinstant
MaybeHandle<JSTemporalInstant> JSTemporalZonedDateTime::ToInstant(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle){
    TEMPORAL_UNIMPLEMENTED(JSTemporalInstant)}
// #sec-temporal.zoneddatetime.prototype.toplaindate
MaybeHandle<JSTemporalPlainDate> JSTemporalZonedDateTime::ToPlainDate(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDate)}
// #sec-temporal.zoneddatetime.prototype.toplaintime
MaybeHandle<JSTemporalPlainTime> JSTemporalZonedDateTime::ToPlainTime(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainTime)}
// #sec-temporal.zoneddatetime.prototype.toplaindatetime
MaybeHandle<JSTemporalPlainDateTime> JSTemporalZonedDateTime::ToPlainDateTime(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)}
// #sec-temporal.zoneddatetime.prototype.toplainyearmonth
MaybeHandle<JSTemporalPlainYearMonth> JSTemporalZonedDateTime::ToPlainYearMonth(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainYearMonth)}
// #sec-temporal.zoneddatetime.prototype.toplainmonthday
MaybeHandle<JSTemporalPlainMonthDay> JSTemporalZonedDateTime::ToPlainMonthDay(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainMonthDay)}
// #sec-temporal.zoneddatetime.prototype.getisofields
MaybeHandle<JSReceiver> JSTemporalZonedDateTime::GetISOFields(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle) {
  Factory* factory = isolate->factory();
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let fields be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> fields =
      isolate->factory()->NewJSObject(isolate->object_function());
  // 4. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(handle->time_zone(), isolate);
  // 5. Let instant be ? CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      CreateTemporalInstant(isolate,
                            Handle<BigInt>(handle->nanoseconds(), isolate)),
      JSReceiver);

  // 6. Let calendar be zonedDateTime.[[Calendar]].
  Handle<JSReceiver> calendar = Handle<JSReceiver>(handle->calendar(), isolate);
  // 7. Let dateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone, instant,
  // calendar).
  Handle<JSTemporalPlainDateTime> date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, instant, calendar),
      JSReceiver);
  // 8. Let offset be ? BuiltinTimeZoneGetOffsetStringFor(timeZone, instant).
  Handle<String> offset;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, offset,
      BuiltinTimeZoneGetOffsetStringFor(isolate, time_zone, instant),
      JSReceiver);

#define ADD_STRING_FIELD(obj, str, field) \
  JSObject::AddProperty(isolate, obj, factory->str##_string(), field, NONE);
#define ADD_INT_FIELD(obj, str, field)       \
  JSObject::AddProperty(                     \
      isolate, obj, factory->str##_string(), \
      Handle<Smi>(Smi::FromInt(date_time->field()), isolate), NONE);

  // 9. Perform ! CreateDataPropertyOrThrow(fields, "calendar", calendar).
  // 10. Perform ! CreateDataPropertyOrThrow(fields, "isoDay",
  // 𝔽(dateTime.[[ISODay]])).
  // 11. Perform ! CreateDataPropertyOrThrow(fields, "isoHour",
  // 𝔽(temporalTime.[[ISOHour]])).
  // 12. Perform ! CreateDataPropertyOrThrow(fields, "isoMicrosecond",
  // 𝔽(temporalTime.[[ISOMicrosecond]])).
  // 13. Perform ! CreateDataPropertyOrThrow(fields, "isoMillisecond",
  // 𝔽(temporalTime.[[ISOMillisecond]])).
  // 14. Perform ! CreateDataPropertyOrThrow(fields, "isoMinute",
  // 𝔽(temporalTime.[[ISOMinute]])).
  // 15. Perform ! CreateDataPropertyOrThrow(fields, "isoMonth",
  // 𝔽(temporalTime.[[ISOMonth]])).
  // 16. Perform ! CreateDataPropertyOrThrow(fields, "isoNanosecond",
  // 𝔽(temporalTime.[[ISONanosecond]])).
  // 17. Perform ! CreateDataPropertyOrThrow(fields, "isoSecond",
  // 𝔽(temporalTime.[[ISOSecond]])).
  // 18. Perform ! CreateDataPropertyOrThrow(fields, "isoYear",
  // 𝔽(temporalTime.[[ISOYear]])).
  // 19. Perform ! CreateDataPropertyOrThrow(fields, "offset", offset).
  // 20. Perform ! CreateDataPropertyOrThrow(fields, "timeZone", timeZone).
  ADD_STRING_FIELD(fields, calendar, calendar)
  ADD_INT_FIELD(fields, isoDay, iso_day)
  ADD_INT_FIELD(fields, isoHour, iso_hour)
  ADD_INT_FIELD(fields, isoMicrosecond, iso_microsecond)
  ADD_INT_FIELD(fields, isoMillisecond, iso_millisecond)
  ADD_INT_FIELD(fields, isoMinute, iso_minute)
  ADD_INT_FIELD(fields, isoMonth, iso_month)
  ADD_INT_FIELD(fields, isoSecond, iso_second)
  ADD_INT_FIELD(fields, isoYear, iso_year)
  ADD_STRING_FIELD(fields, offset, offset)
  ADD_STRING_FIELD(fields, timeZone, time_zone)
  // 21. Return fields.
  return fields;
}

// #sec-temporal.zoneddatetime.prototype.tostring
MaybeHandle<String> JSTemporalZonedDateTime::ToString(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(String)}

// #sec-temporal.zoneddatetime.prototype.tolocalestring
MaybeHandle<String> JSTemporalZonedDateTime::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> locales,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(String)}

// #sec-temporal.zoneddatetime.prototype.tojson
MaybeHandle<String> JSTemporalZonedDateTime::ToJSON(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle) {
  TEMPORAL_UNIMPLEMENTED(String)
}

}  // namespace internal
}  // namespace v8
