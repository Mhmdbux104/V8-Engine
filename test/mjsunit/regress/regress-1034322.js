// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax --stack-size=103

function v0() {
  try { v1(); } catch {}
  try { undefined[null] = null; } catch {}
}

function v1() { while (!v0()) {} }

%PrepareFunctionForOptimization(v0);
%PrepareFunctionForOptimization(v1);

v0();
