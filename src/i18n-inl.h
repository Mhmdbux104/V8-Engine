// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_I18N_INL_H_
#define V8_I18N_INL_H_

#include "src/i18n.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

#define POINTER_ACCESSORS(holder, name, type, offset) \
  inline type* holder::name() const {                 \
    Object* obj = READ_FIELD(this, offset);           \
    DCHECK(obj->IsSmi());                             \
    return reinterpret_cast<type*>(obj);              \
  }                                                   \
  inline void holder::set_##name(type* value) {       \
    Object* obj = reinterpret_cast<Object*>(value);   \
    DCHECK(obj->IsSmi());                             \
    WRITE_FIELD(this, offset, obj);                   \
  }

namespace v8 {
namespace internal {

POINTER_ACCESSORS(JSIntlDateTimeFormat, simple_date_format,
                  icu::SimpleDateFormat, kSimpleDateFormat)

POINTER_ACCESSORS(JSIntlNumberFormat, decimal_format, icu::DecimalFormat,
                  kDecimalFormat)

POINTER_ACCESSORS(JSIntlCollator, collator, icu::Collator, kCollator)

POINTER_ACCESSORS(JSIntlV8BreakIterator, break_iterator, icu::BreakIterator,
                  kBreakIterator)
POINTER_ACCESSORS(JSIntlV8BreakIterator, unicode_string, icu::UnicodeString,
                  kUnicodeString)

CAST_ACCESSOR(JSIntlDateTimeFormat)
CAST_ACCESSOR(JSIntlNumberFormat)
CAST_ACCESSOR(JSIntlCollator)
CAST_ACCESSOR(JSIntlV8BreakIterator)

}  // namespace internal
}  // namespace v8

#undef INTL_ACCESSORS_CHECKED

#include "src/objects/object-macros-undef.h"

#endif  // V8_I18N_INL_H_
