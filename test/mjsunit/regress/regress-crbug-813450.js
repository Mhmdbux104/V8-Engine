// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

var constructorArgs = new Array(0x10100);
var target = new Proxy(function() {} , {
  construct: function () {
  }
});
var proxy = new Proxy(target, {
  construct: function (constructor) {
    return Reflect.construct(constructor, constructorArgs);
  }
});
var instance = new proxy();
%VerifyHeapObject(target);
%VerifyHeapObject(proxy);
%VerifyHeapObject(instance);
