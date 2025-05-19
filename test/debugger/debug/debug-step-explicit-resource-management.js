// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

Debug = debug.Debug

var exception = null;
var break_count = 0;

function listener(event, exec_state, event_data, data) {
  if (event != Debug.DebugEvent.Break) return;
  try {
    print(event_data.sourceLineText());
    assertTrue(
        event_data.sourceLineText().indexOf(`Break ${break_count++}`) > 0);
    exec_state.prepareStep(Debug.StepAction.StepInto);
  } catch (e) {
    exception = e;
  }
};

// Add the debug event listener.
Debug.setListener(listener);

// Test debug event for break point.
function f() {
  let a = 1;  // Break 21
  {
    using b = {  // Break 2
      value: 2,
      [Symbol.dispose]() {
        return 42;  // Break 5
      }
    };
    using c = {  // Break 3
      value: 3,
      [Symbol.dispose]() {
        return 43;  // Break 4
      }
    };
  }
  let d = 4;  // Break 6
};

// Set a breakpoint on the for statement (line 1).
bp1 = Debug.setBreakPoint(f, 1);

f();
Debug.setListener(null);
