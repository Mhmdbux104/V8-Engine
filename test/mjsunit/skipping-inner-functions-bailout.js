// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-preparser-scope-analysis

// Tests for cases where PreParser must bail out of creating data for skipping
// inner functions, since it cannot replicate the Scope structure created by
// Parser.

function TestBailoutBecauseOfEvalInArrowParams() {
  let f = (
      a = function() {},
      b = eval('')
      ) => 0
  f();

  function not_skippable() { }
}

TestBailoutBecauseOfEvalInArrowParams();

function TestBailoutBecauseOfEvalInParams() {
  function f(
      a = function() {},
      b = eval('')
      ) {
    function not_skippable() { }
  }
  f();

  function not_skippable_either() { }
}

TestBailoutBecauseOfEvalInParams();
