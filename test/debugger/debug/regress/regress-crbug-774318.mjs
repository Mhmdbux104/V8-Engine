// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Don't crash when we pause during initialization of for-of loop.
// Depending on the source position of the desugared for-of block scopes, we
// could get a missmatch between lexical scopes and runtime contexts at the
// pause position.

const { Debug } = debug;

assertThrows(() => {
  function listener(event, exec_state) {
    if (event == Debug.DebugEvent.Exception) {
      const scopeTypes = exec_state.frame().allScopes().map(scope => scope.scopeType());
      assertArrayEquals([
        debug.ScopeType.Block,
        debug.ScopeType.Local,
        debug.ScopeType.Module,
        debug.ScopeType.Script,
        debug.ScopeType.Global,
      ], scopeTypes);
    }
  }

  Debug.setBreakOnException();
  Debug.setListener(listener);

  for (const [x] of [undefined]) { }
  
}, TypeError);
