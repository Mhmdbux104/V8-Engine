// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

assertTrue(%HasFastProperties(Uint8Array.prototype));
assertTrue(%HasFastProperties(Uint8Array.prototype.__proto__));

class FastBuffer extends Uint8Array {}

assertTrue(%HasFastProperties(Uint8Array.prototype));
assertTrue(%HasFastProperties(Uint8Array.prototype.__proto__));
