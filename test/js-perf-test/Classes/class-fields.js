// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

"use strict";

new BenchmarkSuite(
  "SinglePropClassFields",
  [1000],
  [
    new Benchmark(
      "SinglePropClassFields",
      false,
      false,
      0,
      SinglePropClassFields
    )
  ]
);
new BenchmarkSuite(
  "SinglePropNoClassFields",
  [1000],
  [
    new Benchmark(
      "SinglePropClassFields",
      false,
      false,
      0,
      SinglePropNoClassFields
    )
  ]
);
new BenchmarkSuite(
  "MultiplePropClassFields",
  [1000],
  [
    new Benchmark(
      "SinglePropClassFields",
      false,
      false,
      0,
      MultiplePropClassFields
    )
  ]
);
new BenchmarkSuite(
  "MultiplePropNoClassFields",
  [1000],
  [
    new Benchmark(
      "SinglePropClassFields",
      false,
      false,
      0,
      MultiplePropNoClassFields
    )
  ]
);

function SinglePropClassFields() {
  class X0 {
    a = 1;
  }

  class X1 {
    b = 1;
  }

  class X2 {
    c = 1;
  }

  class X3 {
    d = 1;
  }

  class X4 {
    e = 1;
  }

  class X5 {
    f = 1;
  }

  class X6 {
    g = 1;
  }

  class X7 {
    h = 1;
  }

  class X8 {
    i = 1;
  }

  class X9 {
    j = 1;
  }

  let result;
  for (const klass of [X0, X1, X2, X3, X4, X5, X6, X7, X8, X9]) {
    result = new klass();
  }

  return result;
}

function SinglePropNoClassFields() {
  class X0 {
    constructor() {
      this.a = 1;
    }
  }

  class X1 {
    constructor() {
      this.b = 1;
    }
  }

  class X2 {
    constructor() {
      this.c = 1;
    }
  }

  class X3 {
    constructor() {
      this.d = 1;
    }
  }

  class X4 {
    constructor() {
      this.e = 1;
    }
  }

  class X5 {
    constructor() {
      this.f = 1;
    }
  }

  class X6 {
    constructor() {
      this.g = 1;
    }
  }

  class X7 {
    constructor() {
      this.h = 1;
    }
  }

  class X8 {
    constructor() {
      this.i = 1;
    }
  }

  class X9 {
    constructor() {
      this.j = 1;
    }
  }

  let result;
  for (const klass of [X0, X1, X2, X3, X4, X5, X6, X7, X8, X9]) {
    result = new klass();
  }

  return result;
}

function MultiplePropClassFields() {
  class X0 {
    a = 1;
    b = 1;
    c = 1;
    d = 1;
    e = 1;
    f = 1;
    g = 1;
    h = 1;
    i = 1;
    j = 1;
  }

  let result = new X0();
  return result;
}

function MultiplePropNoClassFields() {
  class X0 {
    constructor() {
      this.a = 1;
      this.b = 1;
      this.c = 1;
      this.d = 1;
      this.e = 1;
      this.f = 1;
      this.g = 1;
      this.h = 1;
      this.i = 1;
      this.j = 1;
    }
  }

  let result = new X0();
  return result;
}
