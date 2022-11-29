// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Don't crash when we pause during initialization of for-of loop.
// Depending on the source position of the desugared for-of block scopes, we
// could get a missmatch between lexical scopes and runtime contexts at the
// pause position.

const { Debug } = debug;

Debug.setListener(() => {});

function repro() {
  for (let [a, b = eval('debugger')] of [[0]]) {
    function f() { return a };
  }
}

repro();
