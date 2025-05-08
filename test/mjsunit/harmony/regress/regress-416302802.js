// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --js-base-64

const shared_array_buffer = new SharedArrayBuffer();
const unit8_array = new Uint8Array(__v_17);
const result = unit8_array.setFromHex('666f6f626172');
