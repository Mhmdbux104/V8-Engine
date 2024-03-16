// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// MODULE
//
// Flags: --no-harmony-import-assertions --no-harmony-import-attributes

import "foo" assert { type: "json" }
