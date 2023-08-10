// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --shared-string-table --harmony-struct --allow-natives-syntax

'use strict';

(function TestUndefined() {
  const T = new SharedStructType(['foo']);
  assertSame(null, T.prototype);
  assertSame(null, Object.getPrototypeOf(new T()));
})();

(function TestNull() {
  const T = new SharedStructType(['foo'], undefined, null);
  assertSame(null, T.prototype);
  assertSame(null, Object.getPrototypeOf(new T()));
})();

(function TestSharedStruct() {
  const PT = new SharedStructType(['protoField']);
  const sharedProto = new PT();
  const T = new SharedStructType(['foo'], undefined, sharedProto);
  assertSame(sharedProto, T.prototype);
  assertSame(sharedProto, Object.getPrototypeOf(new T()));
})();

(function TestErrors() {
  for (let protoVal of [{}, [], 42, 4.2, 'foo']) {
    assertThrows(() => new SharedStructType(['x'], undefined, protoVal));
  }
})();
