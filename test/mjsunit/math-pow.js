// Copyright 2010 the V8 project authors. All rights reserved.
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//     * Redistributions of source code must retain the above copyright
//       notice, this list of conditions and the following disclaimer.
//     * Redistributions in binary form must reproduce the above
//       copyright notice, this list of conditions and the following
//       disclaimer in the documentation and/or other materials provided
//       with the distribution.
//     * Neither the name of Google Inc. nor the names of its
//       contributors may be used to endorse or promote products derived
//       from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

// Flags: --allow-natives-syntax --turbofan
// Tests the special cases specified by ES 15.8.2.13

function test() {
  // Simple sanity check
  assertEquals(4, Math.pow(2, 2));
  assertEquals(2147483648, Math.pow(2, 31));
  assertEquals(0.25, Math.pow(2, -2));
  assertEquals(0.0625, Math.pow(2, -4));
  assertEquals(1, Math.pow(1, 100));
  assertEquals(0, Math.pow(0, 1000));

  // Spec tests
  assertEquals(NaN, Math.pow(2, NaN));
  assertEquals(NaN, Math.pow(+0, NaN));
  assertEquals(NaN, Math.pow(-0, NaN));
  assertEquals(NaN, Math.pow(Infinity, NaN));
  assertEquals(NaN, Math.pow(-Infinity, NaN));

  assertEquals(1, Math.pow(NaN, +0));
  assertEquals(1, Math.pow(NaN, -0));

  assertEquals(NaN, Math.pow(NaN, NaN));
  assertEquals(NaN, Math.pow(NaN, 2.2));
  assertEquals(NaN, Math.pow(NaN, 1));
  assertEquals(NaN, Math.pow(NaN, -1));
  assertEquals(NaN, Math.pow(NaN, -2.2));
  assertEquals(NaN, Math.pow(NaN, Infinity));
  assertEquals(NaN, Math.pow(NaN, -Infinity));

  assertEquals(Infinity, Math.pow(1.1, Infinity));
  assertEquals(Infinity, Math.pow(-1.1, Infinity));
  assertEquals(Infinity, Math.pow(2, Infinity));
  assertEquals(Infinity, Math.pow(-2, Infinity));

  // Because +0 == -0, we need to compare 1/{+,-}0 to {+,-}Infinity
  assertEquals(+Infinity, 1/Math.pow(1.1, -Infinity));
  assertEquals(+Infinity, 1/Math.pow(-1.1, -Infinity));
  assertEquals(+Infinity, 1/Math.pow(2, -Infinity));
  assertEquals(+Infinity, 1/Math.pow(-2, -Infinity));

  assertEquals(NaN, Math.pow(1, Infinity));
  assertEquals(NaN, Math.pow(1, -Infinity));
  assertEquals(NaN, Math.pow(-1, Infinity));
  assertEquals(NaN, Math.pow(-1, -Infinity));

  assertEquals(+0, Math.pow(0.1, Infinity));
  assertEquals(+0, Math.pow(-0.1, Infinity));
  assertEquals(+0, Math.pow(0.999, Infinity));
  assertEquals(+0, Math.pow(-0.999, Infinity));

  assertEquals(Infinity, Math.pow(0.1, -Infinity));
  assertEquals(Infinity, Math.pow(-0.1, -Infinity));
  assertEquals(Infinity, Math.pow(0.999, -Infinity));
  assertEquals(Infinity, Math.pow(-0.999, -Infinity));

  assertEquals(Infinity, Math.pow(Infinity, 0.1));
  assertEquals(Infinity, Math.pow(Infinity, 2));

  assertEquals(+Infinity, 1/Math.pow(Infinity, -0.1));
  assertEquals(+Infinity, 1/Math.pow(Infinity, -2));

  assertEquals(-Infinity, Math.pow(-Infinity, 3));
  assertEquals(-Infinity, Math.pow(-Infinity, 13));

  assertEquals(Infinity, Math.pow(-Infinity, 3.1));
  assertEquals(Infinity, Math.pow(-Infinity, 2));

  assertEquals(-Infinity, 1/Math.pow(-Infinity, -3));
  assertEquals(-Infinity, 1/Math.pow(-Infinity, -13));

  assertEquals(+Infinity, 1/Math.pow(-Infinity, -3.1));
  assertEquals(+Infinity, 1/Math.pow(-Infinity, -2));

  assertEquals(+Infinity, 1/Math.pow(+0, 1.1));
  assertEquals(+Infinity, 1/Math.pow(+0, 2));

  assertEquals(Infinity, Math.pow(+0, -1.1));
  assertEquals(Infinity, Math.pow(+0, -2));

  assertEquals(-Infinity, 1/Math.pow(-0, 3));
  assertEquals(-Infinity, 1/Math.pow(-0, 13));

  assertEquals(+Infinity, 1/Math.pow(-0, 3.1));
  assertEquals(+Infinity, 1/Math.pow(-0, 2));

  assertEquals(-Infinity, Math.pow(-0, -3));
  assertEquals(-Infinity, Math.pow(-0, -13));

  assertEquals(Infinity, Math.pow(-0, -3.1));
  assertEquals(Infinity, Math.pow(-0, -2));

  assertEquals(NaN, Math.pow(-0.00001, 1.1));
  assertEquals(NaN, Math.pow(-0.00001, -1.1));
  assertEquals(NaN, Math.pow(-1.1, 1.1));
  assertEquals(NaN, Math.pow(-1.1, -1.1));
  assertEquals(NaN, Math.pow(-2, 1.1));
  assertEquals(NaN, Math.pow(-2, -1.1));
  assertEquals(NaN, Math.pow(-1000, 1.1));
  assertEquals(NaN, Math.pow(-1000, -1.1));

  assertEquals(+Infinity, 1/Math.pow(-0, 0.5));
  assertEquals(+Infinity, 1/Math.pow(-0, 0.6));
  assertEquals(-Infinity, 1/Math.pow(-0, 1));
  assertEquals(-Infinity, 1/Math.pow(-0, 10000000001));

  assertEquals(+Infinity, Math.pow(-0, -0.5));
  assertEquals(+Infinity, Math.pow(-0, -0.6));
  assertEquals(-Infinity, Math.pow(-0, -1));
  assertEquals(-Infinity, Math.pow(-0, -10000000001));

  assertEquals(4, Math.pow(16, 0.5));
  assertEquals(NaN, Math.pow(-16, 0.5));
  assertEquals(0.25, Math.pow(16, -0.5));
  assertEquals(NaN, Math.pow(-16, -0.5));

  // Test detecting and converting integer value as double.
  assertEquals(8, Math.pow(2, Math.sqrt(9)));

  // Tests from Mozilla 15.8.2.13.
  assertEquals(2, Math.pow.length);
  assertEquals(NaN, Math.pow());
  assertEquals(1, Math.pow(null, null));
  assertEquals(NaN, Math.pow(void 0, void 0));
  assertEquals(1, Math.pow(true, false));
  assertEquals(0, Math.pow(false, true));
  assertEquals(Infinity, Math.pow(-Infinity, Infinity));
  assertEquals(0, Math.pow(-Infinity, -Infinity));
  assertEquals(1, Math.pow(0, 0));
  assertEquals(0, Math.pow(0, Infinity));
  assertEquals(NaN, Math.pow(NaN, 0.5));
  assertEquals(NaN, Math.pow(NaN, -0.5));

  // Tests from Sputnik S8.5_A13_T1.
  assertTrue(
      (1*((Math.pow(2,53))-1)*(Math.pow(2,-1074))) === 4.4501477170144023e-308);
  assertTrue(
      (1*(Math.pow(2,52))*(Math.pow(2,-1074))) === 2.2250738585072014e-308);
  assertTrue(
      (-1*(Math.pow(2,52))*(Math.pow(2,-1074))) === -2.2250738585072014e-308);
}

%PrepareFunctionForOptimization(test);
test();
test();
%OptimizeFunctionOnNextCall(test);
test();

test_cases = [
    // Test cases from the function test above.
    // The correctness of Math.pow(constant, constant) is confirmed.
    // Further check the result when pow is expanded by TurboFan.
    [2,  2, Math.pow(2, 2)],
    [2,  31, Math.pow(2, 31)],
    [2,  -2, Math.pow(2, -2)],
    [2,  -4, Math.pow(2, -4)],
    [1,  100, Math.pow(1, 100)],
    [0,  1000, Math.pow(0, 1000)],
    [2,  NaN, Math.pow(2, NaN)],
    [+0,  NaN, Math.pow(+0, NaN)],
    [-0,  NaN, Math.pow(-0, NaN)],
    [Infinity,  NaN, Math.pow(Infinity, NaN)],
    [-Infinity,  NaN, Math.pow(-Infinity, NaN)],
    [NaN,  +0, Math.pow(NaN, +0)],
    [NaN,  -0, Math.pow(NaN, -0)],
    [NaN,  NaN, Math.pow(NaN, NaN)],
    [NaN,  2.2, Math.pow(NaN, 2.2)],
    [NaN,  1, Math.pow(NaN, 1)],
    [NaN,  -1, Math.pow(NaN, -1)],
    [NaN,  -2.2, Math.pow(NaN, -2.2)],
    [NaN,  Infinity, Math.pow(NaN, Infinity)],
    [NaN,  -Infinity, Math.pow(NaN, -Infinity)],
    [1.1,  Infinity, Math.pow(1.1, Infinity)],
    [-1.1,  Infinity, Math.pow(-1.1, Infinity)],
    [2,  Infinity, Math.pow(2, Infinity)],
    [-2,  Infinity, Math.pow(-2, Infinity)],
    [1.1,  -Infinity, Math.pow(1.1, -Infinity)],
    [-1.1,  -Infinity, Math.pow(-1.1, -Infinity)],
    [2,  -Infinity, Math.pow(2, -Infinity)],
    [-2,  -Infinity, Math.pow(-2, -Infinity)],
    [1,  Infinity, Math.pow(1, Infinity)],
    [1,  -Infinity, Math.pow(1, -Infinity)],
    [-1,  Infinity, Math.pow(-1, Infinity)],
    [-1,  -Infinity, Math.pow(-1, -Infinity)],
    [0.1,  Infinity, Math.pow(0.1, Infinity)],
    [-0.1,  Infinity, Math.pow(-0.1, Infinity)],
    [0.999,  Infinity, Math.pow(0.999, Infinity)],
    [-0.999,  Infinity, Math.pow(-0.999, Infinity)],
    [0.1,  -Infinity, Math.pow(0.1, -Infinity)],
    [-0.1,  -Infinity, Math.pow(-0.1, -Infinity)],
    [0.999,  -Infinity, Math.pow(0.999, -Infinity)],
    [-0.999,  -Infinity, Math.pow(-0.999, -Infinity)],
    [Infinity,  0.1, Math.pow(Infinity, 0.1)],
    [Infinity,  2, Math.pow(Infinity, 2)],
    [Infinity,  -0.1, Math.pow(Infinity, -0.1)],
    [Infinity,  -2, Math.pow(Infinity, -2)],
    [-Infinity,  3, Math.pow(-Infinity, 3)],
    [-Infinity,  13, Math.pow(-Infinity, 13)],
    [-Infinity,  3.1, Math.pow(-Infinity, 3.1)],
    [-Infinity,  2, Math.pow(-Infinity, 2)],
    [-Infinity,  -3, Math.pow(-Infinity, -3)],
    [-Infinity,  -13, Math.pow(-Infinity, -13)],
    [-Infinity,  -3.1, Math.pow(-Infinity, -3.1)],
    [-Infinity,  -2, Math.pow(-Infinity, -2)],
    [+0,  1.1, Math.pow(+0, 1.1)],
    [+0,  2, Math.pow(+0, 2)],
    [+0,  -1.1, Math.pow(+0, -1.1)],
    [+0,  -2, Math.pow(+0, -2)],
    [-0,  3, Math.pow(-0, 3)],
    [-0,  13, Math.pow(-0, 13)],
    [-0,  3.1, Math.pow(-0, 3.1)],
    [-0,  2, Math.pow(-0, 2)],
    [-0,  -3, Math.pow(-0, -3)],
    [-0,  -13, Math.pow(-0, -13)],
    [-0,  -3.1, Math.pow(-0, -3.1)],
    [-0,  -2, Math.pow(-0, -2)],
    [-0.00001,  1.1, Math.pow(-0.00001, 1.1)],
    [-0.00001,  -1.1, Math.pow(-0.00001, -1.1)],
    [-1.1,  1.1, Math.pow(-1.1, 1.1)],
    [-1.1,  -1.1, Math.pow(-1.1, -1.1)],
    [-2,  1.1, Math.pow(-2, 1.1)],
    [-2,  -1.1, Math.pow(-2, -1.1)],
    [-1000,  1.1, Math.pow(-1000, 1.1)],
    [-1000,  -1.1, Math.pow(-1000, -1.1)],
    [-0,  0.5, Math.pow(-0, 0.5)],
    [-0,  0.6, Math.pow(-0, 0.6)],
    [-0,  1, Math.pow(-0, 1)],
    [-0,  10000000001, Math.pow(-0, 10000000001)],
    [-0,  -0.5, Math.pow(-0, -0.5)],
    [-0,  -0.6, Math.pow(-0, -0.6)],
    [-0,  -1, Math.pow(-0, -1)],
    [-0,  -10000000001, Math.pow(-0, -10000000001)],
    [16,  0.5, Math.pow(16, 0.5)],
    [-16,  0.5, Math.pow(-16, 0.5)],
    [16,  -0.5, Math.pow(16, -0.5)],
    [-16,  -0.5, Math.pow(-16, -0.5)],
    [2,  Math.sqrt(9), Math.pow(2, Math.sqrt(9))],
    [null,  null, Math.pow(null, null)],
    [void 0,  void 0, Math.pow(void 0, void 0)],
    [true,  false, Math.pow(true, false)],
    [false,  true, Math.pow(false, true)],
    [-Infinity,  Infinity, Math.pow(-Infinity, Infinity)],
    [-Infinity,  -Infinity, Math.pow(-Infinity, -Infinity)],
    [0,  0, Math.pow(0, 0)],
    [0,  Infinity, Math.pow(0, Infinity)],
    [NaN,  0.5, Math.pow(NaN, 0.5)],
    [NaN,  -0.5, Math.pow(NaN, -0.5)],
    [1, NaN, NaN],

    // Addtional tests on consistency of double results.
    [5, 42, Math.pow(5, 42)],
    [17, 52, Math.pow(17, 52)],
    [376.76522764377296, 10, Math.pow(376.76522764377296, 10)],
    [53.70901164133102, 50.0, Math.pow(53.70901164133102, 50.0)],
    [11, 114, Math.pow(11, 114)],
 ]

function test_optimized(base, exp, expected_result) {
  var result = Math.pow(base, exp);
  assertEquals(result, expected_result);
  return result;
}

%PrepareFunctionForOptimization(test_optimized);
test_optimized(1, 2, Math.pow(1, 2));
%OptimizeFunctionOnNextCall(test_optimized);
test_cases.forEach((testcase)=>{
  test_optimized(testcase[0], testcase[1], testcase[2]);
});

// Tests from Sputnik S8.5_A13_T1.
assertTrue(
    (1*((test_optimized(2,53,Math.pow(2,53)))-1)*(test_optimized(2,-1074, Math.pow(2, -1074)))) === 4.4501477170144023e-308);
assertTrue(
    (1*(test_optimized(2,52, Math.pow(2,52)))*(test_optimized(2,-1074, Math.pow(2, -1074)))) === 2.2250738585072014e-308);
assertTrue(
    (-1*(test_optimized(2,52, Math.pow(2,52))*(test_optimized(2,-1074, Math.pow(2, -1074)))) === -2.2250738585072014e-308));

assertOptimized(test_optimized);
