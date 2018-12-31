// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Tests if class declarations in parameter list are correctly handled.
function v_2(
v_3 = class v_4 {
    get [[] = ';']() { }
}
) { }
v_2();
