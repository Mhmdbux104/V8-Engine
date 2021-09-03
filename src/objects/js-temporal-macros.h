// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_MACROS_H_
#define V8_OBJECTS_JS_TEMPORAL_MACROS_H_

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
  }

#endif  // V8_OBJECTS_JS_TEMPORAL_MACROS_H_
