// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function __isPropertyOfType(obj, name, type) {
    desc = Object.getOwnPropertyDescriptor(obj, name);
  return typeof type === 'undefined' || typeof desc.value === type;
}
function __getProperties(obj, type) {
  let properties = [];
  let proto = Object.getPrototypeOf(obj);
    Object.getOwnPropertyNames(proto).forEach(name => {
      if (name !== 'constructor') {
        if (__isPropertyOfType(proto, name, type)) properties.push(name);
      }
    });
  return properties;
}
function __callRandomFunction(obj, seed, ...args) {
  let functions = __getProperties(obj, 'function');
  let random_function = functions[seed % functions.length];
    obj[random_function](...args);
}
  var __v_0 = new Intl.DateTimeFormat("en-US", {
    timeStyle: 'medium'
  });
  __callRandomFunction(__v_0, 996811, -1e-15, {
    valueOf: function () {
      return "0";
    }
  }, );
