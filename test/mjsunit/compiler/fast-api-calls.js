// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --turbo-fast-api-calls

const res = api.add_primitive(2,3);

function foo() {
  if (res != api.add_primitive(2,3)) throw "Different!";
}

for (let i = 0; i < 10000; ++i) {
  foo();
}
