// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// Flags: --allow-natives-syntax
'use strict';

let accessor_value = 'old_accessor';
class A {
  #field = 'old_field';
  get #accessor() {
    return accessor_value;
  }
  set #accessor(val) {
    accessor_value = val;
  }
  #method() {
    return 'method';
  }
  getMethod() {
    return this.#method;
  }
}

const a = new A;

assertEquals(%GetPrivateMember(a, '#field'), 'old_field');
assertEquals(%SetPrivateMember(a, '#field', 'new_field'), 'new_field');
assertEquals(%GetPrivateMember(a, '#field'), 'new_field');

assertEquals(%GetPrivateMember(a, '#accessor'), 'old_accessor');
assertEquals(%SetPrivateMember(a, '#accessor', 'new_accessor'), undefined);
assertEquals(%GetPrivateMember(a, '#accessor'), 'new_accessor');
assertEquals('new_accessor', accessor_value);

assertEquals(%GetPrivateMember(a, '#method'), a.getMethod());
assertThrows(() => %SetPrivateMember(a, '#method', 2));

// Conflicting names.
class B extends A {
  #field = 'old_field';
  get #accessor() {
    return accessor_value;
  }
  set #accessor(val) {
    accessor_value = val;
  }
  #method() {
    return 'method';
  }
}
const b = new B;

assertThrows(() => %SetPrivateMember(b, '#field', 2));
assertThrows(() => %GetPrivateMember(b, '#field'));
assertThrows(() => %SetPrivateMember(b, '#accessor', 2));
assertThrows(() => %GetPrivateMember(b, '#accessor'));
assertThrows(() => %SetPrivateMember(b, '#method', 2));
assertThrows(() => %GetPrivateMember(b, '#method'));

// Setter-only.
class C {
  set #accessor(val) {
    accessor_value = val;
  }
}

const c = new C;

accessor_value = 'old_accessor';
assertThrows(() => %GetPrivateMember(c, '#accessor'));
assertEquals(%SetPrivateMember(c, '#accessor', 'test'), undefined);
assertEquals('test', accessor_value);

// Getter-only.
class D {
  get #accessor() {
    return accessor_value;
  }
}

const d = new D;

accessor_value = 'old_accessor';
assertEquals(%GetPrivateMember(d, '#accessor'), 'old_accessor');
assertThrows(() => %SetPrivateMember(d, '#accessor', 'test'));
assertEquals(%GetPrivateMember(d, '#accessor'), 'old_accessor');
assertEquals('old_accessor', accessor_value);
