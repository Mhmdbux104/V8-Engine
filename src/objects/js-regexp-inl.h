// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_REGEXP_INL_H_
#define V8_OBJECTS_JS_REGEXP_INL_H_

#include "src/objects/js-regexp.h"

#include "src/objects/js-array-inl.h"
#include "src/objects/objects-inl.h"  // Needed for write barriers
#include "src/objects/smi.h"
#include "src/objects/string.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

TQ_OBJECT_CONSTRUCTORS_IMPL(JSRegExp)
OBJECT_CONSTRUCTORS_IMPL(JSRegExpResult, JSArray)
OBJECT_CONSTRUCTORS_IMPL(JSRegExpResultIndices, JSArray)

CAST_ACCESSOR(JSRegExpResult)
CAST_ACCESSOR(JSRegExpResultIndices)

ACCESSORS(JSRegExp, last_index, Object, kLastIndexOffset)

ACCESSORS(JSRegExpResult, cached_indices_or_match_info, Object,
          kCachedIndicesOrMatchInfoOffset)
ACCESSORS(JSRegExpResult, names, Object, kNamesOffset)

JSRegExp::Type JSRegExp::TypeTag() const {
  Object data = this->data();
  if (data.IsUndefined()) return JSRegExp::NOT_COMPILED;
  Smi smi = Smi::cast(FixedArray::cast(data).get(kTagIndex));
  return static_cast<JSRegExp::Type>(smi.value());
}

int JSRegExp::CaptureCount() {
  switch (TypeTag()) {
    case ATOM:
      return 0;
    case IRREGEXP:
      return Smi::ToInt(DataAt(kIrregexpCaptureCountIndex));
    default:
      UNREACHABLE();
  }
}

JSRegExp::Flags JSRegExp::GetFlags() {
  DCHECK(this->data().IsFixedArray());
  Object data = this->data();
  Smi smi = Smi::cast(FixedArray::cast(data).get(kFlagsIndex));
  return Flags(smi.value());
}

String JSRegExp::Pattern() {
  DCHECK(this->data().IsFixedArray());
  Object data = this->data();
  String pattern = String::cast(FixedArray::cast(data).get(kSourceIndex));
  return pattern;
}

Object JSRegExp::CaptureNameMap() {
  DCHECK(this->data().IsFixedArray());
  DCHECK_EQ(TypeTag(), IRREGEXP);
  Object value = DataAt(kIrregexpCaptureNameMapIndex);
  DCHECK_NE(value, Smi::FromInt(JSRegExp::kUninitializedValue));
  return value;
}

Object JSRegExp::DataAt(int index) const {
  DCHECK(TypeTag() != NOT_COMPILED);
  return FixedArray::cast(data()).get(index);
}

void JSRegExp::SetDataAt(int index, Object value) {
  DCHECK(TypeTag() != NOT_COMPILED);
  DCHECK_GE(index,
            kDataIndex);  // Only implementation data can be set this way.
  FixedArray::cast(data()).set(index, value);
}

bool JSRegExp::HasCompiledCode() const {
  if (TypeTag() != IRREGEXP) return false;
  Smi uninitialized = Smi::FromInt(kUninitializedValue);
#ifdef DEBUG
  DCHECK(DataAt(kIrregexpLatin1TrampolineIndex).IsCode() ||
         DataAt(kIrregexpLatin1TrampolineIndex) == uninitialized);
  DCHECK(DataAt(kIrregexpUC16TrampolineIndex).IsCode() ||
         DataAt(kIrregexpUC16TrampolineIndex) == uninitialized);
  DCHECK(DataAt(kIrregexpLatin1CodeOrBytecodeIndex).IsCode() ||
         DataAt(kIrregexpLatin1CodeOrBytecodeIndex).IsByteArray() ||
         DataAt(kIrregexpLatin1CodeOrBytecodeIndex) == uninitialized);
  DCHECK(DataAt(kIrregexpUC16CodeOrBytecodeIndex).IsCode() ||
         DataAt(kIrregexpUC16CodeOrBytecodeIndex).IsByteArray() ||
         DataAt(kIrregexpUC16CodeOrBytecodeIndex) == uninitialized);
  DCHECK_IMPLIES(DataAt(kIrregexpLatin1TrampolineIndex) != uninitialized,
                 DataAt(kIrregexpLatin1CodeOrBytecodeIndex) != uninitialized);
  DCHECK_IMPLIES(DataAt(kIrregexpUC16TrampolineIndex) != uninitialized,
                 DataAt(kIrregexpUC16CodeOrBytecodeIndex) != uninitialized);
#endif  // DEBUG
  return DataAt(kIrregexpLatin1TrampolineIndex) != uninitialized ||
         DataAt(kIrregexpUC16TrampolineIndex) != uninitialized;
}

void JSRegExp::DiscardCompiledCodeForSerialization() {
  DCHECK(HasCompiledCode());
  Smi uninitialized = Smi::FromInt(kUninitializedValue);
  SetDataAt(kIrregexpLatin1TrampolineIndex, uninitialized);
  SetDataAt(kIrregexpUC16TrampolineIndex, uninitialized);
  SetDataAt(kIrregexpLatin1CodeOrBytecodeIndex, uninitialized);
  SetDataAt(kIrregexpUC16CodeOrBytecodeIndex, uninitialized);
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_JS_REGEXP_INL_H_
