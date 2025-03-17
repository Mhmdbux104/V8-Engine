// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-externalize-string --js-base-64

(function TestBase64FromHexWithLongInputs() {
  var arr_16 = Uint8Array.fromHex('666f6f6261726172');
  assertSame('102,111,111,98,97,114,97,114', arr_16.join(','));

  var arr_24 = Uint8Array.fromHex('666f6f6261726172666f6f62');
  assertSame('102,111,111,98,97,114,97,114,102,111,111,98', arr_24.join(','));

  var arr_32 = Uint8Array.fromHex('666f6f6261726172666f6f62617261ff');
  assertSame(
      '102,111,111,98,97,114,97,114,102,111,111,98,97,114,97,255',
      arr_32.join(','));

 assertThrows(() => Uint8Array.fromHex('666f6f62617261a^'), SyntaxError);
 assertThrows(() => Uint8Array.fromHex('666f6f6261726172666f6fa^'), SyntaxError);
 assertThrows(() => Uint8Array.fromHex('666f6f6261726172666f6f62617261a^'), SyntaxError);
})();
