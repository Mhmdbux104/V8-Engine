// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// To test error message contains Number.prototype.toLocaleString
Math.PI.toLocaleString('en', { style: 'unit', unit: 'son'});
