// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.


// Test memory leak of ICU-21419

assertThrows(() => {let l = new Intl.Locale("s-yU")}, RangeError);
