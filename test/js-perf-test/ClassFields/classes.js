// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
"use strict";

let i = 0;
function EvaluateSinglePublicFieldClass() {
  return class SinglePublicFieldClass {
    x = i;

    check() {
      return this.x === i;
    }
  };
}

function EvaluateMultiPublicFieldClass() {
  return class MultiPublicFieldClass {
    x = i;
    y = i+1;
    z = i+2;
    q = i+3;
    r = i+4;
    a = i+5;

    check() {
      return this.x + 1 === this.y && this.y + 1 === this.z &&
            this.z + 1 === this.q && this.q + 1 === this.r &&
            this.r + 1 === this.a;
    }
  };
}

function EvaluateSinglePrivateFieldClass() {
  return class SinglePrivateFieldClass {
    #x = i;

    check() {
      return this.#x === i;
    }
  }
}

function EvaluateMultiPrivateFieldClass() {
  return class MultiPrivateFieldClass {
    #field0 = i + 0;
    #field1 = i + 1;
    #field2 = i + 2;
    #field3 = i + 3;
    #field4 = i + 4;
    #field5 = i + 5;
    #field6 = i + 6;
    #field7 = i + 7;
    #field8 = i + 8;
    #field9 = i + 9;
    #field10 = i + 10;
    #field11 = i + 11;
    #field12 = i + 12;
    #field13 = i + 13;
    #field14 = i + 14;
    #field15 = i + 15;
    #field16 = i + 16;
    #field17 = i + 17;
    #field18 = i + 18;
    #field19 = i + 19;
    #field20 = i + 20;
    #field21 = i + 21;
    #field22 = i + 22;
    #field23 = i + 23;
    #field24 = i + 24;
    #field25 = i + 25;
    #field26 = i + 26;
    #field27 = i + 27;
    #field28 = i + 28;
    #field29 = i + 29;
    #field30 = i + 30;
    #field31 = i + 31;
    #field32 = i + 32;
    #field33 = i + 33;
    #field34 = i + 34;
    #field35 = i + 35;
    #field36 = i + 36;
    #field37 = i + 37;
    #field38 = i + 38;
    #field39 = i + 39;
    #field40 = i + 40;
    #field41 = i + 41;
    #field42 = i + 42;
    #field43 = i + 43;
    #field44 = i + 44;
    #field45 = i + 45;
    #field46 = i + 46;
    #field47 = i + 47;
    #field48 = i + 48;
    #field49 = i + 49;
    #field50 = i + 50;
    #field51 = i + 51;
    #field52 = i + 52;
    #field53 = i + 53;
    #field54 = i + 54;
    #field55 = i + 55;
    #field56 = i + 56;
    #field57 = i + 57;
    #field58 = i + 58;
    #field59 = i + 59;
    #field60 = i + 60;
    #field61 = i + 61;
    #field62 = i + 62;
    #field63 = i + 63;
    #field64 = i + 64;
    #field65 = i + 65;
    #field66 = i + 66;
    #field67 = i + 67;
    #field68 = i + 68;
    #field69 = i + 69;
    #field70 = i + 70;
    #field71 = i + 71;
    #field72 = i + 72;
    #field73 = i + 73;
    #field74 = i + 74;
    #field75 = i + 75;
    #field76 = i + 76;
    #field77 = i + 77;
    #field78 = i + 78;
    #field79 = i + 79;
    #field80 = i + 80;
    #field81 = i + 81;
    #field82 = i + 82;
    #field83 = i + 83;
    #field84 = i + 84;
    #field85 = i + 85;
    #field86 = i + 86;
    #field87 = i + 87;
    #field88 = i + 88;
    #field89 = i + 89;
    #field90 = i + 90;
    #field91 = i + 91;
    #field92 = i + 92;
    #field93 = i + 93;
    #field94 = i + 94;
    #field95 = i + 95;
    #field96 = i + 96;
    #field97 = i + 97;
    #field98 = i + 98;
    #field99 = i + 99;

    check() {
      return this.#field0 + 1 === this.#field1 &&
        this.#field1 + 1 === this.#field2 &&
        this.#field2 + 1 === this.#field3 &&
        this.#field3 + 1 === this.#field4 &&
        this.#field4 + 1 === this.#field5 &&
        this.#field5 + 1 === this.#field6 &&
        this.#field6 + 1 === this.#field7 &&
        this.#field7 + 1 === this.#field8 &&
        this.#field8 + 1 === this.#field9 &&
        this.#field9 + 1 === this.#field10 &&
        this.#field10 + 1 === this.#field11 &&
        this.#field11 + 1 === this.#field12 &&
        this.#field12 + 1 === this.#field13 &&
        this.#field13 + 1 === this.#field14 &&
        this.#field14 + 1 === this.#field15 &&
        this.#field15 + 1 === this.#field16 &&
        this.#field16 + 1 === this.#field17 &&
        this.#field17 + 1 === this.#field18 &&
        this.#field18 + 1 === this.#field19 &&
        this.#field19 + 1 === this.#field20 &&
        this.#field20 + 1 === this.#field21 &&
        this.#field21 + 1 === this.#field22 &&
        this.#field22 + 1 === this.#field23 &&
        this.#field23 + 1 === this.#field24 &&
        this.#field24 + 1 === this.#field25 &&
        this.#field25 + 1 === this.#field26 &&
        this.#field26 + 1 === this.#field27 &&
        this.#field27 + 1 === this.#field28 &&
        this.#field28 + 1 === this.#field29 &&
        this.#field29 + 1 === this.#field30 &&
        this.#field30 + 1 === this.#field31 &&
        this.#field31 + 1 === this.#field32 &&
        this.#field32 + 1 === this.#field33 &&
        this.#field33 + 1 === this.#field34 &&
        this.#field34 + 1 === this.#field35 &&
        this.#field35 + 1 === this.#field36 &&
        this.#field36 + 1 === this.#field37 &&
        this.#field37 + 1 === this.#field38 &&
        this.#field38 + 1 === this.#field39 &&
        this.#field39 + 1 === this.#field40 &&
        this.#field40 + 1 === this.#field41 &&
        this.#field41 + 1 === this.#field42 &&
        this.#field42 + 1 === this.#field43 &&
        this.#field43 + 1 === this.#field44 &&
        this.#field44 + 1 === this.#field45 &&
        this.#field45 + 1 === this.#field46 &&
        this.#field46 + 1 === this.#field47 &&
        this.#field47 + 1 === this.#field48 &&
        this.#field48 + 1 === this.#field49 &&
        this.#field49 + 1 === this.#field50 &&
        this.#field50 + 1 === this.#field51 &&
        this.#field51 + 1 === this.#field52 &&
        this.#field52 + 1 === this.#field53 &&
        this.#field53 + 1 === this.#field54 &&
        this.#field54 + 1 === this.#field55 &&
        this.#field55 + 1 === this.#field56 &&
        this.#field56 + 1 === this.#field57 &&
        this.#field57 + 1 === this.#field58 &&
        this.#field58 + 1 === this.#field59 &&
        this.#field59 + 1 === this.#field60 &&
        this.#field60 + 1 === this.#field61 &&
        this.#field61 + 1 === this.#field62 &&
        this.#field62 + 1 === this.#field63 &&
        this.#field63 + 1 === this.#field64 &&
        this.#field64 + 1 === this.#field65 &&
        this.#field65 + 1 === this.#field66 &&
        this.#field66 + 1 === this.#field67 &&
        this.#field67 + 1 === this.#field68 &&
        this.#field68 + 1 === this.#field69 &&
        this.#field69 + 1 === this.#field70 &&
        this.#field70 + 1 === this.#field71 &&
        this.#field71 + 1 === this.#field72 &&
        this.#field72 + 1 === this.#field73 &&
        this.#field73 + 1 === this.#field74 &&
        this.#field74 + 1 === this.#field75 &&
        this.#field75 + 1 === this.#field76 &&
        this.#field76 + 1 === this.#field77 &&
        this.#field77 + 1 === this.#field78 &&
        this.#field78 + 1 === this.#field79 &&
        this.#field79 + 1 === this.#field80 &&
        this.#field80 + 1 === this.#field81 &&
        this.#field81 + 1 === this.#field82 &&
        this.#field82 + 1 === this.#field83 &&
        this.#field83 + 1 === this.#field84 &&
        this.#field84 + 1 === this.#field85 &&
        this.#field85 + 1 === this.#field86 &&
        this.#field86 + 1 === this.#field87 &&
        this.#field87 + 1 === this.#field88 &&
        this.#field88 + 1 === this.#field89 &&
        this.#field89 + 1 === this.#field90 &&
        this.#field90 + 1 === this.#field91 &&
        this.#field91 + 1 === this.#field92 &&
        this.#field92 + 1 === this.#field93 &&
        this.#field93 + 1 === this.#field94 &&
        this.#field94 + 1 === this.#field95 &&
        this.#field95 + 1 === this.#field96 &&
        this.#field96 + 1 === this.#field97 &&
        this.#field97 + 1 === this.#field98 &&
        this.#field98 + 1 === this.#field99;
    }
  };
}

function EvaluateSinglePrivateMethodClass() {
  return class PrivateSingleMethodClass {
    #x() { return 0; }

    check() {
      return this.#x() === 0;
    }
  };
}

function EvaluateMultiPrivateMethodClass() {
  return class PrivateMultiMethodClass {
    #x() { return 0; }
    #y() { return 1; }
    #z() { return 2; }
    #q() { return 3; }
    #r() { return 4; }
    #a() { return 5; }

    check() {
      return this.#x() + 1 === this.#y() && this.#y() + 1 === this.#z() &&
            this.#z() + 1 === this.#q() && this.#q() + 1 === this.#r() &&
            this.#r() + 1 === this.#a();
    }
  };
}

function key(i) {
  return 'abcdefghijklmnopqrstuvwxyz'[i];
}

function EvaluateSingleComputedFieldClass() {
  return class SingleComputedFieldClass {
    [key(0)] = i;

    check() {
      return this[key(0)] === i;
    }
  }
}

function EvaluateMultiComputedFieldClass() {
  return class MultiComputedFieldClass {
    [key(0)] = i;
    [key(1)] = i+1;
    [key(2)] = i+2;
    [key(3)] = i+3;
    [key(4)] = i+4;
    [key(5)] = i+5;

    check() {
      return this[key(0)] + 1 === this[key(1)] && this[key(1)] + 1 === this[key(2)] &&
            this[key(2)] + 1 === this[key(3)] && this[key(3)] + 1 === this[key(4)] &&
            this[key(4)] + 1 === this[key(5)];
    }
  };
}
