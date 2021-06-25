// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-instant.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-instant-inl.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

// #sec-temporal.now.instant
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Now(Isolate* isolate) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalInstant> res;
  return res;
}

// #sec-temporal.instant
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Constructor(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<Object> epoch_nanoseconds_obj) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalInstant> res;
  // 1. If NewTarget is undefined, then
  if (new_target->IsUndefined()) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR(isolate,
                    NewTypeError(MessageTemplate::kMethodInvokedOnWrongType,
                                 isolate->factory()->NewStringFromStaticChars(
                                     "Temporal.Instant")),
                    JSTemporalInstant);
  }
  // 2. Let epochNanoseconds be ? ToBigInt(epochNanoseconds).
  Handle<BigInt> epoch_nanoseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, epoch_nanoseconds,
                             BigInt::FromObject(isolate, epoch_nanoseconds_obj),
                             JSTemporalInstant);
  // 3. If ! IsValidEpochNanoseconds(epochNanoseconds) is false, throw a
  // RangeError exception.
  if (!IsValidEpochNanoseconds(isolate, epoch_nanoseconds)) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalInstant);
  }
  // 4. Return ? CreateTemporalInstant(epochNanoseconds, NewTarget).
  return CreateTemporalInstant(isolate, target, new_target, epoch_nanoseconds);
}

// #sec-temporal.instant.from
MaybeHandle<JSTemporalInstant> JSTemporalInstant::From(Isolate* isolate,
                                                       Handle<Object> item) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalInstant> res;
  return res;
}

// #sec-temporal.instant.fromepochseconds
MaybeHandle<JSTemporalInstant> JSTemporalInstant::FromEpochSeconds(
    Isolate* isolate, Handle<Object> eopch_seconds) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalInstant> res;
  return res;
}
// #sec-temporal.instant.fromepochmilliseconds
MaybeHandle<JSTemporalInstant> JSTemporalInstant::FromEpochMilliseconds(
    Isolate* isolate, Handle<Object> eopch_milliseconds) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalInstant> res;
  return res;
}
// #sec-temporal.instant.fromepochmicroseconds
MaybeHandle<JSTemporalInstant> JSTemporalInstant::FromEpochMicroseconds(
    Isolate* isolate, Handle<Object> eopch_microseconds) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalInstant> res;
  return res;
}
// #sec-temporal.instant.fromepochnanoeconds
MaybeHandle<JSTemporalInstant> JSTemporalInstant::FromEpochNanoseconds(
    Isolate* isolate, Handle<Object> eopch_nanoseconds) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalInstant> res;
  return res;
}

// #sec-temporal.instant.compare
MaybeHandle<Smi> JSTemporalInstant::Compare(Isolate* isolate,
                                            Handle<Object> one,
                                            Handle<Object> two) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  return Handle<Smi>(Smi::FromInt(1), isolate);
}

// #sec-get-temporal.instant.prototype.epochseconds
MaybeHandle<BigInt> JSTemporalInstant::EpochSeconds(
    Isolate* isolate, Handle<JSTemporalInstant> handle) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Let ns be instant.[[Nanoseconds]].
  // 4. Let s be RoundTowardsZero(ℝ(ns) / 10^9).
  // 5. Return 𝔽(s).
  return BigInt::Divide(isolate, Handle<BigInt>(handle->nanoseconds(), isolate),
                        BigInt::FromUint64(isolate, 1000000000));
}

// #sec-get-temporal.instant.prototype.epochmilliseconds
MaybeHandle<BigInt> JSTemporalInstant::EpochMilliseconds(
    Isolate* isolate, Handle<JSTemporalInstant> handle) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Let ns be instant.[[Nanoseconds]].
  // 4. Let s be RoundTowardsZero(ℝ(ns) / 10^6).
  // 5. Return 𝔽(s).
  return BigInt::Divide(isolate, Handle<BigInt>(handle->nanoseconds(), isolate),
                        BigInt::FromUint64(isolate, 1000000));
}

// #sec-get-temporal.instant.prototype.epochmicroseconds
MaybeHandle<BigInt> JSTemporalInstant::EpochMicroseconds(
    Isolate* isolate, Handle<JSTemporalInstant> handle) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Let ns be instant.[[Nanoseconds]].
  // 4. Let µs be RoundTowardsZero(ℝ(ns) / 10^3).
  // 5. Return ℤ(µs).
  return BigInt::Divide(isolate, Handle<BigInt>(handle->nanoseconds(), isolate),
                        BigInt::FromUint64(isolate, 1000));
}
// #sec-get-temporal.instant.prototype.epochnanoseconds
MaybeHandle<BigInt> JSTemporalInstant::EpochNanoseconds(
    Isolate* isolate, Handle<JSTemporalInstant> handle) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Let ns be instant.[[Nanoseconds]].
  // 4. Return ns.
  return Handle<BigInt>(handle->nanoseconds(), isolate);
}

// #sec-temporal.instant.prototype.add
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Add(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> temporal_duration_like) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalInstant> res;
  return res;
}

// #sec-temporal.instant.prototype.subtract
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Subtract(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> temporal_duration_like) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalInstant> res;
  return res;
}

// #sec-temporal.instant.prototype.until
MaybeHandle<JSTemporalDuration> JSTemporalInstant::Until(
    Isolate* isolate, Handle<JSTemporalInstant> handle, Handle<Object> other,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalDuration> res;
  return res;
}

// #sec-temporal.instant.prototype.since
MaybeHandle<JSTemporalDuration> JSTemporalInstant::Since(
    Isolate* isolate, Handle<JSTemporalInstant> handle, Handle<Object> other,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalDuration> res;
  return res;
}

// #sec-temporal.instant.prototype.round
MaybeHandle<JSTemporalInstant> JSTemporalInstant::Round(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalInstant> res;
  return res;
}

// #sec-temporal.instant.prototype.equals
MaybeHandle<Oddball> JSTemporalInstant::Equals(Isolate* isolate,
                                               Handle<JSTemporalInstant> handle,
                                               Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  return isolate->factory()->false_value();
}

// #sec-temporal.instant.prototype.tostring
MaybeHandle<String> JSTemporalInstant::ToString(
    Isolate* isolate, Handle<JSTemporalInstant> handle,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

// #sec-temporal.instant.prototype.tolocalestring
MaybeHandle<String> JSTemporalInstant::ToLocaleString(
    Isolate* isolate, Handle<JSTemporalInstant> handle, Handle<Object> locales,
    Handle<Object> options) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

// #sec-temporal.instant.prototype.tojson
MaybeHandle<String> JSTemporalInstant::ToJSON(
    Isolate* isolate, Handle<JSTemporalInstant> handle) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<String> res;
  return res;
}

// Abstract Operations
// #sec-temporal-isvalidepochnanoseconds
bool JSTemporalInstant::IsValidEpochNanoseconds(
    Isolate* isolate, Handle<BigInt> epoch_nanoseconds) {
  // 1. Assert: Type(epochNanoseconds) is BigInt.
  // 2. If epochNanoseconds < −86400ℤ × 1017ℤ or epochNanoseconds > 86400ℤ ×
  // 1017ℤ, then a. Return false.
  // 3. Return true.
  Handle<BigInt> upper_bound =
      BigInt::Multiply(
          isolate, BigInt::FromUint64(isolate, 86400),
          BigInt::Exponentiate(isolate, BigInt::FromUint64(isolate, 10),
                               BigInt::FromUint64(isolate, 17))
              .ToHandleChecked())
          .ToHandleChecked();
  Handle<BigInt> lower_bound = BigInt::UnaryMinus(isolate, upper_bound);
  return !(BigInt::CompareToBigInt(epoch_nanoseconds, lower_bound) ==
               ComparisonResult::kLessThan ||
           BigInt::CompareToBigInt(epoch_nanoseconds, upper_bound) ==
               ComparisonResult::kGreaterThan);
}

// #sec-temporal-createtemporalinstant
MaybeHandle<JSTemporalInstant> JSTemporalInstant::CreateTemporalInstant(
    Isolate* isolate, Handle<JSFunction> target, Handle<HeapObject> new_target,
    Handle<BigInt> epoch_nanoseconds) {
  // 1. Assert: Type(epochNanoseconds) is BigInt.
  // 2. Assert: ! IsValidEpochNanoseconds(epochNanoseconds) is true.
  DCHECK(!IsValidEpochNanoseconds(isolate, epoch_nanoseconds));
  // 3. If newTarget is not present, set it to %Temporal.Instant%.

  // TODO(ftang) not sure how to do that
  // 4. Let object be ? OrdinaryCreateFromConstructor(newTarget,
  // "%Temporal.Instant.prototype%", « [[InitializedTemporalInstant]],
  // [[Nanoseconds]] »).
  Handle<JSReceiver> new_target_receiver = Handle<JSReceiver>::cast(new_target);
  Handle<Map> map;
  ASSIGN_RETURN_ON_EXCEPTION(
      isolate, map,
      JSFunction::GetDerivedMap(isolate, target, new_target_receiver),
      JSTemporalInstant);

  Handle<JSTemporalInstant> object = Handle<JSTemporalInstant>::cast(
      isolate->factory()->NewFastOrSlowJSObjectFromMap(map));
  DisallowGarbageCollection no_gc;
  // 5. Set object.[[Nanoseconds]] to ns.
  object->set_nanoseconds(*epoch_nanoseconds);
  return object;
}

// #sec-temporal-systeminstant
MaybeHandle<JSTemporalInstant> JSTemporalInstant::SystemInstant(
    Isolate* isolate) {
  // 1. Let ns be ! SystemUTCEpochNanoseconds().
  Handle<BigInt> ns;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, ns, SystemUTCEpochNanoseconds(isolate),
                             JSTemporalInstant);
  // 2. Return ? CreateTemporalInstant(ns).

  // TODO(ftang)  how to figur eout target and new_target ?
  //
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalInstant> res;
  return res;
}

// #sec-temporal-systemutcepochnanoseconds
MaybeHandle<BigInt> JSTemporalInstant::SystemUTCEpochNanoseconds(
    Isolate* isolate) {
  // 1. Let ns be the approximate current UTC date and time, in nanoseconds
  // since the epoch.
  double ns = V8::GetCurrentPlatform()->CurrentClockTimeMillis() * 1000000.0;
  // 2. Set ns to the result of clamping ns between −8.64 × 1021 and 8.64 ×
  // 1021.
  ns = std::floor(std::max(-8.64e21, std::min(ns, 8.64e21)));
  // 3. Return ℤ(ns).
  return BigInt::FromNumber(isolate, isolate->factory()->NewNumber(ns));
}

}  // namespace internal
}  // namespace v8
