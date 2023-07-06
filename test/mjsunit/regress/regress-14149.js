// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

eval("function huge(a" + ",a".repeat(32767) + "){}");
assertEquals(32768, huge.length);
