// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

Debug = debug.Debug
var exception = null;

function listener(event, exec_state, event_data, data) {
  try {
    if (event == Debug.DebugEvent.Break) {
      var frame = exec_state.frame(0);
      assertEquals("N", frame.evaluate("n").value());
    }
  } catch(e) {
    exception = e;
    print(e, e.stack);
  }
};

Debug.setListener(listener);

(function foo () {
   var n = "N";
   return function bar() {
     eval("");
     debugger;
   };
})()();

assertNull(exception);

Debug.setListener(null);
