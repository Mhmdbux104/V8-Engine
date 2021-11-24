// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

class X {
  static name = "name"
}

assertEquals({
  "value": "name",
  "writable": true,
  "enumerable": true,
  "configurable": true
}, Object.getOwnPropertyDescriptor(X, "name"));
