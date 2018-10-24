// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function __f_7279() {
  function __f_7280(__v_38386) {
    return {
      get: function () {

        try {
          __v_38384 += __v_38386;
        } catch (e) {}

        return true;
      },
      set: Object,
      enumerable: true
    };
  }

  var __v_38384 = '';
  var __v_38385 = Object.defineProperties({}, {
    2: __f_7280(),
    0: __f_7280(),
    1: __f_7280(1),
    ' ': __f_7280(' '),
  });
  try {
    Object.defineProperty( 'A',
                           __f_7279());
  } catch (e) {}
  try {
    __v_38385.sort();
  } catch (e) {}
}
!__f_7279();
