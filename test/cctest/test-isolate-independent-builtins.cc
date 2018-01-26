// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/cctest/cctest.h"

#include "src/assembler.h"
#include "src/handles-inl.h"
#include "src/isolate.h"
#include "src/snapshot/snapshot.h"

namespace v8 {
namespace internal {
namespace test_isolate_independent_builtins {

TEST(VerifyBuiltinsIsolateIndependence) {
  Isolate* isolate = CcTest::i_isolate();
  HandleScope handle_scope(isolate);

  const int mode_mask = RelocInfo::kCodeTargetMask |
                        RelocInfo::ModeMask(RelocInfo::EMBEDDED_OBJECT) |
                        RelocInfo::ModeMask(RelocInfo::EXTERNAL_REFERENCE) |
                        RelocInfo::ModeMask(RelocInfo::RUNTIME_ENTRY) |
                        RelocInfo::ModeMask(RelocInfo::WASM_CALL);

  constexpr bool kVerbose = false;
  bool found_mismatch = false;
  for (int i = 0; i < Builtins::builtin_count; i++) {
    Code* code = isolate->builtins()->builtin(i);

    // Make sure the builtin is deserialized.
    if (code->builtin_index() == Builtins::kDeserializeLazy &&
        Builtins::IsLazy(i)) {
      code = Snapshot::DeserializeBuiltin(isolate, i);
    }

    if (kVerbose) {
      printf("%s %s\n", Builtins::KindNameOf(i), isolate->builtins()->name(i));
    }

    bool is_isolate_independent = true;
    for (RelocIterator it(code, mode_mask); !it.done(); it.next()) {
      is_isolate_independent = false;

#ifdef ENABLE_DISASSEMBLER
      if (kVerbose) {
        RelocInfo::Mode mode = it.rinfo()->rmode();
        printf("  %s\n", RelocInfo::RelocModeName(mode));
      }
#endif
    }

    const bool expected_result = Builtins::IsIsolateIndependent(i);
    if (is_isolate_independent != expected_result) {
      found_mismatch = true;
      printf("%s %s expected: %d, is: %d\n", Builtins::KindNameOf(i),
             isolate->builtins()->name(i), expected_result,
             is_isolate_independent);
    }
  }

  CHECK(!found_mismatch);
}

}  // namespace test_isolate_independent_builtins
}  // namespace internal
}  // namespace v8
