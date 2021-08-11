// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_H_
#define V8_OBJECTS_JS_TEMPORAL_H_

#include "src/date/date.h"
#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-objects.h"
#include "src/objects/js-temporal-options.h"
#include "src/objects/objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

#define DEFINE_TEMPORAL_INLINE_GETTER_SETTER(field) \
  inline void set_##field(int32_t field);           \
  inline int32_t field() const;

#define DEFINE_TEMPORAL_TIME_INLINE_GETTER_SETTER()     \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_hour)        \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_minute)      \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_second)      \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_millisecond) \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_microsecond) \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_nanosecond)

#define DEFINE_TEMPORAL_DATE_INLINE_GETTER_SETTER() \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_year)    \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_month)   \
  DEFINE_TEMPORAL_INLINE_GETTER_SETTER(iso_day)

#define TEMPORAL_UNIMPLEMENTED(T)            \
  {                                          \
    printf("TBW %s\n", __PRETTY_FUNCTION__); \
    UNIMPLEMENTED();                         \
    Handle<T> res;                           \
    return res;                              \
  }

namespace v8 {
namespace internal {

// #sec-temporal-abstract-ops
namespace temporal {

V8_WARN_UNUSED_RESULT MaybeHandle<Object> ToIntegerThrowOnInfinity(
    Isolate* isoalte, Handle<Object> num);
V8_WARN_UNUSED_RESULT MaybeHandle<Object> ToPositiveInteger(Isolate* isoalte,
                                                            Handle<Object> num);

Maybe<bool> RejectTemporalCalendarType(Isolate* isolate, Handle<Object> object);

struct DateTimeRecordCommon {
  int32_t year;
  int32_t month;
  int32_t day;
  int32_t hour;
  int32_t minute;
  int32_t second;
  int32_t millisecond;
  int32_t microsecond;
  int32_t nanosecond;
};

struct InstantRecord : public DateTimeRecordCommon {
  std::string offset_string;
};
struct ZonedDateTimeRecord : public InstantRecord {
  std::string time_zone_name;
};

struct DateRecord {
  int32_t year;
  int32_t month;
  int32_t day;
  std::string calendar;
};

struct DateTimeRecord : public DateTimeRecordCommon {
  std::string calendar;
};

struct DurationRecord {
  int32_t years;
  int32_t months;
  int32_t weeks;
  int32_t days;
  int32_t hours;
  int32_t minutes;
  int32_t seconds;
  int32_t milliseconds;
  int32_t microseconds;
  int32_t nanoseconds;
};

struct TimeRecord {
  int32_t hour;
  int32_t minute;
  int32_t second;
  int32_t millisecond;
  int32_t microsecond;
  int32_t nanosecond;
  std::string calendar;
};

struct TimeZoneRecord {
  bool z;
  std::string offset_string;
  std::string name;
};

}  // namespace temporal
}  // namespace internal
}  // namespace v8
#include "src/objects/object-macros-undef.h"
#endif  // V8_OBJECTS_JS_TEMPORAL_H_
