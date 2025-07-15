// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags:

const arr = [undefined, -4294967297];
assertTrue(arr.includes(undefined, +arr));
