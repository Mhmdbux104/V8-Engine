// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const exec = require('child_process').exec;

const before = Math.floor(Date.now());
// time node ../../../../third_party/benchmarks/UglifyJS2/bin/uglifyjs2 math.js -mc warnings=0 | shasum
// if you do not pipe, maxBuffer will is exceeded.
exec('node ../../../../third_party/benchmarks/UglifyJS2/bin/uglifyjs2 ../../../../third_party/benchmarks/math.js -mc warnings=0 | shasum', (error, stdout, stderr) => {
  const after = Math.floor(Date.now());

  if (error) {
    console.error(`exec error: ${error}`);
    // Return a score of 0 so we know something is off.
    console.log("Score: 0");
    return;
  }

// randomly scale the score. Higher is better.
  console.log(before);
  console.log(after);
  console.log(after - before);
  const score = 100000/ (after - before);
  console.log("Score: " + score);

  console.log("Score: " + score);
});
