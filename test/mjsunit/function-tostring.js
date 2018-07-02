
// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-function-tostring

function getSource(function_type, whitespace_count) {
  return function_type + " a" + " ".repeat(whitespace_count) +
    "() { return undefined; }";
}

function generateFunction(function_type, whitespace_count) {
  return eval(getSource(function_type, whitespace_count) + 'a;');
}

for (function_type of ['function', 'function*', 'async function',
                       'async function*']) {
  // For functions with function_token_offset <= 65534, function.toString()
  // should produce the exact same string as the source.
  assertSame(generateFunction(function_type, 500).toString(),
             getSource(function_type, 500));

  // For functions with function_token_offset > 65534, function.toString()
  // prepends "function <name>" to the source at start_position, therefore,
  // it drops whitespace or comments between function and .
  assertSame(generateFunction(function_type, 65535).toString(),
             getSource(function_type, 0));
}
