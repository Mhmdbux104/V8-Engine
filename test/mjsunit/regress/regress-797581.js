// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --harmony-dynamic-import

function AssertSyntaxErrorInModule(filename, token) {
  let caught_error;

  function SetError(e) {
    caught_error = e;
  }

  import(filename).catch(SetError);
  %RunMicrotasks();

  assertTrue(caught_error instanceof SyntaxError);
  assertEquals("Unexpected token " + token, caught_error.message);
}

AssertSyntaxErrorInModule("modules-skip-regress-797581-1.js", ")");
AssertSyntaxErrorInModule("modules-skip-regress-797581-2.js", ")");
AssertSyntaxErrorInModule("modules-skip-regress-797581-3.js", "...");
AssertSyntaxErrorInModule("modules-skip-regress-797581-4.js", ",");
