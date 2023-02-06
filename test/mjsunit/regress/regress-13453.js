// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//

// ECMAScript specs 13.15.2
// A ReferenceError should be thrown if 'lhs' is unresolvable in strict mode.

assertThrows("'use strict'; x = this.x = 0;", ReferenceError, 'x is not defined');

function f() {
  "use strict";
  x = this.x = 0;
}
assertThrows(f, ReferenceError, 'x is not defined');
