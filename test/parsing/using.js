// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

{
  using x = { [Symbol.dispose]() {console.log(42);} };
  using y = { [Symbol.dispose]() {console.log(43);} };
  let b = 2;
}
