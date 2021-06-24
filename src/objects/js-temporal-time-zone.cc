// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-time-zone.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-date-time-format.h"
#include "src/objects/js-temporal-time-zone-inl.h"
#include "src/objects/objects-inl.h"
#include "unicode/timezone.h"

namespace v8 {
namespace internal {

// #sec-temporal.now.timezone
MaybeHandle<JSTemporalTimeZone> JSTemporalTimeZone::Now(Isolate* isolate) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalTimeZone> res;
  return res;
}

// #sec-temporal-createtemporaltimezone
MaybeHandle<JSTemporalTimeZone> JSTemporalTimeZone::CreateTemporalTimeZone(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<String> identifier) {
  Handle<JSReceiver> new_target_receiver = Handle<JSReceiver>::cast(new_target);
  Handle<Map> map;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, map,
      JSFunction::GetDerivedMap(isolate, target, new_target_receiver),
      JSTemporalTimeZone);

  // UErrorCode status = U_ZERO_ERROR;
  std::unique_ptr<icu::TimeZone> icu_timezone(
      JSDateTimeFormat::CreateTimeZone(identifier->ToCString().get()));

  if (icu_timezone.get() == nullptr) {
    THROW_NEW_ERROR(
        isolate, NewRangeError(MessageTemplate::kInvalidTimeZone, identifier),
        JSTemporalTimeZone);
  }

  Handle<Managed<icu::TimeZone>> managed_timezone =
      Managed<icu::TimeZone>::FromRawPtr(isolate, 0, icu_timezone.release());

  // Now all properties are ready, so we can allocate the result object.
  Handle<JSTemporalTimeZone> timezone = Handle<JSTemporalTimeZone>::cast(
      isolate->factory()->NewFastOrSlowJSObjectFromMap(map));
  DisallowGarbageCollection no_gc;
  timezone->set_icu_timezone(*managed_timezone);
  return timezone;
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
  return CreateTemporalTimeZone(isolate, target, new_target, identifier);
}

// #sec-temporal.timezone.from
MaybeHandle<JSTemporalTimeZone> JSTemporalTimeZone::From(Isolate* isolate,
                                                         Handle<Object> item) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalTimeZone> res;
  return res;
}

// #sec-temporal.timezone.prototype.getoffsetnanosecondsfor
MaybeHandle<Smi> JSTemporalTimeZone::GetOffsetNanosecondsFor(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    Handle<Object> instance) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<Smi> res;
  return res;
}

// #sec-temporal.timezone.prototype.getoffsetstringfor
MaybeHandle<String> JSTemporalTimeZone::GetOffsetStringFor(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    Handle<Object> instance) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

// #sec-temporal.timezone.prototype.getplaindatetimefor
MaybeHandle<JSTemporalPlainDateTime> JSTemporalTimeZone::GetPlainDateTimeFor(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    Handle<Object> instance, Handle<Object> calendar_like) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainDateTime> res;
  return res;
}

// #sec-temporal.timezone.prototype.getinstantfor
MaybeHandle<JSTemporalInstant> JSTemporalTimeZone::GetInstantFor(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    Handle<Object> dateTime, Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalInstant> res;
  return res;
}

// #sec-temporal.timezone.prototype.getpossibleinstantsfor
MaybeHandle<JSArray> JSTemporalTimeZone::GetPossibleInstantsFor(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    Handle<Object> date_time) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSArray> res;
  return res;
}

// #sec-temporal.timezone.prototype.getnexttransition
MaybeHandle<JSTemporalInstant> JSTemporalTimeZone::GetNextTransition(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    Handle<Object> starting_point) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalInstant> res;
  return res;
}

// #sec-temporal.timezone.prototype.getprevioustransition
MaybeHandle<JSTemporalInstant> JSTemporalTimeZone::GetPreviousTransition(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    Handle<Object> starting_point) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalInstant> res;
  return res;
}

// #sec-temporal.timezone.prototype.tostring
Handle<Object> JSTemporalTimeZone::ToString(
    Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
    const char* method) {
  return JSDateTimeFormat::TimeZoneId(isolate,
                                      *(time_zone->icu_timezone().raw()));
}

}  // namespace internal
}  // namespace v8
