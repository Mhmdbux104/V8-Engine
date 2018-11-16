// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This is used to implement FAIL_PHASE_ONLY statusfile flag, which disables a
// check on some tests that fail to generate SyntaxError exception while parsing
// the code and instead only generate it while executing the code.
$DONOTEVALUATE = () => {};
