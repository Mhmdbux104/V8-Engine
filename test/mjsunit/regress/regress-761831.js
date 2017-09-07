// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function OrigReproCase() {
  let caught = false;
  try {
    eval('var f = ([x=[a=undefined]=[]]) => {}; f();');
  } catch (e) {
    caught = true;
  }
  assertTrue(caught);
}
OrigReproCase();

function SimpleReproCase() {
  try {
    eval('var f = ([x=[]=[]]) => {}; f()');
  } catch (e) {
    caught = true;
  }
  assertTrue(caught);
}
SimpleReproCase();
