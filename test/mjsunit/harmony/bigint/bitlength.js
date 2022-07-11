// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-bigint-bitlength

assertEquals(0, BigInt.bitLength(0n));
assertEquals(1, BigInt.bitLength(1n));
assertEquals(2, BigInt.bitLength(2n));
assertEquals(4, BigInt.bitLength(10n));
assertEquals(64, BigInt.bitLength(0xFFFFFFFFFFFFFFFFn));
assertEquals(65, BigInt.bitLength(0x10000000000000000n));
assertEquals(1000, BigInt.bitLength(2n ** 999n));
assertEquals(4, BigInt.bitLength(-10n));

assertThrows(
  () => BigInt.bitLength(10), TypeError, 'Cannot convert 10 to a BigInt');
assertEquals(4, BigInt.bitLength("10"));
assertEquals(4, BigInt.bitLength({ valueOf: () => '10' }));
