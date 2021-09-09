// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_STRING_COMPARATOR_H_
#define V8_OBJECTS_STRING_COMPARATOR_H_

#include "src/common/globals.h"
#include "src/utils/utils.h"

namespace v8 {
namespace internal {

class SharedStringAccessGuardIfNeeded;
class String;

// Compares two strings for equality. Strings may be of arbitrary form, in
// particular they may be non-flat (and will not be flattened by this
// operation).
class StringComparator : public AllStatic {
 public:
  static bool Equals(String string_1, String string_2,
                     const SharedStringAccessGuardIfNeeded& access_guard);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_OBJECTS_STRING_COMPARATOR_H_
