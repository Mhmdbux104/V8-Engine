// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

(function testMeasureUnknownMark() {
  assertThrows(() => {
    performance.measure("a", "b");
  });
})();

(function testsMarkAndMeasure2() {
  const mark = performance.mark("a");
  const measure = performance.measure("measure", "a");
  assertEquals(mark.startTime, measure.startTime)
})();

(function testsMarkAndMeasureLegacy() {
  const mark = performance.mark("a");
  const measure = performance.measure("measure", mark);
  assertEquals(mark.startTime, measure.startTime)
})();

(function testsMarkAndMeasure3() {
  const markA = performance.mark("a");
  const markB = performance.mark("b");
  const measure = performance.measure("measure", "a", "b");
  assertEquals(markA.startTime, measure.startTime);
  assertEquals(measure.duration, markB.startTime - markA.startTime);
})();
