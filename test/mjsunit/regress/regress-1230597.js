// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function main() {
  for(var i=0; i<2; i++) {
    if(i==1) { }
    with ({}) {
      try {
        var07().foo = 1;
      } catch { }
    }
  }
  try {
    var10() = var08(1, ...foo, 2);
  } catch { }
}



%PrepareFunctionForOptimization(main);
main();
%OptimizeFunctionOnNextCall(main);
main();
