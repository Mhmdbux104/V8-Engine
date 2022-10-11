// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-fast-api

const fast_c_api = new d8.test.FastCAPI();
fast_c_api.clamp_compare_i32(true, 753801, -2147483650);
