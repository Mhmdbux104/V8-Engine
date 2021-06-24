// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_PLAIN_TIME_INL_H_
#define V8_OBJECTS_JS_TEMPORAL_PLAIN_TIME_INL_H_

#include "src/api/api-inl.h"
#include "src/objects/js-temporal-plain-time.h"
#include "src/objects/objects-inl.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/js-temporal-plain-time-tq-inl.inc"

inline void JSTemporalPlainTime::set_iso_hour(int32_t iso_hour) {
  DCHECK_GE(23, iso_hour);
  DCHECK_LE(0, iso_hour);
  int hints = flags1();
  hints = IsoHourBits::update(hints, iso_hour);
  set_flags1(hints);
}

inline int32_t JSTemporalPlainTime::iso_hour() const {
  return IsoHourBits::decode(flags1());
}

inline void JSTemporalPlainTime::set_iso_minute(int32_t iso_minute) {
  DCHECK_GE(59, iso_minute);
  DCHECK_LE(0, iso_minute);
  int hints = flags1();
  hints = IsoMinuteBits::update(hints, iso_minute);
  set_flags1(hints);
}
inline int32_t JSTemporalPlainTime::iso_minute() const {
  return IsoMinuteBits::decode(flags1());
}

inline void JSTemporalPlainTime::set_iso_second(int32_t iso_second) {
  DCHECK_GE(59, iso_second);
  DCHECK_LE(0, iso_second);
  int hints = flags1();
  hints = IsoSecondBits::update(hints, iso_second);
  set_flags1(hints);
}

inline int32_t JSTemporalPlainTime::iso_second() const {
  return IsoSecondBits::decode(flags1());
}

inline void JSTemporalPlainTime::set_iso_millisecond(int32_t iso_millisecond) {
  DCHECK_GE(999, iso_millisecond);
  DCHECK_LE(0, iso_millisecond);
  int hints = flags2();
  hints = IsoMillisecondBits::update(hints, iso_millisecond);
  set_flags2(hints);
}

inline int32_t JSTemporalPlainTime::iso_millisecond() const {
  return IsoMillisecondBits::decode(flags2());
}

inline void JSTemporalPlainTime::set_iso_microsecond(int32_t iso_microsecond) {
  DCHECK_GE(999, iso_microsecond);
  DCHECK_LE(0, iso_microsecond);
  int hints = flags2();
  hints = IsoMicrosecondBits::update(hints, iso_microsecond);
  set_flags2(hints);
}

inline int32_t JSTemporalPlainTime::iso_microsecond() const {
  return IsoMicrosecondBits::decode(flags2());
}

inline void JSTemporalPlainTime::set_iso_nanosecond(int32_t iso_nanosecond) {
  DCHECK_GE(999, iso_nanosecond);
  DCHECK_LE(0, iso_nanosecond);
  int hints = flags2();
  hints = IsoNanosecondBits::update(hints, iso_nanosecond);
  set_flags2(hints);
}
inline int32_t JSTemporalPlainTime::iso_nanosecond() const {
  return IsoNanosecondBits::decode(flags2());
}

TQ_OBJECT_CONSTRUCTORS_IMPL(JSTemporalPlainTime)

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_TEMPORAL_PLAIN_TIME_INL_H_
