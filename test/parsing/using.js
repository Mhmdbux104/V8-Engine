// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

{
  let b = 5;
  using a = 42;
  const c = [1, 2, 3];
  using d = 43;

  console.log(b + a);
}
