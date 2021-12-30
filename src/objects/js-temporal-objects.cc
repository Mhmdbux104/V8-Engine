// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-objects.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects-inl.h"
#include "src/objects/js-objects.h"
#include "src/objects/js-temporal-objects-inl.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)
#define AT __FILE__ ":" TOSTRING(__LINE__)

#ifdef DEBUG
#define TEMPORAL_DEBUG_INFO AT
#define TEMPORAL_ENTER_FUNC()
// #define TEMPORAL_ENTER_FUNC()  do { PrintF("Start: %s\n", __func__); } while
// (false)
#else
// #define TEMPORAL_DEBUG_INFO ""
#define TEMPORAL_DEBUG_INFO AT
#define TEMPORAL_ENTER_FUNC()
// #define TEMPORAL_ENTER_FUNC()  do { PrintF("Start: %s\n", __func__); } while
// (false)
#endif  // DEBUG

#define NEW_TEMPORAL_INVALD_ARG_TYPE_ERROR()        \
  NewTypeError(                                     \
      MessageTemplate::kInvalidArgumentForTemporal, \
      isolate->factory()->NewStringFromStaticChars(TEMPORAL_DEBUG_INFO))

#define NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR()        \
  NewRangeError(                                     \
      MessageTemplate::kInvalidTimeValueForTemporal, \
      isolate->factory()->NewStringFromStaticChars(TEMPORAL_DEBUG_INFO))

namespace temporal {
// #sec-temporal-topartialduratio
Maybe<bool> ToPartialDuration(Isolate* isolate,
                              Handle<Object> temporal_duration_like,
                              double* years, double* months, double* weeks,
                              double* days, double* hours, double* minutes,
                              double* seconds, double* milliseconds,
                              double* microseconds, double* nanoseconds) {
  Factory* factory = isolate->factory();

  if (!temporal_duration_like->IsJSReceiver()) {
    THROW_NEW_ERROR_RETURN_VALUE(isolate, NEW_TEMPORAL_INVALD_ARG_TYPE_ERROR(),
                                 Nothing<bool>());
  }
  Handle<JSReceiver> receiver =
      Handle<JSReceiver>::cast(temporal_duration_like);
  // 1. Let duration be the this value.
  // 2. Perform ? RequireInternalSlot(duration,
  // [[InitializedTemporalDuration]]).
  // 3. Let temporalDurationLike be ? ToPartialDuration(temporalDurationLike).
  // ToPartialDuration
  // 3. Let any be false.
  bool any = false;
  // 4. For each row of Table 7, except the header row, in table order, do
  // a. Let property be the Property value of the current row.
  // b. Let value be ? Get(temporalDurationLike, property).
  // c. If value is not undefined, then
  // i. Set any to true.
  // ii. Set value to ? ToNumber(value).
  // iii. If !IsIntegerNumber(value) is false, then
  // 1. Throw a RangeError exception
  // iv. Set result's internal slot whose name is the Internal Slot value of
  // the current row to value.
  // 4. If temporalDurationLike.[[Years]] is not undefined, then
  // a . Let years be temporalDurationLike.[[Years]].
  // 5. Else,
  // a. Let years be duration.[[Years]].
#define GET_PROP(name)                                                         \
  {                                                                            \
    Handle<Object> value;                                                      \
    ASSIGN_RETURN_ON_EXCEPTION_VALUE(                                          \
        isolate, value,                                                        \
        JSReceiver::GetProperty(isolate, receiver, factory->name##_string()),  \
        Nothing<bool>());                                                      \
    if (!value->IsUndefined()) {                                               \
      Handle<Object> number;                                                   \
      ASSIGN_RETURN_ON_EXCEPTION_VALUE(                                        \
          isolate, number, Object::ToNumber(isolate, value), Nothing<bool>()); \
      *name = number->Number();                                                \
      if (*name - std::floor(*name) != 0) {                                    \
        THROW_NEW_ERROR_RETURN_VALUE(                                          \
            isolate, NEW_TEMPORAL_INVALD_ARG_RANGE_ERROR(), Nothing<bool>());  \
      }                                                                        \
      any = true;                                                              \
    }                                                                          \
  }

  GET_PROP(days);
  GET_PROP(hours);
  GET_PROP(microseconds);
  GET_PROP(milliseconds);
  GET_PROP(minutes);
  GET_PROP(months);
  GET_PROP(nanoseconds);
  GET_PROP(seconds);
  GET_PROP(weeks);
  GET_PROP(years);
#undef GET_PROP

  // 5. If any is false, then
  if (!any) {
    // a. Throw a TypeError exception.
    THROW_NEW_ERROR_RETURN_VALUE(isolate, NEW_TEMPORAL_INVALD_ARG_TYPE_ERROR(),
                                 Nothing<bool>());
  }
  return Just(true);
}

}  // namespace temporal
}  // namespace internal
}  // namespace v8
