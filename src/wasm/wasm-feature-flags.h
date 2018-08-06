// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_FEATURE_FLAGS_H_
#define V8_WASM_WASM_FEATURE_FLAGS_H_

#define FOREACH_WASM_FEATURE_FLAG(V)                                   \
  V(mv, "multi-value support", false)                                  \
  V(eh, "exception handling opcodes", false)                           \
  V(se, "sign extension opcodes", true)                                \
  V(sat_f2i_conversions, "saturating float conversion opcodes", false) \
  V(threads, "thread opcodes", false)                                  \
  V(simd, "SIMD opcodes", false)                                       \
  V(anyref, "anyref opcodes", false)                                   \
  V(mut_global, "import/export mutable global support", true)

#endif  // V8_WASM_WASM_FEATURE_FLAGS_H_
