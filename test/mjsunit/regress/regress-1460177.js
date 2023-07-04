// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

__v_5 = '{"-10":0.1, "9998":0.4, ';
for (var __v_6 = 1; __v_6 < 9999; __v_6++) {
  __v_5 += '"' + __v_6 + '":0.2, ';
}
try {
  __v_7 = JSON.parse(__v_5);
} catch (e) {
}
