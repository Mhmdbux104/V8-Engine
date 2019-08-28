// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_EXECUTION_FAST_PATH_PROTECTOR_H_
#define V8_EXECUTION_FAST_PATH_PROTECTOR_H_

#include "src/handles/handles.h"

namespace v8 {
namespace internal {

class FastPathProtector {
 public:
  static const int kProtectorValid = 1;
  static const int kProtectorInvalid = 0;

#define DECLARED_PROTECTORS(V) V(RegExpSpeciesLookupChain, regexp_species)

#define DECLARE_PROTECTOR(name, unused_cell)    \
  static inline bool Is##name##ProtectorIntact( \
      Handle<NativeContext> native_context);    \
  static void Invalidate##name##Protector(      \
      Isolate* isolate, Handle<NativeContext> native_context);
  DECLARED_PROTECTORS(DECLARE_PROTECTOR)
#undef DECLARE_PROTECTOR
};

}  // namespace internal
}  // namespace v8

#endif  // V8_EXECUTION_FAST_PATH_PROTECTOR_H_
