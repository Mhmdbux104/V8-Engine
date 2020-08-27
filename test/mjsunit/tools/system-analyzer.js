// Copyright 2020 the V8 project authors. All rights reserved.
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//     * Redistributions of source code must retain the above copyright
//       notice, this list of conditions and the following disclaimer.
//     * Redistributions in binary form must reproduce the above
//       copyright notice, this list of conditions and the following
//       disclaimer in the documentation and/or other materials provided
//       with the distribution.
//     * Neither the name of Google Inc. nor the names of its
//       contributors may be used to endorse or promote products derived
//       from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

// Load Timeline and Chunk implementations from <root>/tools/system-analyzer.
// Files: tools/system-analyzer/timeline.mjs
// Files: tools/system-analyzer/ic-processor.mjs
// Files: tools/logreader.js


function createIcLogEvent(type, fnName, time, line, column, key, old_state,
  new_state, map, slow_reason) {
  var icLogEvent = new IcLogEvent(
    type, fnName, time, line, column, key, old_state, new_state, map,
    slow_reason);
  return icLogEvent;
}

function assertSelectTimeRange(timeline, expectedTimes) {
  var selectedTimes = [];
  for (const selection of timeline.selection) {
    selectedTimes.push(selection.time)
  }
  assertEquals(expectedTimes, selectedTimes);
};

function assertFind(timeline, time) {
  var value = timeline.find(time);
  assertEquals(value.time, time);
};

function assertAt(timeline, index, value) {
  var value = timeline.at(index);
  assertEquals(value, value);
};

function assertRange(timeline, start, end, expectedValues) {
  var selectedValues = timeline.range(start, end);
  assertEquals(expectedValues, selectedValues);
};

(function testTimeline() {
  var timeline = new Timeline();
  timeline.push(createIcLogEvent(68711023405429, 12));
  timeline.push(createIcLogEvent(68711023405428, 14));
  timeline.push(createIcLogEvent(68711023405427, 16));
  timeline.push(createIcLogEvent(68711023405426, 19));
  timeline.push(createIcLogEvent(68711023405425, 19));
  var startTime = 15;
  var endTime = 20;
  timeline.selectTimeRange(startTime, endTime);
  assertTimeRangeSelection(timeline, [16, 19, 19]);

  assertFind(timeline, 16);

  var value = createIcLogEvent(68711023405430, 0);
  timeline.push(value);
  asserAt(timeline, 0, value);

  var entry1 = createIcLogEvent(68711023405431, 22);
  var entry2 = createIcLogEvent(68711023405432, 23);
  var entry3 = createIcLogEvent(68711023405433, 24);
  timeline.push(entry1);
  timeline.push(entry2);
  timeline.push(entry3);
  assertRange(timeline, 22, 24, [entry1, entry2, entry3]);

})();
