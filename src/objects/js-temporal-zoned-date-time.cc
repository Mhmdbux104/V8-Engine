// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-zoned-date-time.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-instant.h"
#include "src/objects/js-temporal-plain-date-time-inl.h"
#include "src/objects/js-temporal-time-zone.h"
#include "src/objects/js-temporal-zoned-date-time-inl.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

// #sec-temporal.zoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> epoch_nanoseconds, Handle<Object> time_zone_like,
    Handle<Object> calendar_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}

// #sec-temporal.now.zoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::Now(
    Isolate* isolate, Handle<Object> calendar,
    Handle<Object> temporal_time_zone_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}

// #sec-temporal.now.zoneddatetimeiso
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::NowISO(
    Isolate* isolate, Handle<Object> temporal_time_zone_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}

// #sec-temporal.zoneddatetime.from
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::From(
    Isolate* isolate, Handle<Object> item,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}

// #sec-temporal.zoneddatetime.compare
MaybeHandle<Smi> JSTemporalZonedDateTime::Compare(Isolate* isolate,
                                                  Handle<Object> one,
                                                  Handle<Object> two){
    TEMPORAL_UNIMPLEMENTED(Smi)}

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
    Handle<Object> calendar_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}
// #sec-temporal.zoneddatetime.prototype.add
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::Add(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> temporal_duration_like,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}
// #sec-temporal.zoneddatetime.prototype.subtract
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::Subtract(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle,
    Handle<Object> temporal_duration_like,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}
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
    Handle<Object> other){TEMPORAL_UNIMPLEMENTED(Oddball)}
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
MaybeHandle<JSObject> JSTemporalZonedDateTime::GetISOFields(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> handle) {
  Factory* factory = isolate->factory();
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let fields be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> fields =
      isolate->factory()->NewJSObject(isolate->object_function());
  // 4. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSObject> time_zone = Handle<JSObject>(handle->time_zone(), isolate);
  // 5. Let instant be ? CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      JSTemporalInstant::CreateTemporalInstant(
          isolate, Handle<BigInt>(handle->nanoseconds(), isolate)),
      JSObject);

  // 6. Let calendar be zonedDateTime.[[Calendar]].
  Handle<JSObject> calendar = Handle<JSObject>(handle->calendar(), isolate);
  // 7. Let dateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone, instant,
  // calendar).
  Handle<JSTemporalPlainDateTime> date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, date_time,
      JSTemporalTimeZone::BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone,
                                                             instant, calendar),
      JSObject);
  // 8. Let offset be ? BuiltinTimeZoneGetOffsetStringFor(timeZone, instant).
  Handle<String> offset;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, offset,
      JSTemporalTimeZone::BuiltinTimeZoneGetOffsetStringFor(isolate, time_zone,
                                                            instant),
      JSObject);

  // 4. Perform ! CreateDataPropertyOrThrow(fields, "calendar", calendar).
  JSObject::AddProperty(isolate, fields, factory->calendar_string(), calendar,
                        NONE);

  // 10. Perform ! CreateDataPropertyOrThrow(fields, "isoDay",
  // 𝔽(dateTime.[[ISODay]])).
  JSObject::AddProperty(
      isolate, fields, factory->isoDay_string(),
      Handle<Smi>(Smi::FromInt(date_time->iso_day()), isolate), NONE);
  // 11. Perform ! CreateDataPropertyOrThrow(fields, "isoHour",
  // 𝔽(temporalTime.[[ISOHour]])).
  JSObject::AddProperty(
      isolate, fields, factory->isoHour_string(),
      Handle<Smi>(Smi::FromInt(date_time->iso_hour()), isolate), NONE);
  // 12. Perform ! CreateDataPropertyOrThrow(fields, "isoMicrosecond",
  // 𝔽(temporalTime.[[ISOMicrosecond]])).
  JSObject::AddProperty(
      isolate, fields, factory->isoMicrosecond_string(),
      Handle<Smi>(Smi::FromInt(date_time->iso_microsecond()), isolate), NONE);
  // 13. Perform ! CreateDataPropertyOrThrow(fields, "isoMillisecond",
  // 𝔽(temporalTime.[[ISOMillisecond]])).
  JSObject::AddProperty(
      isolate, fields, factory->isoMillisecond_string(),
      Handle<Smi>(Smi::FromInt(date_time->iso_millisecond()), isolate), NONE);
  // 14. Perform ! CreateDataPropertyOrThrow(fields, "isoMinute",
  // 𝔽(temporalTime.[[ISOMinute]])).
  JSObject::AddProperty(
      isolate, fields, factory->isoMinute_string(),
      Handle<Smi>(Smi::FromInt(date_time->iso_minute()), isolate), NONE);
  // 15. Perform ! CreateDataPropertyOrThrow(fields, "isoMonth",
  // 𝔽(temporalTime.[[ISOMonth]])).
  JSObject::AddProperty(
      isolate, fields, factory->isoMonth_string(),
      Handle<Smi>(Smi::FromInt(date_time->iso_month()), isolate), NONE);
  // 16. Perform ! CreateDataPropertyOrThrow(fields, "isoNanosecond",
  // 𝔽(temporalTime.[[ISONanosecond]])).
  JSObject::AddProperty(
      isolate, fields, factory->isoNanosecond_string(),
      Handle<Smi>(Smi::FromInt(date_time->iso_nanosecond()), isolate), NONE);
  // 17. Perform ! CreateDataPropertyOrThrow(fields, "isoSecond",
  // 𝔽(temporalTime.[[ISOSecond]])).
  JSObject::AddProperty(
      isolate, fields, factory->isoSecond_string(),
      Handle<Smi>(Smi::FromInt(date_time->iso_second()), isolate), NONE);
  // 18. Perform ! CreateDataPropertyOrThrow(fields, "isoYear",
  // 𝔽(temporalTime.[[ISOYear]])).
  JSObject::AddProperty(
      isolate, fields, factory->isoYear_string(),
      Handle<Smi>(Smi::FromInt(date_time->iso_year()), isolate), NONE);
  // 19. Perform ! CreateDataPropertyOrThrow(fields, "offset", offset).
  JSObject::AddProperty(isolate, fields, factory->offset_string(), offset,
                        NONE);
  // 20. Perform ! CreateDataPropertyOrThrow(fields, "timeZone", timeZone).
  JSObject::AddProperty(isolate, fields, factory->timeZone_string(), time_zone,
                        NONE);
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
    Isolate* isolate,
    Handle<JSTemporalZonedDateTime> handle){TEMPORAL_UNIMPLEMENTED(String)}

// #sec-temporal-createtemporalzoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::
    CreateTemporalZonedDateTime(Isolate* isolate, Handle<JSFunction> target,
                                Handle<HeapObject> new_target,
                                Handle<BigInt> epoch_nanoseconds,
                                Handle<JSObject> time_zone,
                                Handle<JSObject> calendar){
        TEMPORAL_UNIMPLEMENTED(JSTemporalZonedDateTime)}

MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::
    CreateTemporalZonedDateTime(Isolate* isolate,
                                Handle<BigInt> epoch_nanoseconds,
                                Handle<JSObject> time_zone,
                                Handle<JSObject> calendar) {
  Handle<JSFunction> constructor = Handle<JSFunction>(
      JSFunction::cast(isolate->context()
                           .native_context()
                           .temporal_zoned_date_time_function()),
      isolate);
  return CreateTemporalZonedDateTime(isolate, constructor, constructor,
                                     epoch_nanoseconds, time_zone, calendar);
}

}  // namespace internal
}  // namespace v8
