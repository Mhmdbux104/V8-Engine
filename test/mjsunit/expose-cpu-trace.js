// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --expose-cpu-trace-as=cpu_trace_fn

const [markerFn1, markerAddr1, A, markerAddr2] = cpu_trace_fn();
assertTrue(markerAddr1 > 0n);
assertTrue(markerAddr2 > 0n);
assertEquals(typeof markerAddr1, "bigint");
assertEquals(typeof markerAddr2, "bigint");

markerFn1();
markerFn1();
