// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --maglev --no-stress-opt --no-always-turbofan
// Flags: --no-always-use-string-forwarding-table

let internalized1234 = "1234123412341234";
let nonInternalized1234 = "1234" + "1234" + "1234" + "1234";
let thin1234 = %ConstructThinString( "1234" + "1234" + "1234" + "1234");


assertEquals(internalized1234, nonInternalized1234);
assertTrue(1234123412341234 == nonInternalized1234);
assertFalse(%HaveSameMap(internalized1234, nonInternalized1234));
assertFalse(%HaveSameMap(internalized1234, thin1234));

function foo(x,y) {
  if (x == y) {
    return 1;
  }
  return 0;
}
%PrepareFunctionForOptimization(foo);
// Warm up with internalized strings
assertEquals(0, foo("1","2"));
assertEquals(1, foo("2", "2"));
assertEquals(1, foo(internalized1234, internalized1234));
%OptimizeMaglevOnNextCall(foo);
assertEquals(0, foo("1", "2"));
assertEquals(1, foo("1", "1"));
assertTrue(isMaglevved(foo));
assertEquals(1, foo(internalized1234, 1234123412341234));
assertEquals(1, foo(internalized1234, "1234123412341234"));
assertEquals(1, foo(nonInternalized1234, "1234123412341234"));
assertUnoptimized(foo);

function bar(x,y) {
  if (x != y) {
    return 0;
  }
  return 1;
}
%PrepareFunctionForOptimization(bar);
// Warm up with internalized strings
assertEquals(0, bar("1","2"));
assertEquals(1, bar("2", "2"));
assertEquals(1, bar(internalized1234, internalized1234));
%OptimizeMaglevOnNextCall(bar);
assertEquals(0, bar("1", "2"));
assertEquals(1, bar("1", "1"));
assertTrue(isMaglevved(bar));
assertEquals(1, bar(internalized1234, 1234123412341234));
assertEquals(1, bar(internalized1234, "1234123412341234"));
assertUnoptimized(bar);
