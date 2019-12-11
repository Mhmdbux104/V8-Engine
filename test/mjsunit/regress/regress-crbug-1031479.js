// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --interrupt-budget=200 --stack-size=200 --budget-for-feedback-vector-allocation=100

var i = 0;
function main() {
function v0() {
   function v10(a) {
        i++;
        var cur_i = i;
        try {
            // This triggers the use of old closure that was installed in the
            // earlier invocation of v10 and causes an infinite recursion. At
            // some point we throw from here.
            [].e = 1;

            // We also throw when the new closure is on the stack to trigger a
            // OSR on the new closure
            if (cur_i == 2) throw 1;
        } catch(v22) {
            // This loop triggers OSR.
            for (const v24 in "c19rXGEC2E") {
            }
        }
   }
   const v25 = v10(1);
   // We install v10's closure here. The bytecode for v10 gets flushed when we
   // allocate large ArrayBuffers.
   const v21 = Object.defineProperty([].__proto__,"e",{set:v10});
}
const v26 = v0();
// Causes multiple GCs which flushes the bytecode for both v0 and v10. This
// resets the ClosureFeedbackCellArray on v0. Hence the v10 closures created
// by v0 after this point doesn't share the same feedback cell.
for (let v30 = 0; v30 < 9; v30++) {
    const v33 = new ArrayBuffer(1073741824);
}
assertThrows(v0, TypeError);
}
main();
