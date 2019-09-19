// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_REGEXP_REGEXP_BYTECODE_PEEPHOLE_H_
#define V8_REGEXP_REGEXP_BYTECODE_PEEPHOLE_H_

#include "src/objects/fixed-array.h"
#include "src/zone/zone-containers.h"
#include "src/zone/zone.h"

namespace v8 {
namespace internal {

class RegExpBytecodePeepholeOptimization : public AllStatic {
 public:
  static Handle<ByteArray> OptimizeBytecode(Isolate* isolate, Zone* zone,
                                            Handle<String> source,
                                            const byte* bytecode, int length,
                                            ZoneMap<int, int>* label_positions,
                                            ZoneMap<int, int>* jump_targets);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_REGEXP_REGEXP_BYTECODE_PEEPHOLE_H_
