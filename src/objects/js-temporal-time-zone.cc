// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-time-zone.h"

#include "src/date/date.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-date-time-format.h"
#include "src/objects/js-temporal-create-object.h"
#include "src/objects/js-temporal-instant-inl.h"
#include "src/objects/js-temporal-time-zone-inl.h"
#include "src/objects/js-temporal-to-object.h"
#include "src/objects/js-temporal.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

using temporal::DateTimeRecordCommon;
using temporal::converter::ToTemporalInstant;
using temporal::converter::ToTemporalTimeZone;
using temporal::creator::CreateTemporalDateTime;
using temporal::creator::CreateTemporalTimeZone;
using temporal::creator::SystemTimeZone;

namespace {

bool IsValidTimeZoneNumericUTCOffsetString(Isolate* isolate,
                                           Handle<String> identifier) {
  // TODO(ftang)
  return false;
}

}  // namespace

// #sec-temporal.now.timezone
MaybeHandle<JSTemporalTimeZone> JSTemporalTimeZone::Now(Isolate* isolate) {
  return SystemTimeZone(isolate);
}

// #sec-temporal.timezone
MaybeHandle<JSTemporalTimeZone> JSTemporalTimeZone::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> identifier_obj) {
  // 1. If NewTarget is undefined, then
  if (new_target->IsUndefined(isolate)) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate,
                    NewTypeError(MessageTemplate::kConstructorNotFunction,
                                 isolate->factory()->NewStringFromAsciiChecked(
                                     "Temporal.TimeZone")),
                    JSTemporalTimeZone);
  }
  // 2. Set identifier to ? ToString(identifier).
  Handle<String> identifier;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, identifier,
                             Object::ToString(isolate, identifier_obj),
                             JSTemporalTimeZone);
  Handle<String> canonical;
  // 3. If identifier satisfies the syntax of a TimeZoneNumericUTCOffset
  // (see 13.33), then
  if (IsValidTimeZoneNumericUTCOffsetString(isolate, identifier)) {
    // a. Let offsetNanoseconds be ? ParseTimeZoneOffsetString(identifier).

    // b. Let canonical be ! FormatTimeZoneOffsetString(offsetNanoseconds).

    // TODO(ftang)
    TEMPORAL_UNIMPLEMENTED(JSTemporalTimeZone)
  } else {
    // 4. Else,
    // a. If ! IsValidTimeZoneName(identifier) is false, then
    if (!IsValidTimeZoneName(isolate, identifier)) {
      // i. Throw a RangeError exception.
      THROW_NEW_ERROR(
          isolate, NewRangeError(MessageTemplate::kInvalidTimeZone, identifier),
          JSTemporalTimeZone);
    }
    // b. Let canonical be ! CanonicalizeTimeZoneName(identifier).
    ASSIGN_RETURN_ON_EXCEPTION(isolate, canonical,
                               CanonicalizeTimeZoneName(isolate, identifier),
                               JSTemporalTimeZone);
  }
  // 5. Return ? CreateTemporalTimeZone(canonical, NewTarget).
  return CreateTemporalTimeZone(isolate, target, new_target, canonical);
}

// #sec-temporal.timezone.from
MaybeHandle<JSReceiver> JSTemporalTimeZone::From(Isolate* isolate,
                                                 Handle<Object> item) {
  return ToTemporalTimeZone(isolate, item, "Temporal.TimeZone.from");
}

namespace {

MaybeHandle<Smi> GetIANATimeZoneOffsetNanoseconds(Isolate* isolate,
                                                  Handle<BigInt> nanoseconds,
                                                  int32_t time_zone_index) {
  CHECK_EQ(time_zone_index, 0);
  return Handle<Smi>(0);
}

}  // namespace

// #sec-temporal.timezone.prototype.getoffsetnanosecondsfor
MaybeHandle<Smi> JSTemporalTimeZone::GetOffsetNanosecondsFor(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    Handle<Object> instant_obj) {
  const char* method = "Temporal.TimeZone.prototype.getOffsetNanosecondsFor";
  // 1. Let timeZone be the this value.
  // 2. Perform ? RequireInternalSlot(timeZone,
  // [[InitializedTemporalTimeZone]]).
  // 3. Set instant to ? ToTemporalInstant(instant).
  Handle<JSTemporalInstant> instant;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, instant, ToTemporalInstant(isolate, instant_obj, method), Smi);
  // 4. If timeZone.[[OffsetNanoseconds]] is not undefined, return
  // timeZone.[[OffsetNanoseconds]].
  if (time_zone->is_offset()) {
    return Handle<Smi>(
        Smi::FromInt(time_zone->offset_milliseconds_or_time_zone_index() *
                     1000000),
        isolate);
  }
  // 5. Return ! GetIANATimeZoneOffsetNanoseconds(instant.[[Nanoseconds]],
  // timeZone.[[Identifier]]).
  return GetIANATimeZoneOffsetNanoseconds(
      isolate, Handle<BigInt>(instant->nanoseconds(), isolate),
      time_zone->offset_milliseconds_or_time_zone_index());
}

// #sec-temporal.timezone.prototype.getoffsetstringfor
MaybeHandle<String> JSTemporalTimeZone::GetOffsetStringFor(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    Handle<Object> instance){TEMPORAL_UNIMPLEMENTED(String)}

// #sec-temporal.timezone.prototype.getplaindatetimefor
MaybeHandle<JSTemporalPlainDateTime> JSTemporalTimeZone::GetPlainDateTimeFor(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    Handle<Object> instance, Handle<Object> calendar_like){
    TEMPORAL_UNIMPLEMENTED(JSTemporalPlainDateTime)}

// #sec-temporal.timezone.prototype.getinstantfor
MaybeHandle<JSTemporalInstant> JSTemporalTimeZone::GetInstantFor(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    Handle<Object> dateTime,
    Handle<Object> options){TEMPORAL_UNIMPLEMENTED(JSTemporalInstant)}

// #sec-temporal.timezone.prototype.getpossibleinstantsfor
MaybeHandle<JSArray> JSTemporalTimeZone::GetPossibleInstantsFor(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    Handle<Object> date_time){TEMPORAL_UNIMPLEMENTED(JSArray)}

// #sec-temporal.timezone.prototype.getnexttransition
MaybeHandle<JSTemporalInstant> JSTemporalTimeZone::GetNextTransition(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    Handle<Object> starting_point){TEMPORAL_UNIMPLEMENTED(JSTemporalInstant)}

// #sec-temporal.timezone.prototype.getprevioustransition
MaybeHandle<JSTemporalInstant> JSTemporalTimeZone::GetPreviousTransition(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    Handle<Object> starting_point){TEMPORAL_UNIMPLEMENTED(JSTemporalInstant)}

// #sec-temporal.timezone.prototype.tostring
Handle<Object> JSTemporalTimeZone::ToString(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    const char* method) {
  if (time_zone->is_offset()) {
    TEMPORAL_UNIMPLEMENTED(Object)
  } else {
    CHECK_EQ(time_zone->offset_milliseconds_or_time_zone_index(), 0);
    return isolate->factory()->UTC_string();
  }
}

//#ifdef V8_INTL_SUPPORT
// #sec-isvalidtimezonename
bool JSTemporalTimeZone::IsValidTimeZoneName(Isolate* isolate,
                                             Handle<String> time_zone) {
  // 1. Assert: Type(timeZone) is String.
  // 2. Let tzText be ! StringToCodePoints(timeZone).
  // 3. Let tzUpperText be the result of toUppercase(tzText), according to the
  // Unicode Default Case Conversion algorithm.
  // 4. Let tzUpper be ! CodePointsToString(tzUpperText).
  // 5. If tzUpper and "UTC" are the same sequence of code points, return true.
  // 6. Return false.
  if (time_zone->length() != 3) return false;
  std::unique_ptr<char[]> p = time_zone->ToCString();
  return (p[0] == u'U' || p[0] == u'u') && (p[1] == u'T' || p[1] == u't') &&
         (p[2] == u'C' || p[2] == u'c');
}

// #sec-canonicalizetimezonename
MaybeHandle<String> JSTemporalTimeZone::CanonicalizeTimeZoneName(
    Isolate* isolate, Handle<String> identifier) {
  return isolate->factory()->UTC_string();
}
//#endif // V8_INTL_SUPPORT

// #sec-temporal-timezoneequals
Maybe<bool> JSTemporalTimeZone::TimeZoneEquals(Isolate* isolate,
                                               Handle<Object> one,
                                               Handle<Object> two) {
  // 1. If one and two are the same Object value, return true.
  Maybe<bool> maybe_obj_equals = Object::Equals(isolate, one, two);
  MAYBE_RETURN(maybe_obj_equals, Nothing<bool>());
  if (maybe_obj_equals.FromJust()) {
    return Just(true);
  }
  // 2. Let timeZoneOne be ? ToString(one).
  Handle<String> time_zone_one;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, time_zone_one, Object::ToString(isolate, one), Nothing<bool>());
  // 3. Let timeZoneTwo be ? ToString(two).
  Handle<String> time_zone_two;
  ASSIGN_RETURN_ON_EXCEPTION_VALUE(
      isolate, time_zone_two, Object::ToString(isolate, two), Nothing<bool>());
  // 4. If timeZoneOne is timeZoneTwo, return true.
  if (String::Equals(isolate, time_zone_one, time_zone_two)) {
    return Just(true);
  }
  // 5. Return false.
  return Just(false);
}

}  // namespace internal
}  // namespace v8
