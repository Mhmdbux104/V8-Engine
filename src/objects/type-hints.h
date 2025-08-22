// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_TYPE_HINTS_H_
#define V8_OBJECTS_TYPE_HINTS_H_

#include <stdint.h>

#include <iosfwd>

#include "src/base/flags.h"

namespace v8 {
namespace internal {

// Type hints for an binary operation.
enum class BinaryOperationHint : uint8_t {
  kNone,
  kSignedSmall,
  kSignedSmallInputs,
  kAdditiveSafeInteger,
  kNumber,
  kNumberOrOddball,
  kString,
  kStringOrStringWrapper,
  kBigInt,
  kBigInt64,
  kAny
};

inline size_t hash_value(BinaryOperationHint hint) {
  return static_cast<unsigned>(hint);
}

std::ostream& operator<<(std::ostream&, BinaryOperationHint);

// Type hints for an compare operation.
enum class CompareOperationHint : uint8_t {
  kNone,
  kSignedSmall,
  kNumber,
  kNumberOrBoolean,
  kNumberOrOddball,
  kInternalizedString,
  kString,
  kSymbol,
  kBigInt,
  kBigInt64,
  kReceiver,
  kReceiverOrNullOrUndefined,
  kStringOrOddball,
  kAny
};

inline size_t hash_value(CompareOperationHint hint) {
  return static_cast<unsigned>(hint);
}

std::ostream& operator<<(std::ostream&, CompareOperationHint);

// Type hints for for..in statements.
enum class ForInHint : uint8_t {
  kNone,
  kEnumCacheKeysAndIndices,
  kEnumCacheKeys,
  kAny
};

std::ostream& operator<<(std::ostream&, ForInHint);

// TODO(ishell): make it an enum class.
enum StringAddFlags {
  // Omit both parameter checks.
  STRING_ADD_CHECK_NONE,
  // Convert parameters when check fails (instead of throwing an exception).
  STRING_ADD_CONVERT_LEFT,
  STRING_ADD_CONVERT_RIGHT,
};

std::ostream& operator<<(std::ostream& os, const StringAddFlags& flags);

// Type hint for Inline Cache.
enum class InlineCacheHint : uint8_t {
  kNone,
  kLoadICInObjectNonDoubleField,
  kLoadICInObjectNonDoubleField0,
  kLoadICInObjectNonDoubleField1,
  kLoadICInObjectNonDoubleField2,
  kLoadICInObjectNonDoubleField3,
  kLoadICInObjectNonDoubleField4,
  kLoadICInObjectNonDoubleField5,
  kLoadICInObjectNonDoubleField6,
  kLoadICInObjectNonDoubleField7,
  kLoadICOutOfObjectNonDoubleField,
  kLoadICOutOfObjectNonDoubleField0,
  kLoadICOutOfObjectNonDoubleField1,
  kLoadICOutOfObjectNonDoubleField2,
  kLoadICOutOfObjectNonDoubleField3,
  kLoadICDoubleField,
  kLoadICConstantFromPrototype,
  kLoadICPolymorphicField,
  // kLoadICGeneric is used for ICs that are not specialized for a specific
  // handler, including monomorphic ICs excluding the above, polymorphic ICs,
  // and megamorphic ICs.
  kLoadICGeneric,
  kFirstLoadICHint = kLoadICInObjectNonDoubleField,
  kLastLoadICHint = kLoadICGeneric,
  kFirstLoadICFieldHint = kLoadICInObjectNonDoubleField,
  kLastLoadICFieldHint = kLoadICDoubleField
};

}  // namespace internal
}  // namespace v8

#endif  // V8_OBJECTS_TYPE_HINTS_H_
