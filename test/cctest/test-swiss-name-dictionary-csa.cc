// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/codegen/code-stub-assembler.h"
#include "src/init/v8.h"
#include "src/objects/objects-inl.h"
#include "src/objects/swiss-name-dictionary-inl.h"
#include "test/cctest/cctest.h"
#include "test/cctest/compiler/code-assembler-tester.h"
#include "test/cctest/compiler/function-tester.h"
#include "test/cctest/test-swiss-name-dictionary-shared-tests.h"

namespace v8 {
namespace internal {
namespace test_swiss_hash_table {

// This is needed to prevent a warning about a potentially missing template
// instance. The actual instantiation is done in
// test-swiss-name-dictionary-infra.cc.
extern template class TestSequence<CSATestRunner>;

// Executes the tests defined in test-swiss-hash-table-shared.h as if they were
// defined in this file, using the CSATestRunner. See comments in
// test-swiss-hash-table-shared.h and in swiss-name-dictionary-infra.h for
// details.
const char kCSATestFileName[] = __FILE__;
SharedSwissTableTests<CSATestRunner, kCSATestFileName> execute_shared_tests_csa;

}  // namespace test_swiss_hash_table
}  // namespace internal
}  // namespace v8
