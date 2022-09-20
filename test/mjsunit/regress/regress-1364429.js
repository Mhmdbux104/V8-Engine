// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file

const v4 = d8.serializer.serialize(-2147483648n);
const v5 = new Uint8Array(v4);
const v7 = v4[3];
const v8 = v7 ^ 1;
v5[3] = v8;
try {
  const v9 = d8.serializer.deserialize(v4);
  const v10 = ~v9;
} catch(e) {

}
