// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function generate_long_conditional_chain(num_if_else, threasold = 0) {
    let str = "(function(x){";
    str += "return ";
    for (let j = 0; j < num_if_else; j++) {
        let i = j + threasold;
        str += "(x === "+i+") ? "+i*i+" : ";
    }
    let i = num_if_else + threasold;
    str += i*i+";})";
    return eval(str);
}

function generate_double_conditional_chain(num_x, num_y, threasold = 0) {
    let str = "(function(x, y){";
    str += "return ";
    for (let i = 0; i < num_x; i++) {
        for (let j = 0; j < num_y; j++) {
            str += "(x === "+i+" && y === "+j+") ? "+(i*j + threasold)+" : ";
        }
    }
    str += (num_x*num_y + threasold)+";})";
    return eval(str);
}

(function() {
    let long_conditional_chain = generate_long_conditional_chain(110);
    assertEquals(5*5, long_conditional_chain(5));
    assertEquals(6*6, long_conditional_chain(6));
    assertEquals(100*100, long_conditional_chain(100));
    assertEquals(109*109, long_conditional_chain(109));
    assertEquals(110*110, long_conditional_chain(110));
    assertEquals(110*110, long_conditional_chain(111));
    assertEquals(110*110, long_conditional_chain(200));
    assertEquals(110*110, long_conditional_chain(1000));
})();

(function() {
    let threasold = 100;
    let double_conditional_chain = generate_double_conditional_chain(17, 19, threasold);
    assertEquals(5*5 + threasold, double_conditional_chain(5, 5));
    assertEquals(6*6 + threasold, double_conditional_chain(6, 6));
    assertEquals(4*5 + threasold, double_conditional_chain(4, 5));
    assertEquals(5*4 + threasold, double_conditional_chain(5, 4));
    assertEquals(9*2 + threasold, double_conditional_chain(9, 2));
    assertEquals(17*19 + threasold, double_conditional_chain(100, 12));
    assertEquals(17*19 + threasold, double_conditional_chain(100, 100));
    assertEquals(17*19 + threasold, double_conditional_chain(100, 1000));
    assertEquals(17*19 + threasold, double_conditional_chain(1000, 100));
    assertEquals(17*19 + threasold, double_conditional_chain(1000, 1000));
})();
