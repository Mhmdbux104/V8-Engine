// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This is expected to produce too big a FixedArray, causing a fatal OOM.
array = Array(0x40000).fill(1.1);
args = Array(0x100 - 1).fill(array);
args.push(Array(0x40000 - 4).fill(2.2));
giant_array = Array.prototype.concat.apply([], args);
assertThrows(()=>giant_array.splice(giant_array.length, 0, 3.3, 3.3, 3.3));
