// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

Debug = debug.Debug;

let exceptionThrown = false;
let listenerCalled = false;
function listener(event, exec_state, event_data, data) {
  if (event != Debug.DebugEvent.Break) return;
  try {
    listenerCalled = true;
    const source_line = exec_state.frame(0).sourceLineText();
    // We consider this test as succesfull if we pause right on
    // send Debugger.pause command.
    assertTrue(source_line.includes('send(message)'));
  } catch (e) {
    exceptionThrown = e;
  }
}

var Debug = debug.Debug;
Debug.setListener(listener);
// Otherwise debugger wrapper will ignore pause inside test-api.js.
Debug.thisScriptId = -1;
Debug.pause();

assertFalse(exceptionThrown, 'exception in listener');
assertTrue(listenerCalled);
