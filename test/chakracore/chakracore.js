// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

(function() {
  let nop = function() {};
  this.WScript = new Proxy({}, {
    get(target, name) {
      switch (name) {
        case 'Arguments':
          return [];
        case 'Attach':
          return nop;
        case 'Echo':
          return print;
        case 'Detach':
          return nop;
        case 'LoadScriptFile':
          return nop;;
        case 'Quit':
          return quit;
        default:
          return undefined;
      }
    }
  });
})();