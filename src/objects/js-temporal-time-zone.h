// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_TIME_ZONE_H_
#define V8_OBJECTS_JS_TEMPORAL_TIME_ZONE_H_

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/managed.h"
#include "src/objects/objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/js-temporal-time-zone-tq.inc"

class JSTemporalTimeZone
    : public TorqueGeneratedJSTemporalTimeZone<JSTemporalTimeZone, JSObject> {
 public:
  // #sec-temporal.now.timezone
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalTimeZone> Now(
      Isolate* isolate);

  // #sec-temporal.timezone
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalTimeZone> Constructor(
      Isolate* isolate, Handle<JSFunction> target,
      Handle<HeapObject> new_target, Handle<Object> identifier);

  // #sec-temporal.timezone.from
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalTimeZone> From(
      Isolate* isolate, Handle<Object> item);

  // #sec-temporal.timezone.prototype.getoffsetnanosecondsfor
  V8_WARN_UNUSED_RESULT static MaybeHandle<Smi> GetOffsetNanosecondsFor(
      Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
      Handle<Object> instance);

  // #sec-temporal.timezone.prototype.getoffsetstringfor
  V8_WARN_UNUSED_RESULT static MaybeHandle<String> GetOffsetStringFor(
      Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
      Handle<Object> instance);

  // #sec-temporal.timezone.prototype.getplaindatetimefor
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainDateTime>
  GetPlainDateTimeFor(Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
                      Handle<Object> instance, Handle<Object> calendar_like);

  // #sec-temporal.timezone.prototype.getinstantfor
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant> GetInstantFor(
      Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
      Handle<Object> dateTime, Handle<Object> options);

  // #sec-temporal.timezone.prototype.getpossibleinstantsfor
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSArray> GetPossibleInstantsFor(
      Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
      Handle<Object> date_time);

  // #sec-temporal.timezone.prototype.getnexttransition
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant> GetNextTransition(
      Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
      Handle<Object> starting_point);

  // #sec-temporal.timezone.prototype.getprevioustransition
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant>
  GetPreviousTransition(Isolate* isolate, Handle<JSTemporalTimeZone> time_zone,
                        Handle<Object> starting_point);

  // #sec-temporal.timezone.prototype.tostring
  static Handle<Object> ToString(Isolate* isolate,
                                 Handle<JSTemporalTimeZone> time_zone,
                                 const char* method);

  // Abstract Operations

  // #sec-temporal-createtemporaltimezone
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalTimeZone>
  CreateTemporalTimeZone(Isolate* isolate, Handle<JSFunction> target,
                         Handle<HeapObject> new_target,
                         Handle<String> identifier);
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalTimeZone>
  CreateTemporalTimeZone(Isolate* isolate, Handle<String> identifier);

  // #sec-isvalidtimezonename
  static bool IsValidTimeZoneName(Isolate* isolate, Handle<String> time_zone);

  // #sec-canonicalizetimezonename
  V8_WARN_UNUSED_RESULT static MaybeHandle<String> CanonicalizeTimeZoneName(
      Isolate* isolate, Handle<String> identifier);

  // #sec-temporal-builtintimezonegetplaindatetimefor
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalPlainDateTime>
  BuiltinTimeZoneGetPlainDateTimeFor(Isolate* isolate,
                                     Handle<JSObject> time_zone,
                                     Handle<JSTemporalInstant> instant,
                                     Handle<JSObject> calendar);

  // #sec-temporal-builtintimezonegetoffsetstringfor
  V8_WARN_UNUSED_RESULT static MaybeHandle<String>
  BuiltinTimeZoneGetOffsetStringFor(Isolate* isolate,
                                    Handle<JSObject> time_zone,
                                    Handle<JSTemporalInstant> instant);

  DECL_PRINTER(JSTemporalTimeZone)

  DEFINE_TORQUE_GENERATED_JS_TEMPORAL_TIME_ZONE_FLAGS()

  DECL_BOOLEAN_ACCESSORS(is_offset)
  DECL_INT_ACCESSORS(offset_milliseconds_or_time_zone_index)

  TQ_OBJECT_CONSTRUCTORS(JSTemporalTimeZone)
};

}  // namespace internal
}  // namespace v8
#include "src/objects/object-macros-undef.h"
#endif  // V8_OBJECTS_JS_TEMPORAL_TIME_ZONE_H_
