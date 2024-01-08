// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function generate_long_if_else(num_if_else, threasold = 0, final_else = false) {
    let str = "(function(x){";
    for (let j = 0; j < num_if_else - 1; j++) {
        let i = j + threasold;
        str += "if(x === "+i+") return "+i*i+";";
        str += "else ";
    }
    let i = num_if_else - 1 + threasold;
    str += "if(x === "+i+") return "+i*i+";";
    if (final_else) {
        i++;
        str += "else return "+i*i+";";
    }
    i = num_if_else + 1 + threasold;
    str += "return "+i*i+";})";
    return eval(str);
}

(function() {
    let long_if_else = generate_long_if_else(110);

    assertEquals(5*5, long_if_else(5));
    assertEquals(6*6, long_if_else(6));
    assertEquals(100*100, long_if_else(100));
    assertEquals(109*109, long_if_else(109));
    assertEquals(111*111, long_if_else(110));
    assertEquals(111*111, long_if_else(111));
    assertEquals(111*111, long_if_else(200));
    assertEquals(111*111, long_if_else(1000));
})();
