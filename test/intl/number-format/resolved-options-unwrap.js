// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let nf = Object.create(Intl.NumberFormat.prototype);
nf = Intl.NumberFormat.call(nf);
const val = Intl.NumberFormat.prototype.resolvedOptions.call(nf);

const base = new Intl.NumberFormat().resolvedOptions();
for (const k in val) {
  assertEquals(base[k], val[k]);
}
