// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

(function SloppyBlockFunctionReDef() {
  assertEquals(undefined, kek);
  {
    function kek() { return 10; }
    assertEquals(10, kek());
    {
      function kek() {return 20; }
      assertEquals(20, kek());
    }
    assertEquals(10, kek());
  }
  assertEquals(20, kek());
})();

(function StrictBlockFunctionReDef() {
  'use strict';
  {
    function kek() { return 10; }
    assertEquals(10, kek());
    {
      function kek() {return 20; }
      assertEquals(20, kek());
    }
    assertEquals(10, kek());
  }
})();
