// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --fuzzing

function main() {
  let v0 = -1.7976931348623157e+308;
  const v4 = d8.serializer.serialize(v0);
  const v5 = new Uint8Array(v4);
  v5[2] = 73;
  try {
    d8.serializer.deserialize(v4);
  } finally { }
}
main();
