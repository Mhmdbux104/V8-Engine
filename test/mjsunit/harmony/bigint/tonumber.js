// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-bigint --no-opt

function Check(bigint, number) {
  if (typeof number === "string") {
    var number_string = number;
    number = Number(number_string);
    assertEquals("0x" + number.toString(16), number_string);
  }
  assertEquals(Number(bigint), number);
}

// Values in Smi range.
Check(0n, 0);
Check(1n, 1);
Check(-1n, -1);

// Values in double range.
Check(0x123456789n, 0x123456789);
Check(-0x12345678901n, -0x12345678901);
Check(0xfffffffffffffn, "0xfffffffffffff");    // 52 bits.
Check(0x1fffffffffffffn, "0x1fffffffffffff");  // 53 bits.
Check(0x3fffffffffffffn, "0x40000000000000");  // 54 bits, rounding up.
Check(0x3ffffffffffffen, "0x3ffffffffffffe");  // 54 bits, rounding down.
Check(0x7ffffffffffffdn, "0x7ffffffffffffc");  // 55 bits, rounding down.
Check(0x7ffffffffffffen, "0x80000000000000");  // 55 bits, tie to even.
Check(0x7fffffffffffffn, "0x80000000000000");  // 55 bits, rounding up.
Check(0x1ffff0000ffff0000n, "0x1ffff0000ffff0000");  // 65 bits.

// Values near infinity.
Check(1n << 1024n, Infinity);
Check(-1n << 1024n, -Infinity);
Check(1n << 1023n, 8.98846567431158e+307);
Check((1n << 1024n) - (1n << 972n), 1.7976931348623155e+308);
Check((1n << 1024n) - (1n << 971n), 1.7976931348623157e+308);
Check((1n << 1024n) - (1n << 970n), Infinity);  // Rounding up overflows.
