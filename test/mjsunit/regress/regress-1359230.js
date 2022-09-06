// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --fuzzing

function main() {
  let v0 = -1.7976931348623157e+308;
  const v2 = d8.serializer;
  const v4 = v2.serialize(v0);
  const v5 = new Uint8Array(v4);
  v5[2] = 73;
  const v7 = v2.deserialize(v4);
}
main();
