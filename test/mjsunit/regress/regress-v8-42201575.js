// Copyright 2024 the V8 project authors. All rights reserved.

assertThrows(() => {
  Array.prototype.sort.call({length: Infinity});
}, RangeError);

assertThrows(() => {
  Array.prototype.sort.call({length: 2 ** 32});
}, RangeError);
