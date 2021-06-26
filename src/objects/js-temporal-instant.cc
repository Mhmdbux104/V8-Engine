// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-instant.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-instant-inl.h"
#include "src/objects/js-temporal-zoned-date-time-inl.h"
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

namespace {

MaybeHandle<BigInt> ParseTemporalInstant(Isolate* isolate,
                                         Handle<String> iso_string) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  return BigInt::FromUint64(isolate, 6502532669);
}

Handle<JSFunction> JSTemporalInstantConstructor(Isolate* isolate) {
  return Handle<JSFunction>(
      JSFunction::cast(
          isolate->context().native_context().temporal_instant_function()),
      isolate);
}

// The logic in Temporal.Instant.fromEpochSeconds, fromEpochMilliseconds,
// fromEpochMicroseconds, and fromEpochNanoseconds are all the same except a
// scaling factor, code all of them into the follow function.
MaybeHandle<JSTemporalInstant> ScaleToNanosecondsVerifyAndMake(
    Isolate* isolate, Handle<Object> epoch_Xseconds_obj, uint32_t scale) {
  // 1. Set epochMicroseconds to ? ToBigInt(epochMicroseconds).
  Handle<BigInt> epoch_Xseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, epoch_Xseconds,
                             BigInt::FromObject(isolate, epoch_Xseconds_obj),
                             JSTemporalInstant);
  // 2. Let epochNanoseconds be epochXseconds × scaleℤ.
  Handle<BigInt> epoch_nanoseconds;
  if (scale == 1) {
    epoch_nanoseconds = epoch_Xseconds;
  } else {
    ASSIGN_RETURN_ON_EXCEPTION(
        isolate, epoch_nanoseconds,
        BigInt::Multiply(isolate, BigInt::FromUint64(isolate, scale),
                         epoch_Xseconds),
        JSTemporalInstant);
  }
  // 3. If ! IsValidEpochNanoseconds(epochNanoseconds) is false, throw a
  // RangeError exception.
  if (!JSTemporalInstant::IsValidEpochNanoseconds(isolate, epoch_nanoseconds)) {
    THROW_NEW_ERROR(isolate, NewRangeError(MessageTemplate::kInvalidTimeValue),
                    JSTemporalInstant);
  }
  // 4. Return ? CreateTemporalInstant(epochNanoseconds).
  Handle<JSFunction> constructor = JSTemporalInstantConstructor(isolate);
  return JSTemporalInstant::CreateTemporalInstant(
      isolate, constructor, constructor, epoch_nanoseconds);
}
}  // namespace

// #sec-temporal.instant.from
MaybeHandle<JSTemporalInstant> JSTemporalInstant::From(Isolate* isolate,
                                                       Handle<Object> item) {
  //  1. If Type(item) is Object and item has an [[InitializedTemporalInstant]]
  //  internal slot, then
  if (item->IsJSTemporalInstant()) {
    // a. Return ? CreateTemporalInstant(item.[[Nanoseconds]]).
    Handle<BigInt> nanoseconds =
        Handle<BigInt>(JSTemporalInstant::cast(*item).nanoseconds(), isolate);
    Handle<JSFunction> constructor = JSTemporalInstantConstructor(isolate);
    return JSTemporalInstant::CreateTemporalInstant(isolate, constructor,
                                                    constructor, nanoseconds);
  }
  // 2. Return ? ToTemporalInstant(item).
  return ToTemporalInstant(isolate, item);
}

// #sec-temporal.instant.fromepochseconds
MaybeHandle<JSTemporalInstant> JSTemporalInstant::FromEpochSeconds(
    Isolate* isolate, Handle<Object> epoch_seconds) {
  return ScaleToNanosecondsVerifyAndMake(isolate, epoch_seconds, 1000000000);
}
// #sec-temporal.instant.fromepochmilliseconds
MaybeHandle<JSTemporalInstant> JSTemporalInstant::FromEpochMilliseconds(
    Isolate* isolate, Handle<Object> epoch_milliseconds) {
  return ScaleToNanosecondsVerifyAndMake(isolate, epoch_milliseconds, 1000000);
}

// #sec-temporal.instant.fromepochmicroseconds
MaybeHandle<JSTemporalInstant> JSTemporalInstant::FromEpochMicroseconds(
    Isolate* isolate, Handle<Object> epoch_microseconds) {
  return ScaleToNanosecondsVerifyAndMake(isolate, epoch_microseconds, 1000);
}
// #sec-temporal.instant.fromepochnanoeconds
MaybeHandle<JSTemporalInstant> JSTemporalInstant::FromEpochNanoseconds(
    Isolate* isolate, Handle<Object> epoch_nanoseconds) {
  return ScaleToNanosecondsVerifyAndMake(isolate, epoch_nanoseconds, 1);
}

// #sec-temporal.instant.compare
MaybeHandle<Smi> JSTemporalInstant::Compare(Isolate* isolate,
                                            Handle<Object> one_obj,
                                            Handle<Object> two_obj) {
  // 1. Set one to ? ToTemporalInstant(one).
  Handle<JSTemporalInstant> one;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, one, ToTemporalInstant(isolate, one_obj),
                             Smi);
  // 2. Set two to ? ToTemporalInstant(two).
  Handle<JSTemporalInstant> two;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, two, ToTemporalInstant(isolate, two_obj),
                             Smi);
  // 3. Return 𝔽(! CompareEpochNanoseconds(one.[[Nanoseconds]],
  // two.[[Nanoseconds]])).
  return CompareEpochNanoseconds(isolate,
                                 Handle<BigInt>(one->nanoseconds(), isolate),
                                 Handle<BigInt>(two->nanoseconds(), isolate));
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
                                               Handle<Object> other_obj) {
  // 1. Let instant be the this value.
  // 2. Perform ? RequireInternalSlot(instant, [[InitializedTemporalInstant]]).
  // 3. Set other to ? ToTemporalInstant(other).
  Handle<JSTemporalInstant> other;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, other,
                             ToTemporalInstant(isolate, other_obj), Oddball);
  // 4. If instant.[[Nanoseconds]] ≠ other.[[Nanoseconds]], return false.
  // 5. Return true.
  return BigInt::CompareToBigInt(
             Handle<BigInt>(handle->nanoseconds(), isolate),
             Handle<BigInt>(other->nanoseconds(), isolate)) ==
                 ComparisonResult::kEqual
             ? isolate->factory()->true_value()
             : isolate->factory()->false_value();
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

// #sec-temporal-createtemporalcalendar
MaybeHandle<JSTemporalInstant> JSTemporalInstant::ToTemporalInstant(
    Isolate* isolate, Handle<Object> item) {
  // 1. If Type(item) is Object, then
  // a. If item has an [[InitializedTemporalInstant]] internal slot, then
  if (item->IsJSTemporalInstant()) {
    // i. Return item.
    return Handle<JSTemporalInstant>(JSTemporalInstant::cast(*item), isolate);
  }
  Handle<JSFunction> constructor = JSTemporalInstantConstructor(isolate);
  // b. If item has an [[InitializedTemporalZonedDateTime]] internal slot, then
  if (item->IsJSTemporalZonedDateTime()) {
    // i. Return ! CreateTemporalInstant(item.[[Nanoseconds]]).
    Handle<BigInt> nanoseconds = Handle<BigInt>(
        JSTemporalZonedDateTime::cast(*item).nanoseconds(), isolate);
    return JSTemporalInstant::CreateTemporalInstant(isolate, constructor,
                                                    constructor, nanoseconds);
  }
  // 2. Let string be ? ToString(item).
  Handle<String> string;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, string, Object::ToString(isolate, item),
                             JSTemporalInstant);

  // 3. Let epochNanoseconds be ? ParseTemporalInstant(string).
  Handle<BigInt> epoch_nanoseconds;
  ASSIGN_RETURN_ON_EXCEPTION(isolate, epoch_nanoseconds,
                             ParseTemporalInstant(isolate, string),
                             JSTemporalInstant);

  // 4. Return ? CreateTemporalInstant(ℤ(epochNanoseconds)).
  return CreateTemporalInstant(isolate, constructor, constructor,
                               epoch_nanoseconds);
}

// #sec-temporal-compareepochnanoseconds
MaybeHandle<Smi> JSTemporalInstant::CompareEpochNanoseconds(
    Isolate* isolate, Handle<BigInt> one, Handle<BigInt> two) {
  ComparisonResult result = BigInt::CompareToBigInt(one, two);
  // 1. If epochNanosecondsOne > epochNanosecondsTwo, return 1.
  return Handle<Smi>(
      result != ComparisonResult::kEqual
          ?
          // 2. If epochNanosecondsOne < epochNanosecondsTwo, return -1.
          Smi::FromInt(result == ComparisonResult::kGreaterThan ? 1 : -1)
          :
          // 3. Return 0.
          Smi::zero(),
      isolate);
}

}  // namespace internal
}  // namespace v8
