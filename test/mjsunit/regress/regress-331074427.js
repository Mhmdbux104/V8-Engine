// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function should_throw_range_error() {
  const kMaxStringLength = (1 << 29) - 24;
  let long_string = '"' + new Array(kMaxStringLength - 2).join("x");
  String.prototype.link(long_string);
}

assertThrows(should_throw_range_error, RangeError, 'Invalid string length');
