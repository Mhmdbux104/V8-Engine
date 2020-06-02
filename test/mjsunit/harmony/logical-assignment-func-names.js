// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-logical-assignment

{
  let x = null;
  x ??= function() {};

  assertEquals("x", x.name);
}


{
  let x = true;
  x &&= function() {};

  assertEquals("x", x.name);
}

{
  let x = false;
  x ||= function() {};

  assertEquals("x", x.name);
}
