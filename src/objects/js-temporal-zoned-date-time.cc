// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-zoned-date-time.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-calendar-op.h"
#include "src/objects/js-temporal-calendar.h"
#include "src/objects/js-temporal-create-object.h"
#include "src/objects/js-temporal-fields.h"
#include "src/objects/js-temporal-inl.h"
#include "src/objects/js-temporal-instant-inl.h"
#include "src/objects/js-temporal-instant.h"
#include "src/objects/js-temporal-math.h"
#include "src/objects/js-temporal-options.h"
#include "src/objects/js-temporal-parser.h"
#include "src/objects/js-temporal-plain-date-inl.h"
#include "src/objects/js-temporal-plain-date-time-inl.h"
#include "src/objects/js-temporal-plain-time-inl.h"
#include "src/objects/js-temporal-time-zone.h"
#include "src/objects/js-temporal-to-object.h"
#include "src/objects/js-temporal-to-string.h"
#include "src/objects/js-temporal-zoned-date-time-inl.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

using temporal::DateTimeRecord;
using temporal::DateTimeRecordCommon;
using temporal::DurationRecord;
using temporal::RejectTemporalCalendarType;
using temporal::calendar_op::CalendarEquals;
using temporal::calendar_op::CalendarFields;
using temporal::calendar_op::CalendarMergeFields;
using temporal::calendar_op::ConsolidateCalendars;
using temporal::calendar_op::GetOffsetNanosecondsFor;
using temporal::calendar_op::MonthDayFromFields;
using temporal::calendar_op::YearMonthFromFields;
using temporal::converter::CompareEpochNanoseconds;
using temporal::converter::SystemZonedDateTime;
using temporal::converter::ToTemporalCalendar;
using temporal::converter::ToTemporalCalendarWithISODefault;
using temporal::converter::ToTemporalDate;
using temporal::converter::ToTemporalTime;
using temporal::converter::ToTemporalTimeZone;
using temporal::converter::ToTemporalZonedDateTime;
using temporal::creator::BuiltinTimeZoneGetInstantFor;
using temporal::creator::BuiltinTimeZoneGetPlainDateTimeFor;
using temporal::creator::CreateTemporalDate;
using temporal::creator::CreateTemporalDateTime;
using temporal::creator::CreateTemporalDuration;
using temporal::creator::CreateTemporalInstant;
using temporal::creator::CreateTemporalTime;
using temporal::creator::CreateTemporalZonedDateTime;
using temporal::fields::InterpretTemporalDateTimeFields;
using temporal::fields::PreparePartialTemporalFields;
using temporal::fields::PrepareTemporalFields;
using temporal::fields::ToLimitedTemporalDuration;
using temporal::math::AddISODate;
using temporal::math::AddZonedDateTime;
using temporal::math::AdjustRoundedDurationDays;
using temporal::math::BalanceDuration;
using temporal::math::DifferenceInstant;
using temporal::math::DifferenceZonedDateTime;
using temporal::math::InterpretISODateTimeOffset;
using temporal::math::IsValidEpochNanoseconds;
using temporal::math::RoundDuration;
using temporal::math::RoundISODateTime;
using temporal::options::Disambiguation;
using temporal::options::GetOptionsObject;
using temporal::options::Offset;
using temporal::options::Precision;
using temporal::options::RoundingMode;
using temporal::options::ShowCalendar;
using temporal::options::ShowOffset;
using temporal::options::ShowOverflow;
using temporal::options::ShowTimeZone;
using temporal::options::ToSecondsStringPrecision;
using temporal::options::ToShowCalendarOption;
using temporal::options::ToShowOffsetOption;
using temporal::options::ToShowTimeZoneNameOption;
using temporal::options::ToTemporalDisambiguation;
using temporal::options::ToTemporalOffset;
using temporal::options::ToTemporalOverflow;
using temporal::options::ToTemporalRoundingIncrement;
using temporal::options::ToTemporalRoundingMode;
using temporal::options::Unit;
using temporal::parser::ParseTimeZoneOffsetString;
using temporal::writer::BuiltinTimeZoneGetOffsetStringFor;
using temporal::writer::TemporalZonedDateTimeToString;

// #sec-temporal.zoneddatetime
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> epoch_nanoseconds_obj, Handle<Object> time_zone_like,
    Handle<Object> calendar_like) {
  const char* method = "Temporal.ZonedDateTime";
  // 1. If NewTarget is undefined, then
  if (new_target->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(
        isolate,
        NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                     isolate->factory()->NewStringFromAsciiChecked(method)),
        JSTemporalZonedDateTime);
  }
  // 2. Set epochNanoseconds to ? ToBigInt(epochNanoseconds).
  Handle<BigInt> epoch_nanoseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, epoch_nanoseconds,
                             BigInt::FromObject(isolate, epoch_nanoseconds_obj),
                             JSTemporalZonedDateTime);
  // 3. If ! IsValidEpochNanoseconds(epochNanoseconds) is false, throw a
  // RangeError exception.
  if (!IsValidEpochNanoseconds(isolate, epoch_nanoseconds)) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalZonedDateTime);
  }

  // 4. Let timeZone be ? ToTemporalTimeZone(timeZoneLike).
  Handle<JSReceiver> time_zone;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, time_zone, ToTemporalTimeZone(isolate, time_zone_like, method),
      JSTemporalZonedDateTime);

  // 5. Let calendar be ? ToTemporalCalendarWithISODefault(calendarLike).
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, time_zone,
      ToTemporalCalendarWithISODefault(isolate, calendar_like, method),
      JSTemporalZonedDateTime);
  // 6. Return ? CreateTemporalZonedDateTime(epochNanoseconds, timeZone,
  // calendar, NewTarget).
  return CreateTemporalZonedDateTime(isolate, target, new_target,
                                     epoch_nanoseconds, time_zone, calendar);
}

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
    Isolate* isolate, Handle<Object> item, Handle<Object> options_obj) {
  const char* method = "Temporal.ZonedDateTime.from";
  // 1. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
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
    Maybe<enum Offset> maybe_offset =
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
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time) {
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  // 4. Let instant be ! CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      CreateTemporalInstant(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate)),
      Smi);
  // 5. Let isoCalendar be ! GetISO8601Calendar().
  Handle<JSReceiver> iso_calendar;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, iso_calendar,
                             JSTemporalCalendar::GetISO8601Calendar(isolate),
                             Smi);
  // 6. Let temporalDateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone,
  // instant, isoCalendar).
  Handle<JSTemporalPlainDateTime> temporal_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, temporal_date_time,
                             BuiltinTimeZoneGetPlainDateTimeFor(
                                 isolate, time_zone, instant, iso_calendar),
                             Smi);
  // 7. Let year be temporalDateTime.[[ISOYear]].
  // 8. Let month be temporalDateTime.[[ISOMonth]].
  // 9. Let day be temporalDateTime.[[ISODay]].
  // 10. Let today be ? CreateTemporalDateTime(year, month, day, 0, 0, 0, 0, 0,
  // 0, isoCalendar).
  Handle<JSTemporalPlainDateTime> today;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, today,
      CreateTemporalDateTime(isolate, temporal_date_time->iso_year(),
                             temporal_date_time->iso_month(),
                             temporal_date_time->iso_day(), 0, 0, 0, 0, 0, 0,
                             iso_calendar),
      Smi);
  // 11. Let tomorrowFields be ? AddISODate(year, month, day, 0, 0, 0, 1,
  // "reject").
  int32_t tomorrow_year, tomorrow_month, tomorrow_day;
  Maybe<bool> maybe_tomorrow_fields = AddISODate(
      isolate, temporal_date_time->iso_year(), temporal_date_time->iso_month(),
      temporal_date_time->iso_day(), 0, 0, 0, 1, ShowOverflow::kReject,
      &tomorrow_year, &tomorrow_month, &tomorrow_day);
  MAYBE_RETURN(maybe_tomorrow_fields, Handle<Smi>());

  // 12. Let tomorrow be ? CreateTemporalDateTime(tomorrowFields.[[Year]],
  // tomorrowFields.[[Month]], tomorrowFields.[[Day]], 0, 0, 0, 0, 0, 0,
  // isoCalendar).
  Handle<JSTemporalPlainDateTime> tomorrow;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, tomorrow,
      CreateTemporalDateTime(isolate, tomorrow_year, tomorrow_month,
                             tomorrow_day, 0, 0, 0, 0, 0, 0, iso_calendar),
      Smi);
  // 13. Let todayInstant be ? BuiltinTimeZoneGetInstantFor(timeZone, today,
  // "compatible").
  Handle<JSTemporalInstant> today_instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, today_instant,
      BuiltinTimeZoneGetInstantFor(isolate, time_zone, today,
                                   Disambiguation::kCompatible),
      Smi);
  // 14. Let tomorrowInstant be ? BuiltinTimeZoneGetInstantFor(timeZone,
  // tomorrow, "compatible").
  Handle<JSTemporalInstant> tomorrow_instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, tomorrow_instant,
      BuiltinTimeZoneGetInstantFor(isolate, time_zone, tomorrow,
                                   Disambiguation::kCompatible),
      Smi);
  // 15. Let diffNs be tomorrowInstant.[[Nanoseconds]] −
  // todayInstant.[[Nanoseconds]].
  Handle<BigInt> diff_ns;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, diff_ns,
      BigInt::Subtract(isolate,
                       Handle<BigInt>(tomorrow_instant->nanoseconds(), isolate),
                       Handle<BigInt>(today_instant->nanoseconds(), isolate)),
      Smi);
  // 16. Return 𝔽(diffNs / (3.6 × 1012)).
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, diff_ns,
      BigInt::Subtract(isolate, diff_ns,
                       BigInt::FromInt64(isolate, 3600000000000)),
      Smi);
  int32_t res = static_cast<int32_t>(diff_ns->AsInt64());
  return Handle<Smi>(Smi::FromInt(res), isolate);
}
// #sec-get-temporal.zoneddatetime.prototype.offsetnanoseconds
MaybeHandle<Object> JSTemporalZonedDateTime::OffsetNanoseconds(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time) {
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  // 4. Let instant be ! CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      CreateTemporalInstant(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate)),
      Object);
  // 5. Return 𝔽(? GetOffsetNanosecondsFor(timeZone, instant)).
  Maybe<int64_t> maybe_result =
      GetOffsetNanosecondsFor(isolate, time_zone, instant);
  MAYBE_RETURN(maybe_result, Handle<Object>());
  return isolate->factory()->NewNumberFromInt64(maybe_result.FromJust());
}

// #sec-get-temporal.zoneddatetime.prototype.offset
MaybeHandle<String> JSTemporalZonedDateTime::Offset(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time) {
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let instant be ! CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      CreateTemporalInstant(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate)),
      String);
  // 4. Return ? BuiltinTimeZoneGetOffsetStringFor(zonedDateTime.[[TimeZone]],
  // instant).
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  return BuiltinTimeZoneGetOffsetStringFor(isolate, time_zone, instant);
}
// #sec-temporal.zoneddatetime.prototype.with
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::With(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Handle<Object> temporal_zoned_date_time_like_obj,
    Handle<Object> options_obj) {
  const char* method = "Temporal.ZonedDateTime.prototype.with";
  Factory* factory = isolate->factory();
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. If Type(temporalZonedDateTimeLike) is not Object, then
  if (!temporal_zoned_date_time_like_obj->IsJSReceiver()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalZonedDateTime);
  }
  Handle<JSReceiver> temporal_zoned_date_time_like =
      Handle<JSReceiver>::cast(temporal_zoned_date_time_like_obj);
  // 4. Perform ? RejectTemporalCalendarType(temporalZonedDateTimeLike).
  Maybe<bool> maybe_reject =
      RejectTemporalCalendarType(isolate, temporal_zoned_date_time_like);

  MAYBE_RETURN(maybe_reject, Handle<JSTemporalZonedDateTime>());

  // 5. Let calendarProperty be ? Get(temporalZonedDateTimeLike, "calendar").
  Handle<Object> calendar_property;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, calendar_property,
      Object::GetPropertyOrElement(isolate, temporal_zoned_date_time_like,
                                   factory->calendar_string()),
      JSTemporalZonedDateTime);

  // 6. If calendarProperty is not undefined, then
  if (!calendar_property->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalZonedDateTime);
  }
  // 7. Let timeZoneProperty be ? Get(temporalZonedDateTimeLike, "timeZone").
  Handle<Object> time_zone_property;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, time_zone_property,
      Object::GetPropertyOrElement(isolate, temporal_zoned_date_time_like,
                                   factory->timeZone_string()),
      JSTemporalZonedDateTime);
  // 8. If timeZoneProperty is not undefined, then
  if (!time_zone_property->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalZonedDateTime);
  }
  // 9. Let calendar be zonedDateTime.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate);
  // 10. Let fieldNames be ? CalendarFields(calendar, « "day", "hour",
  // "microsecond", "millisecond", "minute", "month", "monthCode", "nanosecond",
  // "second", "year" »).
  Handle<FixedArray> field_names = factory->NewFixedArray(10);
  int i = 0;
  field_names->set(i++, *(factory->day_string()));
  field_names->set(i++, *(factory->hour_string()));
  field_names->set(i++, *(factory->microsecond_string()));
  field_names->set(i++, *(factory->millisecond_string()));
  field_names->set(i++, *(factory->minute_string()));
  field_names->set(i++, *(factory->month_string()));
  field_names->set(i++, *(factory->monthCode_string()));
  field_names->set(i++, *(factory->nanosecond_string()));
  field_names->set(i++, *(factory->second_string()));
  field_names->set(i++, *(factory->year_string()));
  CHECK_EQ(i, 10);
  ASSIGN_RETURN_ON_EXCEPTION(isolate, field_names,
                             CalendarFields(isolate, calendar, field_names),
                             JSTemporalZonedDateTime);
  // 11. Append "offset" to fieldNames.
  field_names = FixedArray::SetAndGrow(
      isolate, field_names, field_names->length(), factory->offset_string());

  // 12. Let partialZonedDateTime be ?
  // PreparePartialTemporalFields(temporalZonedDateTimeLike, fieldNames).
  Handle<JSObject> partial_zoned_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, partial_zoned_date_time,
      PreparePartialTemporalFields(isolate, temporal_zoned_date_time_like,
                                   field_names),
      JSTemporalZonedDateTime);
  // 13. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalZonedDateTime);

  // 14. Let disambiguation be ? ToTemporalDisambiguation(options).
  Maybe<Disambiguation> maybe_disambiguation =
      ToTemporalDisambiguation(isolate, options, method);
  MAYBE_RETURN(maybe_disambiguation, Handle<JSTemporalZonedDateTime>());
  Disambiguation disambiguation = maybe_disambiguation.FromJust();

  // 15. Let offset be ? ToTemporalOffset(options, "prefer").
  Maybe<enum Offset> maybe_offset =
      ToTemporalOffset(isolate, options, Offset::kPrefer, method);
  MAYBE_RETURN(maybe_offset, Handle<JSTemporalZonedDateTime>());
  enum Offset offset = maybe_offset.FromJust();

  // 16. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  // 17. Append "timeZone" to fieldNames.
  field_names = FixedArray::SetAndGrow(
      isolate, field_names, field_names->length(), factory->timeZone_string());
  // 18. Let fields be ? PrepareTemporalFields(zonedDateTime, fieldNames, «
  // "timeZone" »).
  Handle<JSReceiver> fields;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      PrepareTemporalFields(isolate, zoned_date_time, field_names, false, true),
      JSTemporalZonedDateTime);
  // 19. Set fields to ? CalendarMergeFields(calendar, fields,
  // partialZonedDateTime).
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      CalendarMergeFields(isolate, calendar, fields, partial_zoned_date_time),
      JSTemporalZonedDateTime);

  // 20. Set fields to ? PrepareTemporalFields(fields, fieldNames, « "timeZone"
  // »).
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, fields,
      PrepareTemporalFields(isolate, fields, field_names, false, true),
      JSTemporalZonedDateTime);
  // 21. Let offsetString be ? Get(partialZonedDateTime, "offset").
  Handle<Object> offset_string_obj;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, offset_string_obj,
      Object::GetPropertyOrElement(isolate, partial_zoned_date_time,
                                   factory->offset_string()),
      JSTemporalZonedDateTime);
  // 22. If offsetString is not undefined, then
  if (!offset_string_obj->IsUndefined()) {
    // a. Perform ? Set(fields, "offset", offsetString).
    Handle<Object> status;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, status,
        Runtime::SetObjectProperty(isolate, fields, factory->offset_string(),
                                   offset_string_obj, StoreOrigin::kMaybeKeyed,
                                   Just(ShouldThrow::kThrowOnError)),
        JSTemporalZonedDateTime);
    // 23. Else,
  } else {
    // a. Set offsetString to ? Get(fields, "offset").
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, offset_string_obj,
        Object::GetPropertyOrElement(isolate, fields, factory->offset_string()),
        JSTemporalZonedDateTime);
    // Set offsetString to ? ToString(offsetString)
    // see https://github.com/tc39/proposal-temporal/pull/1762
    ASSIGN_RETURN_ON_EXCEPTION(isolate, offset_string_obj,
                               Object::ToString(isolate, offset_string_obj),
                               JSTemporalZonedDateTime);
  }
  // 24. Let dateTimeResult be ? InterpretTemporalDateTimeFields(calendar,
  // fields, options).
  Maybe<DateTimeRecord> maybe_date_time_result =
      InterpretTemporalDateTimeFields(isolate, calendar, fields, options,
                                      method);
  MAYBE_RETURN(maybe_date_time_result, Handle<JSTemporalZonedDateTime>());
  DateTimeRecord date_time_result = maybe_date_time_result.FromJust();

  // 25. Let offsetNanoseconds be ? ParseTimeZoneOffsetString(offsetString).
  CHECK(offset_string_obj->IsString());
  Handle<String> offset_string = Handle<String>::cast(offset_string_obj);

  Handle<BigInt> offset_nanoseconds_bigint;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, offset_nanoseconds_bigint,
                             ParseTimeZoneOffsetString(isolate, offset_string),
                             JSTemporalZonedDateTime);
  int64_t offset_nanoseconds = offset_nanoseconds_bigint->AsInt64();

  // 26. Let epochNanoseconds be ?
  // InterpretISODateTimeOffset(dateTimeResult.[[Year]],
  // dateTimeResult.[[Month]], dateTimeResult.[[Day]], dateTimeResult.[[Hour]],
  // dateTimeResult.[[Minute]], dateTimeResult.[[Second]],
  // dateTimeResult.[[Millisecond]], dateTimeResult.[[Microsecond]],
  // dateTimeResult.[[Nanosecond]], offsetNanoseconds, timeZone, disambiguation,
  // offset).
  Handle<BigInt> epoch_nanoseconds;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, epoch_nanoseconds,
      InterpretISODateTimeOffset(
          isolate, date_time_result.year, date_time_result.month,
          date_time_result.day, date_time_result.hour, date_time_result.minute,
          date_time_result.second, date_time_result.millisecond,
          date_time_result.microsecond, date_time_result.nanosecond,
          offset_nanoseconds, false, time_zone, disambiguation, offset, method),
      JSTemporalZonedDateTime);

  // 27. Return ? CreateTemporalZonedDateTime(epochNanoseconds, timeZone,
  // calendar).
  return CreateTemporalZonedDateTime(
      isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate),
      time_zone, calendar);
}

// #sec-temporal.zoneddatetime.prototype.withplaintimne
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::WithPlainTime(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Handle<Object> plain_time_like) {
  const char* method = "Temporal.ZonedDateTime.prototype.withPlainTime";
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. If plainTimeLike is undefined, then
  Handle<JSTemporalPlainTime> plain_time;
  if (plain_time_like->IsUndefined()) {
    // a. Let plainTime be ? CreateTemporalTime(0, 0, 0, 0, 0, 0).
    ASSIGN_RETURN_ON_EXCEPTION(isolate, plain_time,
                               CreateTemporalTime(isolate, 0, 0, 0, 0, 0, 0),
                               JSTemporalZonedDateTime);
    // 4. Else,
  } else {
    // a. Let plainTime be ? ToTemporalTime(plainTimeLike).
    ASSIGN_RETURN_ON_EXCEPTION(isolate, plain_time,
                               ToTemporalTime(isolate, plain_time_like, method),
                               JSTemporalZonedDateTime);
  }
  // 5. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  // 6. Let instant be ! CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      CreateTemporalInstant(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate)),
      JSTemporalZonedDateTime);
  // 7. Let calendar be zonedDateTime.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate);
  // 8. Let plainDateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone,
  // instant, calendar).
  Handle<JSTemporalPlainDateTime> plain_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, plain_date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, instant, calendar),
      JSTemporalZonedDateTime);
  // 9. Let resultPlainDateTime be ?
  // CreateTemporalDateTime(plainDateTime.[[ISOYear]],
  // plainDateTime.[[ISOMonth]], plainDateTime.[[ISODay]],
  // plainTime.[[ISOHour]], plainTime.[[ISOMinute]], plainTime.[[ISOSecond]],
  // plainTime.[[ISOMillisecond]], plainTime.[[ISOMicrosecond]],
  // plainTime.[[ISONanosecond]], calendar).
  Handle<JSTemporalPlainDateTime> result_plain_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, result_plain_date_time,
      CreateTemporalDateTime(
          isolate, plain_date_time->iso_year(), plain_date_time->iso_month(),
          plain_date_time->iso_day(), plain_time->iso_hour(),
          plain_time->iso_minute(), plain_time->iso_second(),
          plain_time->iso_millisecond(), plain_time->iso_microsecond(),
          plain_time->iso_nanosecond(), calendar),
      JSTemporalZonedDateTime);
  // 10. Let instant be ? BuiltinTimeZoneGetInstantFor(timeZone,
  // resultPlainDateTime, "compatible").
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      BuiltinTimeZoneGetInstantFor(isolate, time_zone, result_plain_date_time,
                                   Disambiguation::kCompatible),
      JSTemporalZonedDateTime);
  // 11. Return ? CreateTemporalZonedDateTime(instant.[[Nanoseconds]], timeZone,
  // calendar).
  return CreateTemporalZonedDateTime(
      isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate),
      time_zone, calendar);
}

// #sec-temporal.zoneddatetime.prototype.withplaindate
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::WithPlainDate(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Handle<Object> plain_date_like) {
  const char* method = "Temporal.ZonedDateTime.prototype.withPlainDate";
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let plainDate be ? ToTemporalDate(plainDateLike).
  Handle<JSTemporalPlainDate> plain_date;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, plain_date,
                             ToTemporalDate(isolate, plain_date_like, method),
                             JSTemporalZonedDateTime);
  // 4. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  // 5. Let instant be ! CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      CreateTemporalInstant(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate)),
      JSTemporalZonedDateTime);
  // 6. Let plainDateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone,
  // instant, zonedDateTime.[[Calendar]]).
  Handle<JSTemporalPlainDateTime> plain_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, plain_date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(
          isolate, time_zone, instant,
          Handle<JSReceiver>(zoned_date_time->calendar(), isolate)),
      JSTemporalZonedDateTime);
  // 7. Let calendar be ? ConsolidateCalendars(zonedDateTime.[[Calendar]],
  // plainDate.[[Calendar]]).
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, calendar,
      ConsolidateCalendars(
          isolate, Handle<JSReceiver>(zoned_date_time->calendar(), isolate),
          Handle<JSReceiver>(plain_date->calendar(), isolate)),
      JSTemporalZonedDateTime);
  // 8. Let resultPlainDateTime be ?
  // CreateTemporalDateTime(plainDate.[[ISOYear]], plainDate.[[ISOMonth]],
  // plainDate.[[ISODay]], plainDateTime.[[ISOHour]],
  // plainDateTime.[[ISOMinute]], plainDateTime.[[ISOSecond]],
  // plainDateTime.[[ISOMillisecond]], plainDateTime.[[ISOMicrosecond]],
  // plainDateTime.[[ISONanosecond]], calendar).
  Handle<JSTemporalPlainDateTime> result_plain_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, result_plain_date_time,
      CreateTemporalDateTime(
          isolate, plain_date->iso_year(), plain_date->iso_month(),
          plain_date->iso_day(), plain_date_time->iso_hour(),
          plain_date_time->iso_minute(), plain_date_time->iso_second(),
          plain_date_time->iso_millisecond(),
          plain_date_time->iso_microsecond(), plain_date_time->iso_nanosecond(),
          calendar),
      JSTemporalZonedDateTime);
  // 9. Set instant to ? BuiltinTimeZoneGetInstantFor(timeZone,
  // resultPlainDateTime, "compatible").
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      BuiltinTimeZoneGetInstantFor(isolate, time_zone, result_plain_date_time,
                                   Disambiguation::kCompatible),
      JSTemporalZonedDateTime);
  // 10. Return ? CreateTemporalZonedDateTime(instant.[[Nanoseconds]], timeZone,
  // calendar).
  return CreateTemporalZonedDateTime(
      isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate),
      time_zone, calendar);
}

// #sec-temporal.zoneddatetime.prototype.withtimezone
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::WithTimeZone(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Handle<Object> time_zone_like) {
  const char* method = "Temporal.ZonedDateTime.prototype.withTimeZone";
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let timeZone be ? ToTemporalTimeZone(timeZoneLike).
  Handle<JSReceiver> time_zone;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, time_zone, ToTemporalTimeZone(isolate, time_zone_like, method),
      JSTemporalZonedDateTime);

  // 4. Return ? CreateTemporalZonedDateTime(zonedDateTime.[[Nanoseconds]],
  // timeZone, zonedDateTime.[[Calendar]]).
  Handle<BigInt> nanoseconds =
      Handle<BigInt>(zoned_date_time->nanoseconds(), isolate);
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate);
  return CreateTemporalZonedDateTime(isolate, nanoseconds, time_zone, calendar);
}
// #sec-temporal.zoneddatetime.prototype.withcalendar
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::WithCalendar(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Handle<Object> calendar_like) {
  const char* method = "Temporal.ZonedDateTime.prototype.withCalendar";
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let calendar be ? ToTemporalCalendar(calendarLike).
  Handle<JSReceiver> calendar;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, calendar,
                             ToTemporalCalendar(isolate, calendar_like, method),
                             JSTemporalZonedDateTime);

  // 4. Return ? CreateTemporalZonedDateTime(zonedDateTime.[[Nanoseconds]],
  // zonedDateTime.[[TimeZone]], calendar).
  Handle<BigInt> nanoseconds =
      Handle<BigInt>(zoned_date_time->nanoseconds(), isolate);
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  return CreateTemporalZonedDateTime(isolate, nanoseconds, time_zone, calendar);
}

namespace {
// #sec-temporal.zoneddatetime.prototype.add
// #sec-temporal.zoneddatetime.prototype.subtract
MaybeHandle<JSTemporalZonedDateTime> AddOrSubtract(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Handle<Object> temporal_duration_like, Handle<Object> options_obj,
    int factor, const char* method) {
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let duration be ? ToLimitedTemporalDuration(temporalDurationLike, « »).
  Maybe<DurationRecord> maybe_duration = ToLimitedTemporalDuration(
      isolate, temporal_duration_like, std::set<Unit>({}), method);
  MAYBE_RETURN(maybe_duration, Handle<JSTemporalZonedDateTime>());
  DurationRecord duration = maybe_duration.FromJust();

  // 4. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalZonedDateTime);

  // 5. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  // 6. Let calendar be zonedDateTime.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate);
  // 7. Let epochNanoseconds be ?
  // AddZonedDateTime(zonedDateTime.[[Nanoseconds]], timeZone, calendar,
  // −duration.[[Years]], −duration.[[Months]], −duration.[[Weeks]],
  // −duration.[[Days]], −duration.[[Hours]], −duration.[[Minutes]],
  // −duration.[[Seconds]], −duration.[[Milliseconds]],
  // −duration.[[Microseconds]], −duration.[[Nanoseconds]], options).
  Handle<BigInt> nanoseconds =
      Handle<BigInt>(zoned_date_time->nanoseconds(), isolate);
  duration.years *= factor;
  duration.months *= factor;
  duration.weeks *= factor;
  duration.days *= factor;
  duration.hours *= factor;
  duration.minutes *= factor;
  duration.seconds *= factor;
  duration.milliseconds *= factor;
  duration.microseconds *= factor;
  duration.nanoseconds *= factor;
  Handle<BigInt> epoch_nanoseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, epoch_nanoseconds,
                             AddZonedDateTime(isolate, nanoseconds, time_zone,
                                              calendar, duration, options),
                             JSTemporalZonedDateTime);

  // 8. Return ? CreateTemporalZonedDateTime(epochNanoseconds, timeZone,
  // calendar).
  return CreateTemporalZonedDateTime(isolate, epoch_nanoseconds, time_zone,
                                     calendar);
}
}  // namespace

// #sec-temporal.zoneddatetime.prototype.add
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::Add(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Handle<Object> temporal_duration_like, Handle<Object> options) {
  return AddOrSubtract(isolate, zoned_date_time, temporal_duration_like,
                       options, 1, "Temporal.ZonedDateTime.prototype.add");
}
// #sec-temporal.zoneddatetime.prototype.subtract
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::Subtract(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Handle<Object> temporal_duration_like, Handle<Object> options) {
  return AddOrSubtract(isolate, zoned_date_time, temporal_duration_like,
                       options, -1,
                       "Temporal.ZonedDateTime.prototype.subtract");
}

namespace {
// #sec-temporal.zoneddatetime.prototype.until
// #sec-temporal.zoneddatetime.prototype.since
MaybeHandle<JSTemporalDuration> UntilOrSince(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Handle<Object> other_obj, Handle<Object> options_obj, int32_t sign,
    const char* method) {
  Factory* factory = isolate->factory();
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Set other to ? ToTemporalZonedDateTime(other).
  Handle<JSTemporalZonedDateTime> other;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, other, ToTemporalZonedDateTime(isolate, other_obj, method),
      JSTemporalDuration);
  // 4. If ? CalendarEquals(zonedDateTime.[[Calendar]], other.[[Calendar]]) is
  // false, then
  Handle<Oddball> eq;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, eq,
      CalendarEquals(isolate,
                     Handle<JSReceiver>(zoned_date_time->calendar(), isolate),
                     Handle<JSReceiver>(other->calendar(), isolate)),
      JSTemporalDuration);
  if (eq->IsFalse()) {
    // a. Throw a RangeError exception.
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalDuration);
  }

  // 5. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalDuration);

  // 6. Let smallestUnit be ? ToSmallestTemporalUnit(options, « »,
  // "nanosecond").
  Maybe<Unit> maybe_smallest_unit = ToSmallestTemporalUnit(
      isolate, options, std::set<Unit>({}), Unit::kNanosecond, method);
  MAYBE_RETURN(maybe_smallest_unit, Handle<JSTemporalDuration>());
  Unit smallest_unit = maybe_smallest_unit.FromJust();

  // 7. Let defaultLargestUnit be ! LargerOfTwoTemporalUnits("hour",
  // smallestUnit).
  Unit default_largest_unit =
      LargerOfTwoTemporalUnits(isolate, Unit::kHour, smallest_unit);

  // 8. Let largestUnit be ? ToLargestTemporalUnit(options, « », "auto",
  // defaultLargestUnit).
  //
  Maybe<Unit> maybe_largest_unit =
      ToLargestTemporalUnit(isolate, options, std::set<Unit>({}), Unit::kAuto,
                            default_largest_unit, method);
  MAYBE_RETURN(maybe_largest_unit, Handle<JSTemporalDuration>());
  Unit largest_unit = maybe_largest_unit.FromJust();

  // 9. Perform ? ValidateTemporalUnitRange(largestUnit, smallestUnit).
  Maybe<bool> maybe_valid =
      ValidateTemporalUnitRange(isolate, largest_unit, smallest_unit, method);
  MAYBE_RETURN(maybe_valid, Handle<JSTemporalDuration>());
  CHECK(maybe_valid.FromJust());

  // 10. Let roundingMode be ? ToTemporalRoundingMode(options, "trunc").
  Maybe<RoundingMode> maybe_rounding_mode =
      ToTemporalRoundingMode(isolate, options, RoundingMode::kTrunc, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<JSTemporalDuration>());
  RoundingMode rounding_mode = maybe_rounding_mode.FromJust();

  // 11. Set roundingMode to ! NegateTemporalRoundingMode(roundingMode).
  if (sign == -1) {
    rounding_mode = NegateTemporalRoundingMode(isolate, rounding_mode);
  }

  // 12. Let maximum be !
  // MaximumTemporalDurationRoundingIncrement(smallestUnit).
  double maximum;
  Maybe<bool> maybe_maximum = MaximumTemporalDurationRoundingIncrement(
      isolate, smallest_unit, &maximum);
  MAYBE_RETURN(maybe_maximum, Handle<JSTemporalDuration>());
  bool maximum_is_defined = maybe_maximum.FromJust();

  // 13. Let roundingIncrement be ? ToTemporalRoundingIncrement(options,
  // maximum, false).
  Maybe<double> maybe_rounding_increment = ToTemporalRoundingIncrement(
      isolate, options, maximum, maximum_is_defined, false, method);
  MAYBE_RETURN(maybe_rounding_increment, Handle<JSTemporalDuration>());
  double rounding_increment = maybe_rounding_increment.FromJust();

  // 14. If largestUnit is not one of "year", "month", "week", or "day", then
  if (largest_unit == Unit::kYear || largest_unit == Unit::kMonth ||
      largest_unit == Unit::kWeek || largest_unit == Unit::kDay) {
    // a. Let differenceNs be ! DifferenceInstant(zonedDateTime.[[Nanoseconds]],
    // other.[[Nanoseconds]], roundingIncrement, smallestUnit, roundingMode).
    Handle<BigInt> difference_ns;
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, difference_ns,
        DifferenceInstant(
            isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate),
            Handle<BigInt>(other->nanoseconds(), isolate), rounding_increment,
            smallest_unit, rounding_mode),
        JSTemporalDuration);

    // b. Let balanceResult be ! BalanceDuration(0, 0, 0, 0, 0, 0, differenceNs,
    // largestUnit).
    DurationRecord balance_result;
    balance_result.days = balance_result.hours = balance_result.minutes =
        balance_result.seconds = balance_result.milliseconds =
            balance_result.microseconds = 0;
    balance_result.nanoseconds = difference_ns->AsInt64();
    Maybe<bool> maybe_balance = BalanceDuration(
        isolate, &balance_result.days, &balance_result.hours,
        &balance_result.minutes, &balance_result.seconds,
        &balance_result.milliseconds, &balance_result.microseconds,
        &balance_result.nanoseconds, largest_unit);
    MAYBE_RETURN(maybe_balance, Handle<JSTemporalDuration>());
    CHECK(maybe_balance.FromJust());

    // c. Return ? CreateTemporalDuration(0, 0, 0, 0, −balanceResult.[[Hours]],
    // −balanceResult.[[Minutes]], −balanceResult.[[Seconds]],
    // −balanceResult.[[Milliseconds]], −balanceResult.[[Microseconds]],
    // −balanceResult.[[Nanoseconds]]).
    return CreateTemporalDuration(
        isolate, 0, 0, 0, 0, sign * balance_result.hours,
        sign * balance_result.minutes, sign * balance_result.seconds,
        sign * balance_result.milliseconds, sign * balance_result.microseconds,
        sign * balance_result.nanoseconds);
  }
  // 15. If ? TimeZoneEquals(zonedDateTime.[[TimeZone]], other.[[TimeZone]]) is
  // false, then
  Maybe<bool> maybe_time_zone_equals = JSTemporalTimeZone::TimeZoneEquals(
      isolate, Handle<JSReceiver>(zoned_date_time->time_zone(), isolate),
      Handle<JSReceiver>(other->time_zone(), isolate));
  MAYBE_RETURN(maybe_time_zone_equals, Handle<JSTemporalDuration>());
  if (!maybe_time_zone_equals.FromJust()) {
    // a. Throw a RangeError exception.
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalDuration);
  }

  // 16. Let difference be ?
  // DifferenceZonedDateTime(zonedDateTime.[[Nanoseconds]],
  // other.[[Nanoseconds]], zonedDateTime.[[TimeZone]],
  // zonedDateTime.[[Calendar]], largestUnit).
  Maybe<DurationRecord> maybe_difference = DifferenceZonedDateTime(
      isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate),
      Handle<BigInt>(other->nanoseconds(), isolate),
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate),
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate), largest_unit,
      factory->undefined_value());
  MAYBE_RETURN(maybe_difference, Handle<JSTemporalDuration>());
  DurationRecord difference = maybe_difference.FromJust();

  // 17. Let roundResult be ? RoundDuration(difference.[[Years]],
  // difference.[[Months]], difference.[[Weeks]], difference.[[Days]],
  // difference.[[Hours]], difference.[[Minutes]], difference.[[Seconds]],
  // difference.[[Milliseconds]], difference.[[Microseconds]],
  // difference.[[Nanoseconds]], roundingIncrement, smallestUnit, roundingMode,
  // zonedDateTime).
  int64_t remainder;
  Maybe<DurationRecord> maybe_round_result =
      RoundDuration(isolate, difference, rounding_increment, smallest_unit,
                    rounding_mode, &remainder, method);
  MAYBE_RETURN(maybe_round_result, Handle<JSTemporalDuration>());
  DurationRecord round_result = maybe_round_result.FromJust();

  // 18. Let result be ? AdjustRoundedDurationDays(roundResult.[[Years]],
  // roundResult.[[Months]], roundResult.[[Weeks]], roundResult.[[Days]],
  // roundResult.[[Hours]], roundResult.[[Minutes]], roundResult.[[Seconds]],
  // roundResult.[[Milliseconds]], roundResult.[[Microseconds]],
  // roundResult.[[Nanoseconds]], roundingIncrement, smallestUnit, roundingMode,
  // zonedDateTime).
  Maybe<DurationRecord> maybe_result =
      AdjustRoundedDurationDays(isolate, round_result, rounding_increment,
                                smallest_unit, rounding_mode, zoned_date_time);
  MAYBE_RETURN(maybe_result, Handle<JSTemporalDuration>());
  DurationRecord result = maybe_result.FromJust();

  // 19. Return ? CreateTemporalDuration(−result.[[Years]], −result.[[Months]],
  // −result.[[Weeks]], −result.[[Days]], −result.[[Hours]],
  // −result.[[Minutes]], −result.[[Seconds]], −result.[[Milliseconds]],
  // −result.[[Microseconds]], −result.[[Nanoseconds]]).
  return CreateTemporalDuration(
      isolate, sign * result.years, sign * result.months, sign * result.weeks,
      sign * result.days, sign * result.hours, sign * result.minutes,
      sign * result.seconds, sign * result.milliseconds,
      sign * result.microseconds, sign * result.nanoseconds);
}

}  // namespace

// #sec-temporal.zoneddatetime.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalZonedDateTime::Until(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Handle<Object> other_obj, Handle<Object> options_obj) {
  return UntilOrSince(isolate, zoned_date_time, other_obj, options_obj, 1,
                      "Temporal.ZonedDateTime.prototype.until");
}

// #sec-temporal.zoneddatetime.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalZonedDateTime::Since(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Handle<Object> other_obj, Handle<Object> options_obj) {
  return UntilOrSince(isolate, zoned_date_time, other_obj, options_obj, -1,
                      "Temporal.ZonedDateTime.prototype.since");
}

// #sec-temporal.zoneddatetime.prototype.round
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::Round(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Handle<Object> options_obj) {
  const char* method = "Temporal.ZonedDateTime.prototype.round";
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. If options is undefined, then
  if (options_obj->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate, NewTypeError(MessageTemplate::kInvalidArgument),
                    JSTemporalZonedDateTime);
  }

  // 4. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, options,
                             GetOptionsObject(isolate, options_obj, method),
                             JSTemporalZonedDateTime);

  // 5. Let smallestUnit be ? ToSmallestTemporalUnit(options, « "year", "month",
  // "week" », undefined).
  Maybe<Unit> maybe_smallest_unit = ToSmallestTemporalUnit(
      isolate, options,
      std::set<Unit>({Unit::kYear, Unit::kMonth, Unit::kWeek}),
      Unit::kNotPresent, method);
  MAYBE_RETURN(maybe_smallest_unit, Handle<JSTemporalZonedDateTime>());
  Unit smallest_unit = maybe_smallest_unit.FromJust();

  // 6. If smallestUnit is undefined, throw a RangeError exception.
  if (smallest_unit == Unit::kNotPresent) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalZonedDateTime);
  }

  // 7. Let roundingMode be ? ToTemporalRoundingMode(options, "halfExpand").
  Maybe<RoundingMode> maybe_rounding_mode = ToTemporalRoundingMode(
      isolate, options, RoundingMode::kHalfExpand, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<JSTemporalZonedDateTime>());
  RoundingMode rounding_mode = maybe_rounding_mode.FromJust();

  // 8. Let roundingIncrement be ? ToTemporalDateTimeRoundingIncrement(options,
  // smallestUnit).
  Maybe<double> maybe_rounding_increment = ToTemporalDateTimeRoundingIncrement(
      isolate, options, smallest_unit, method);
  MAYBE_RETURN(maybe_rounding_increment, Handle<JSTemporalZonedDateTime>());
  double rounding_increment = maybe_rounding_increment.FromJust();

  // 9. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);

  // 10. Let instant be ! CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      CreateTemporalInstant(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate)),
      JSTemporalZonedDateTime);

  // 11. Let calendar be zonedDateTime.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate);
  // 12. Let temporalDateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone,
  // instant, calendar).
  Handle<JSTemporalPlainDateTime> temporal_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temporal_date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, instant, calendar),
      JSTemporalZonedDateTime);

  // 13. Let isoCalendar be ! GetISO8601Calendar().
  Handle<JSReceiver> iso_calendar;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, iso_calendar,
                             JSTemporalCalendar::GetISO8601Calendar(isolate),
                             JSTemporalZonedDateTime);

  // 14. Let dtStart be ? CreateTemporalDateTime(temporalDateTime.[[ISOYear]],
  // temporalDateTime.[[ISOMonth]], temporalDateTime.[[ISODay]], 0, 0, 0, 0, 0,
  // 0, isoCalendar).
  Handle<JSTemporalPlainDateTime> dt_start;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, dt_start,
      CreateTemporalDateTime(isolate, temporal_date_time->iso_year(),
                             temporal_date_time->iso_month(),
                             temporal_date_time->iso_day(), 0, 0, 0, 0, 0, 0,
                             iso_calendar),
      JSTemporalZonedDateTime);

  // 15. Let instantStart be ? BuiltinTimeZoneGetInstantFor(timeZone, dtStart,
  // "compatible").
  Handle<JSTemporalInstant> instant_start;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant_start,
      BuiltinTimeZoneGetInstantFor(isolate, time_zone, dt_start,
                                   Disambiguation::kCompatible),
      JSTemporalZonedDateTime);

  // 16. Let startNs be instantStart.[[Nanoseconds]].
  Handle<BigInt> start_ns =
      Handle<BigInt>(instant_start->nanoseconds(), isolate);
  // 17. Let endNs be ? AddZonedDateTime(startNs, timeZone,
  // zonedDateTime.[[Calendar]], 0, 0, 0, 1, 0, 0, 0, 0, 0, 0).
  DurationRecord duration;
  duration.years = duration.months = duration.weeks = duration.hours =
      duration.minutes = duration.seconds = duration.milliseconds =
          duration.microseconds = duration.nanoseconds = 0;
  duration.days = 1;
  Handle<BigInt> end_ns;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, end_ns,
      AddZonedDateTime(isolate, start_ns, time_zone, calendar, duration),
      JSTemporalZonedDateTime);
  // 18. Let dayLengthNs be ℝ(endNs − startNs).
  Handle<BigInt> day_length_ns;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, day_length_ns,
                             BigInt::Subtract(isolate, end_ns, start_ns),
                             JSTemporalZonedDateTime);
  // 19. If dayLengthNs is 0, then
  if (!day_length_ns->ToBoolean()) {
    // a. Throw a RangeError exception.
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalZonedDateTime);
  }
  // 20. Let roundResult be ! RoundISODateTime(temporalDateTime.[[ISOYear]],
  // temporalDateTime.[[ISOMonth]], temporalDateTime.[[ISODay]],
  // temporalDateTime.[[ISOHour]], temporalDateTime.[[ISOMinute]],
  // temporalDateTime.[[ISOSecond]], temporalDateTime.[[ISOMillisecond]],
  // temporalDateTime.[[ISOMicrosecond]], temporalDateTime.[[ISONanosecond]],
  // roundingIncrement, smallestUnit, roundingMode, dayLengthNs).
  DateTimeRecordCommon round_result = RoundISODateTime(
      isolate, temporal_date_time->iso_year(), temporal_date_time->iso_month(),
      temporal_date_time->iso_day(), temporal_date_time->iso_hour(),
      temporal_date_time->iso_minute(), temporal_date_time->iso_second(),
      temporal_date_time->iso_millisecond(),
      temporal_date_time->iso_microsecond(),
      temporal_date_time->iso_nanosecond(), rounding_increment, smallest_unit,
      rounding_mode, day_length_ns->AsInt64());

  // 21. Let offsetNanoseconds be ? GetOffsetNanosecondsFor(timeZone, instant).
  Maybe<int64_t> maybe_offset_nanoseconds =
      GetOffsetNanosecondsFor(isolate, time_zone, instant);
  MAYBE_RETURN(maybe_offset_nanoseconds, Handle<JSTemporalZonedDateTime>());
  int64_t offset_nanoseconds = maybe_offset_nanoseconds.FromJust();

  // 22. Let epochNanoseconds be ?
  // InterpretISODateTimeOffset(roundResult.[[Year]], roundResult.[[Month]],
  // roundResult.[[Day]], roundResult.[[Hour]], roundResult.[[Minute]],
  // roundResult.[[Second]], roundResult.[[Millisecond]],
  // roundResult.[[Microsecond]], roundResult.[[Nanosecond]], offsetNanoseconds,
  // timeZone, "compatible", "prefer").
  Handle<BigInt> epoch_nanoseconds;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, epoch_nanoseconds,
      InterpretISODateTimeOffset(
          isolate, round_result.year, round_result.month, round_result.day,
          round_result.hour, round_result.minute, round_result.second,
          round_result.millisecond, round_result.microsecond,
          round_result.nanosecond, offset_nanoseconds, false, time_zone,
          Disambiguation::kCompatible, Offset::kPrefer, method),
      JSTemporalZonedDateTime);

  // 23. Return ? CreateTemporalZonedDateTime(epochNanoseconds, timeZone,
  // calendar).
  return CreateTemporalZonedDateTime(isolate, epoch_nanoseconds, time_zone,
                                     calendar);
}

// #sec-temporal.zoneddatetime.prototype.equals
MaybeHandle<Oddball> JSTemporalZonedDateTime::Equals(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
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
  Maybe<bool> maybe_nanoseconds_equals = BigInt::Equals(
      isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate),
      Handle<BigInt>(other->nanoseconds(), isolate));
  MAYBE_RETURN(maybe_nanoseconds_equals, Handle<Oddball>());
  if (!maybe_nanoseconds_equals.FromJust()) {
    return factory->false_value();
  }
  // 5. If ? TimeZoneEquals(zonedDateTime.[[TimeZone]], other.[[TimeZone]]) is
  // false, return false.
  Maybe<bool> maybe_time_zone_equals = JSTemporalTimeZone::TimeZoneEquals(
      isolate, Handle<JSReceiver>(zoned_date_time->time_zone(), isolate),
      Handle<JSReceiver>(other->time_zone(), isolate));
  MAYBE_RETURN(maybe_time_zone_equals, Handle<Oddball>());
  if (!maybe_time_zone_equals.FromJust()) {
    return factory->false_value();
  }
  // 6. Return ? CalendarEquals(zonedDateTime.[[Calendar]], other.[[Calendar]]).
  return CalendarEquals(
      isolate, Handle<JSReceiver>(zoned_date_time->calendar(), isolate),
      Handle<JSReceiver>(other->calendar(), isolate));
}
// #sec-temporal.zoneddatetime.prototype.startofday
MaybeHandle<JSTemporalZonedDateTime> JSTemporalZonedDateTime::StartOfDay(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time) {
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  // 4. Let calendar be zonedDateTime.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate);
  // 5. Let instant be ! CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      CreateTemporalInstant(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate)),
      JSTemporalZonedDateTime);
  // 6. Let temporalDateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone,
  // instant, calendar).
  Handle<JSTemporalPlainDateTime> temporal_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temporal_date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, instant, calendar),
      JSTemporalZonedDateTime);
  // 7. Let startDateTime be ?
  // CreateTemporalDateTime(temporalDateTime.[[ISOYear]],
  // temporalDateTime.[[ISOMonth]], temporalDateTime.[[ISODay]], 0, 0, 0, 0, 0,
  // 0, calendar).
  Handle<JSTemporalPlainDateTime> start_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, start_date_time,
      CreateTemporalDateTime(isolate, temporal_date_time->iso_year(),
                             temporal_date_time->iso_month(),
                             temporal_date_time->iso_day(), 0, 0, 0, 0, 0, 0,
                             calendar),
      JSTemporalZonedDateTime);
  // 8. Let startInstant be ? BuiltinTimeZoneGetInstantFor(timeZone,
  // startDateTime, "compatible").
  Handle<JSTemporalInstant> start_instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, start_instant,
      BuiltinTimeZoneGetInstantFor(isolate, time_zone, start_date_time,
                                   Disambiguation::kCompatible),
      JSTemporalZonedDateTime);
  // 9. Return ? CreateTemporalZonedDateTime(startInstant.[[Nanoseconds]],
  // timeZone, calendar).
  return CreateTemporalZonedDateTime(
      isolate, Handle<BigInt>(start_instant->nanoseconds(), isolate), time_zone,
      calendar);
}

// #sec-temporal.zoneddatetime.prototype.toinstant
MaybeHandle<JSTemporalInstant> JSTemporalZonedDateTime::ToInstant(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time) {
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Return ! CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  return CreateTemporalInstant(
      isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate));
}
// #sec-temporal.zoneddatetime.prototype.toplaindate
MaybeHandle<JSTemporalPlainDate> JSTemporalZonedDateTime::ToPlainDate(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time) {
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  // 4. Let instant be ! CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      CreateTemporalInstant(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate)),
      JSTemporalPlainDate);
  // 5. Let calendar be zonedDateTime.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate);
  // 6. Let temporalDateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone,
  // instant, calendar).
  Handle<JSTemporalPlainDateTime> temporal_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temporal_date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, instant, calendar),
      JSTemporalPlainDate);
  // 7. Return ? CreateTemporalDate(temporalDateTime.[[ISOYear]],
  // temporalDateTime.[[ISOMonth]], temporalDateTime.[[ISODay]], calendar).
  return CreateTemporalDate(isolate, temporal_date_time->iso_year(),
                            temporal_date_time->iso_month(),
                            temporal_date_time->iso_day(), calendar);
}
// #sec-temporal.zoneddatetime.prototype.toplaintime
MaybeHandle<JSTemporalPlainTime> JSTemporalZonedDateTime::ToPlainTime(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time) {
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  // 4. Let instant be ! CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      CreateTemporalInstant(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate)),
      JSTemporalPlainTime);
  // 5. Let calendar be zonedDateTime.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate);
  // 6. Let temporalDateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone,
  // instant, calendar).
  Handle<JSTemporalPlainDateTime> temporal_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temporal_date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, instant, calendar),
      JSTemporalPlainTime);
  // 7. Return ?  CreateTemporalTime(temporalDateTime.[[ISOHour]],
  // temporalDateTime.[[ISOMinute]], temporalDateTime.[[ISOSecond]],
  // temporalDateTime.[[ISOMillisecond]], temporalDateTime.[[ISOMicrosecond]],
  // temporalDateTime.[[ISONanosecond]]).
  return CreateTemporalTime(
      isolate, temporal_date_time->iso_hour(), temporal_date_time->iso_minute(),
      temporal_date_time->iso_second(), temporal_date_time->iso_millisecond(),
      temporal_date_time->iso_microsecond(),
      temporal_date_time->iso_nanosecond());
}
// #sec-temporal.zoneddatetime.prototype.toplaindatetime
MaybeHandle<JSTemporalPlainDateTime> JSTemporalZonedDateTime::ToPlainDateTime(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time) {
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  // 4. Let instant be ! CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      CreateTemporalInstant(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate)),
      JSTemporalPlainDateTime);
  // 5. Let calendar be zonedDateTime.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate);
  // 6. Return ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone, instant,
  // calendar).
  return BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, instant,
                                            calendar);
}
// #sec-temporal.zoneddatetime.prototype.toplainyearmonth
MaybeHandle<JSTemporalPlainYearMonth> JSTemporalZonedDateTime::ToPlainYearMonth(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time) {
  Factory* factory = isolate->factory();
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  // 4. Let instant be ! CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      CreateTemporalInstant(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate)),
      JSTemporalPlainYearMonth);
  // 5. Let calendar be zonedDateTime.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate);
  // 6. Let temporalDateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone,
  // instant, calendar).
  Handle<JSTemporalPlainDateTime> temporal_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temporal_date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, instant, calendar),
      JSTemporalPlainYearMonth);
  // 7. Let fieldNames be ? CalendarFields(calendar, « "monthCode", "year" »).
  Handle<FixedArray> field_names = factory->NewFixedArray(2);
  field_names->set(0, *(factory->monthCode_string()));
  field_names->set(1, *(factory->year_string()));
  ASSIGN_RETURN_ON_EXCEPTION(isolate, field_names,
                             CalendarFields(isolate, calendar, field_names),
                             JSTemporalPlainYearMonth);
  // 8. Let fields be ? PrepareTemporalFields(temporalDateTime, fieldNames, «»).
  Handle<JSReceiver> fields;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, fields,
                             PrepareTemporalFields(isolate, temporal_date_time,
                                                   field_names, false, false),
                             JSTemporalPlainYearMonth);
  // 9. Return ? YearMonthFromFields(calendar, fields).
  return YearMonthFromFields(isolate, calendar, fields,
                             factory->undefined_value());
}
// #sec-temporal.zoneddatetime.prototype.toplainmonthday
MaybeHandle<JSTemporalPlainMonthDay> JSTemporalZonedDateTime::ToPlainMonthDay(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time) {
  Factory* factory = isolate->factory();
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  // 4. Let instant be ! CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      CreateTemporalInstant(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate)),
      JSTemporalPlainMonthDay);
  // 5. Let calendar be zonedDateTime.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate);
  // 6. Let temporalDateTime be ? BuiltinTimeZoneGetPlainDateTimeFor(timeZone,
  // instant, calendar).
  Handle<JSTemporalPlainDateTime> temporal_date_time;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, temporal_date_time,
      BuiltinTimeZoneGetPlainDateTimeFor(isolate, time_zone, instant, calendar),
      JSTemporalPlainMonthDay);
  // 7. Let fieldNames be ? CalendarFields(calendar, « "day", "monthCode" »).
  Handle<FixedArray> field_names = factory->NewFixedArray(2);
  field_names->set(0, *(factory->day_string()));
  field_names->set(1, *(factory->monthCode_string()));
  ASSIGN_RETURN_ON_EXCEPTION(isolate, field_names,
                             CalendarFields(isolate, calendar, field_names),
                             JSTemporalPlainMonthDay);
  // 8. Let fields be ? PrepareTemporalFields(temporalDateTime, fieldNames, «»).
  Handle<JSReceiver> fields;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, fields,
                             PrepareTemporalFields(isolate, temporal_date_time,
                                                   field_names, false, false),
                             JSTemporalPlainMonthDay);
  // 9. Return ? MonthDayFromFields(calendar, fields).
  return MonthDayFromFields(isolate, calendar, fields,
                            factory->undefined_value());
}

// #sec-temporal.zoneddatetime.prototype.getisofields
MaybeHandle<JSReceiver> JSTemporalZonedDateTime::GetISOFields(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time) {
  Factory* factory = isolate->factory();
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Let fields be ! OrdinaryObjectCreate(%Object.prototype%).
  Handle<JSObject> fields =
      isolate->factory()->NewJSObject(isolate->object_function());
  // 4. Let timeZone be zonedDateTime.[[TimeZone]].
  Handle<JSReceiver> time_zone =
      Handle<JSReceiver>(zoned_date_time->time_zone(), isolate);
  // 5. Let instant be ? CreateTemporalInstant(zonedDateTime.[[Nanoseconds]]).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant,
      CreateTemporalInstant(
          isolate, Handle<BigInt>(zoned_date_time->nanoseconds(), isolate)),
      JSReceiver);

  // 6. Let calendar be zonedDateTime.[[Calendar]].
  Handle<JSReceiver> calendar =
      Handle<JSReceiver>(zoned_date_time->calendar(), isolate);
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
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Handle<Object> options_obj) {
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  const char* method = "Temporal.ZonedDateTime.prototype.toString";
  // 3. Set options to ? GetOptionsObject(options).
  Handle<JSReceiver> options;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, options, GetOptionsObject(isolate, options_obj, method), String);
  // 4. Let precision be ? ToSecondsStringPrecision(options).
  Precision precision;
  double increment;
  Unit unit;
  Maybe<bool> maybe_precision = ToSecondsStringPrecision(
      isolate, options, &precision, &increment, &unit, method);
  MAYBE_RETURN(maybe_precision, Handle<String>());
  CHECK(maybe_precision.FromJust());

  // 5. Let roundingMode be ? ToTemporalRoundingMode(options, "trunc").
  Maybe<RoundingMode> maybe_rounding_mode =
      ToTemporalRoundingMode(isolate, options, RoundingMode::kTrunc, method);
  MAYBE_RETURN(maybe_rounding_mode, Handle<String>());
  RoundingMode rounding_mode = maybe_rounding_mode.FromJust();

  // 6. Let showCalendar be ? ToShowCalendarOption(options).
  Maybe<ShowCalendar> maybe_show_calendar =
      ToShowCalendarOption(isolate, options, method);
  MAYBE_RETURN(maybe_show_calendar, Handle<String>());
  ShowCalendar show_calendar = maybe_show_calendar.FromJust();

  // 7. Let showTimeZone be ? ToShowTimeZoneNameOption(options).
  Maybe<ShowTimeZone> maybe_show_time_zone =
      ToShowTimeZoneNameOption(isolate, options, method);
  MAYBE_RETURN(maybe_show_time_zone, Handle<String>());
  ShowTimeZone show_time_zone = maybe_show_time_zone.FromJust();
  // 8. Let showOffset be ? ToShowOffsetOption(options).
  Maybe<ShowOffset> maybe_show_offset =
      ToShowOffsetOption(isolate, options, method);
  MAYBE_RETURN(maybe_show_offset, Handle<String>());
  ShowOffset show_offset = maybe_show_offset.FromJust();
  // 9. Return ? TemporalZonedDateTimeToString(zonedDateTime,
  // precision.[[Precision]], showCalendar, showTimeZone, showOffset,
  // precision.[[Increment]], precision.[[Unit]], roundingMode).
  return TemporalZonedDateTimeToString(
      isolate, zoned_date_time, precision, show_calendar, show_time_zone,
      show_offset, increment, unit, rounding_mode);
}

// #sec-temporal.zoneddatetime.prototype.tolocalestring
MaybeHandle<String> JSTemporalZonedDateTime::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time,
    Handle<Object> locales, Handle<Object> options) {
  return ToJSON(isolate, zoned_date_time);
}

// #sec-temporal.zoneddatetime.prototype.tojson
MaybeHandle<String> JSTemporalZonedDateTime::ToJSON(
    Isolate* isolate, Handle<JSTemporalZonedDateTime> zoned_date_time) {
  // 1. Let zonedDateTime be the this value.
  // 2. Perform ? RequireInternalSlot(zonedDateTime,
  // [[InitializedTemporalZonedDateTime]]).
  // 3. Return ? TemporalZonedDateTimeToString(zonedDateTime, "auto", "auto",
  // "auto", "auto").
  return TemporalZonedDateTimeToString(isolate, zoned_date_time,
                                       Precision::kAuto, ShowCalendar::kAuto,
                                       ShowTimeZone::kAuto, ShowOffset::kAuto);
}

}  // namespace internal
}  // namespace v8
