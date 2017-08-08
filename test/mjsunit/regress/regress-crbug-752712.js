// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

// Proxy get trap doesn't fail when the value returned by it
// is a number

function __getProperties(obj,type){
  if(typeof obj === "undefined" || obj === null)
    return[];

  let properties = [];
  for(let name of Object.getOwnPropertyNames(obj)){
    properties.push(name);
  }
  return properties;
}

function __getRandomProperty(obj,seed){
  let properties = __getProperties(obj);
  if(!properties.length)
    return undefined;
  return properties[seed % properties.length];
}

var number = 1;

(function testFailingInvariant() {
  var obj = {};
  var handler = {
    get: function(){}
  };
  var proxy = new Proxy(obj, handler);
  try {
    if (handler != null && typeof(handler) == "object") {
      Object.defineProperty(handler, 'get', {
        get: function() {
          return number;
        }
      });
    }
  } catch(e) {; }
  assertThrows(function(){ proxy.property; }, TypeError);
})();
