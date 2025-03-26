// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --js-staging
// Flags: --experimental-wasm-rab-integration

'use strict';

d8.file.execute('test/mjsunit/wasm/resizable-buffer-helpers/shared-array-push-pop-shift-unshift-splice-helpers.js');

TestSharedArrayPushPopShiftUnshiftSplice(12, 12);
