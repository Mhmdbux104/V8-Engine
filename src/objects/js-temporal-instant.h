// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_INSTANT_H_
#define V8_OBJECTS_JS_TEMPORAL_INSTANT_H_

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/js-temporal-instant-tq.inc"

class JSTemporalInstant
    : public TorqueGeneratedJSTemporalInstant<JSTemporalInstant, JSObject> {
 public:
  // #sec-temporal-instant-constructor
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant> Constructor(
      Isolate* isolate, Handle<JSFunction> target,
      Handle<HeapObject> new_target, Handle<Object> epoch_nanoseconds);

  // #sec-temporal.instant.from
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant> From(
      Isolate* isolate, Handle<Object> item);

  // #sec-temporal.instant.fromepochseconds
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant> FromEpochSeconds(
      Isolate* isolate, Handle<Object> epoch_seconds);
  // #sec-temporal.instant.fromepochmilliseconds
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant>
  FromEpochMilliseconds(Isolate* isolate, Handle<Object> epoch_milliseconds);
  // #sec-temporal.instant.fromepochmicroseconds
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant>
  FromEpochMicroseconds(Isolate* isolate, Handle<Object> epoch_microseconds);
  // #sec-temporal.instant.fromepochnanoeconds
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant>
  FromEpochNanoseconds(Isolate* isolate, Handle<Object> epoch_nanoseconds);

  // #sec-temporal.instant.compare
  V8_WARN_UNUSED_RESULT static MaybeHandle<Smi> Compare(Isolate* isolate,
                                                        Handle<Object> one,
                                                        Handle<Object> two);

  // #sec-get-temporal.instant.prototype.epochseconds
  V8_WARN_UNUSED_RESULT static MaybeHandle<BigInt> EpochSeconds(
      Isolate* isolate, Handle<JSTemporalInstant> handle);
  // #sec-get-temporal.instant.prototype.epochmilliseconds
  V8_WARN_UNUSED_RESULT static MaybeHandle<BigInt> EpochMilliseconds(
      Isolate* isolate, Handle<JSTemporalInstant> handle);
  // #sec-get-temporal.instant.prototype.epochmicroseconds
  V8_WARN_UNUSED_RESULT static MaybeHandle<BigInt> EpochMicroseconds(
      Isolate* isolate, Handle<JSTemporalInstant> handle);
  // #sec-get-temporal.instant.prototype.epochnanoseconds
  V8_WARN_UNUSED_RESULT static MaybeHandle<BigInt> EpochNanoseconds(
      Isolate* isolate, Handle<JSTemporalInstant> handle);

  // #sec-temporal.instant.prototype.add
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant> Add(
      Isolate* isolate, Handle<JSTemporalInstant> handle,
      Handle<Object> temporal_duration_like);

  // #sec-temporal.instant.prototype.subtract
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant> Subtract(
      Isolate* isolate, Handle<JSTemporalInstant> handle,
      Handle<Object> temporal_duration_like);

  // #sec-temporal.instant.prototype.until
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalDuration> Until(
      Isolate* isolate, Handle<JSTemporalInstant> handle, Handle<Object> other,
      Handle<Object> options);

  // #sec-temporal.instant.prototype.since
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalDuration> Since(
      Isolate* isolate, Handle<JSTemporalInstant> handle, Handle<Object> other,
      Handle<Object> options);

  // #sec-temporal.instant.prototype.round
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant> Round(
      Isolate* isolate, Handle<JSTemporalInstant> handle,
      Handle<Object> options);

  // #sec-temporal.instant.prototype.equals
  V8_WARN_UNUSED_RESULT static MaybeHandle<Oddball> Equals(
      Isolate* isolate, Handle<JSTemporalInstant> handle, Handle<Object> other);

  // #sec-temporal.instant.prototype.toString
  V8_WARN_UNUSED_RESULT static MaybeHandle<String> ToString(
      Isolate* isolate, Handle<JSTemporalInstant> handle,
      Handle<Object> options);
  // #sec-temporal.instant.prototype.tolocalestring
  V8_WARN_UNUSED_RESULT static MaybeHandle<String> ToLocaleString(
      Isolate* isolate, Handle<JSTemporalInstant> handle,
      Handle<Object> locales, Handle<Object> options);
  // #sec-temporal.instant.prototype.tojson
  V8_WARN_UNUSED_RESULT static MaybeHandle<String> ToJSON(
      Isolate* isolate, Handle<JSTemporalInstant> handle);

  // #sec-temporal.now.instant
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant> Now(
      Isolate* isolate);

  // Abstract Operations
  // #sec-temporal-isvalidepochnanoseconds
  static bool IsValidEpochNanoseconds(Isolate* isolate,
                                      Handle<BigInt> epoch_nanoseconds);

  // #sec-temporal-createtemporalinstant
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant>
  CreateTemporalInstant(Isolate* isolate, Handle<JSFunction> target,
                        Handle<HeapObject> new_target,
                        Handle<BigInt> epoch_nanoseconds);

  // #sec-temporal-systeminstant
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant> SystemInstant(
      Isolate* isolate);

  // #sec-temporal-systemutcepochnanoseconds
  V8_WARN_UNUSED_RESULT static MaybeHandle<BigInt> SystemUTCEpochNanoseconds(
      Isolate* isolate);

  // #sec-temporal-createtemporalcalendar
  V8_WARN_UNUSED_RESULT static MaybeHandle<JSTemporalInstant> ToTemporalInstant(
      Isolate* isolate, Handle<Object> item);

  // #sec-temporal-compareepochnanoseconds
  V8_WARN_UNUSED_RESULT static MaybeHandle<Smi> CompareEpochNanoseconds(
      Isolate* isolate, Handle<BigInt> one, Handle<BigInt> two);
  DECL_PRINTER(JSTemporalInstant)

  TQ_OBJECT_CONSTRUCTORS(JSTemporalInstant)
};

}  // namespace internal
}  // namespace v8
#include "src/objects/object-macros-undef.h"
#endif  // V8_OBJECTS_JS_TEMPORAL_INSTANT_H_
