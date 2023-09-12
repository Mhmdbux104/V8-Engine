// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

try {
  WScript;
} catch (e) {
  this.WScript = new Proxy({}, {
  });
}
var V8OptimizationStatus = {
};
function __isPropertyOfType(obj, name, type) {
  let desc;
    desc = Object.getOwnPropertyDescriptor(obj, name);
  return typeof type === 'undefined' || typeof desc.value === type;
}
function __getProperties(obj, type) {
  let properties = [];
  for (let name of Object.getOwnPropertyNames(obj)) {
    if (__isPropertyOfType(obj, name, type)) properties.push(name);
  }
  let proto = Object.getPrototypeOf(obj);
  while (proto && proto != Object.prototype) {
    Object.getOwnPropertyNames(proto).forEach(name => {
        if (__isPropertyOfType(proto, name, type)) properties.push(name);
    });
    proto = Object.proto;
  }
  return properties;
}
function* __getObjects(root = this, level = 0) {
  let obj_names = __getProperties(root, 'object');
  for (let obj_name of obj_names) {
    let obj = root[obj_name];
    if (obj === root) continue;
    yield obj;
    yield* __getObjects(obj, level + 1);
  }
}
function __getRandomObject(seed) {
  let objects = [];
  for (let obj of __getObjects()) {
    objects.push(obj);
  }
  return objects[seed % objects.length];
}
function __getRandomProperty(obj, seed) {
  let properties = __getProperties(obj);
  return properties[seed % properties.length];
}
var __v_0 = 0;
var __v_1 = {
  get x() {
    __v_0++;
  }
};
var __v_2 = {
};
var __v_3 = {
  __proto__: {
    x: 9
  }
};
var __v_4 = {
};
var __v_5 = [];
var __v_6 = {
};
__v_6[0] = 6;
Object.defineProperty(__v_6, __getRandomProperty(__v_6, 110944), {
  get: function () {
    try {
      __v_1[__getRandomProperty(__v_1, 760441)]();
    } catch (e) {}
    try {
      __v_3[__getRandomProperty(__v_3, 564097)]();
    } catch (e) {}
    return __getRandomObject(184580);
  },
  set: function () {
  }
});
JSON.stringify(__v_6, [ 0]);
assertEquals(1, __v_0);
