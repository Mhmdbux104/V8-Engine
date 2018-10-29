// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let b = [1.1, 2.2, 3.3];
b.includes(0, { toString: () => b.length = 0 });
