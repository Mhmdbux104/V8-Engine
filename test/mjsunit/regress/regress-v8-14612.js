// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let number = 777777777777777777777n;
let random_bigints = [];
let TEST_ITERATIONS = 100000;

for ( let i = 0; i < TEST_ITERATIONS; ++i ) {
  if ( i % 2 == 0 )
    random_bigints.push( ~number );
  else {
    random_bigints.push( -number );
  }
}
for ( let i = 0; i < TEST_ITERATIONS; ++i ) {
  assertEquals( typeof random_bigints[i], "bigint" );
}
