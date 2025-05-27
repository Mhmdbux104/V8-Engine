// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const result = d8.serializer.serialize({
  get f() {
    async function f() {
      function g() {
        throw 1;
      }
      g[Symbol.dispose] = g;
      await using y = g;
    }
    return f();
  },
});

assertThrows(() => {
  d8.serializer.deserialize(result);
});
