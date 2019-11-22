// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --harmony-dynamic-import --harmony-top-level-await

let caught = false;
await import('modules-skip-regress-v8-9970-b.mjs').catch(() => {
  caught = true;
})

assertTrue(caught);
