// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
function __isPropertyOfType(obj, name, type) {
    desc = Object.getOwnPropertyDescriptor(obj, name);
  return typeof type === 'undefined' || typeof desc.value === type;
}
function __getProperties(obj, type) {
  let properties = [];
  for (let name of Object.getOwnPropertyNames(obj)) {
    if (__isPropertyOfType(obj, name, type)) properties.push(name);
  }
  let proto = Object.getPrototypeOf(obj);
    Object.getOwnPropertyNames(proto).forEach(name => {
      if (name !== 'constructor') {
        if (__isPropertyOfType(proto, name, type)) properties.push(name);
      }
    });
  return properties;
}
function __getRandomProperty(obj, seed) {
  let properties = __getProperties(obj);
  return properties[seed % properties.length];
}
function __callRandomFunction(obj, seed, ...args) {
  let functions = __getProperties(obj, 'function');
  let random_function = functions[seed % functions.length];
    obj[random_function](...args);
}
  let __v_2 = new Intl.DateTimeFormat("en", {
    dayPeriod: "short"
  });
  try {
    __v_2[ 875930] = __v_2, __callGC();
  } catch (e) {}
      Object.defineProperty(__v_2,  234646, {
      });
      Object.defineProperty(__v_2, __getRandomProperty(__v_2, 877488), {
        get: function () {
          return function () {
            return 0;
          };
        }
      });
    let __v_7 = __v_2.formatToParts();
      __callRandomFunction(__v_2, 906083, -1e-15, __v_7, {
      });
