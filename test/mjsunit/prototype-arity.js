// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

const types = [
  [Object, "{}"],
  [String, "\"abc\""],
  [RegExp, "/abc/"],
  [WeakMap, "(new WeakMap)"],
  [WeakSet, "(new WeakSet)"],
  [Function, "(function f() {return 1})"],
  [Array, "[1,2,3, {}]"],
];

const callTemplate = () => {
  function f() {
    return constr_exp.propCall(args)
  }
  f();
  f();
  %OptimizeFunctionOnNextCall(f);
  f();
}

const mkCall = (constr_exp, propCall) => {
  const arrowFunction = callTemplate.toString().replace("constr_exp", constr_exp).replace("propCall", propCall).replace("args", "");
  return `(${arrowFunction})();`;
}

for ([type, constr_exp, blacklist] of types) {
  for (const f of Object.getOwnPropertyNames(type.prototype)) {
    if (f.startsWith("__")) continue;
    try {
      if ((typeof type.prototype[f]) != "function") continue;
      eval(mkCall(constr_exp, f));
    } catch (err) {
      // Exceptions are OK.
      continue;
    }
  }
}
