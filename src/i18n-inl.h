// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_I18N_INL_H_
#define V8_I18N_INL_H_

#include "src/i18n.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

#define INTL_ACCESSORS_CHECKED(holder, name, type, offset)             \
  inline type* holder::name() const {                                  \
    return reinterpret_cast<type*>(READ_FIELD(this, offset));          \
  }                                                                    \
  inline void holder::set_##name(type* value, WriteBarrierMode mode) { \
    WRITE_FIELD(this, offset, reinterpret_cast<Object*>(value));       \
  }

namespace v8 {
namespace internal {

CAST_ACCESSOR(JSIntlDateTimeFormat)
INTL_ACCESSORS_CHECKED(JSIntlDateTimeFormat, simple_date_format,
                       icu::SimpleDateFormat, kSimpleDateFormat)

CAST_ACCESSOR(JSIntlNumberFormat)
INTL_ACCESSORS_CHECKED(JSIntlNumberFormat, decimal_format, icu::DecimalFormat,
                       kDecimalFormat)

CAST_ACCESSOR(JSIntlCollator)
INTL_ACCESSORS_CHECKED(JSIntlCollator, collator, icu::Collator, kCollator)

CAST_ACCESSOR(JSIntlV8BreakIterator)
INTL_ACCESSORS_CHECKED(JSIntlV8BreakIterator, break_iterator,
                       icu::BreakIterator, kBreakIterator)
INTL_ACCESSORS_CHECKED(JSIntlV8BreakIterator, unicode_string,
                       icu::UnicodeString, kUnicodeString)

}  // namespace internal
}  // namespace v8

#undef INTL_ACCESSORS_CHECKED

#include "src/objects/object-macros-undef.h"

#endif  // V8_I18N_INL_H_
