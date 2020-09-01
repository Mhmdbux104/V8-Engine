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
// Flags: --module
// Files: tools/system-analyzer/timeline.mjs
// Files: tools/system-analyzer/ic-processor.mjs
// Files: tools/logreader.js

import { Timeline } from "../../../tools/system-analyzer/timeline.mjs";
import { Event } from "../../../tools/system-analyzer/event.mjs";



function assertTimeRangeSelection(timeline, expectedTimes) {
  var selectedTimes = [];
  for (const selection of timeline.selection) {
    selectedTimes.push(selection.time);
  }
  assertEquals(expectedTimes, selectedTimes);
};

(function testTimeline() {
  var timeline = new Timeline();
  var id = "0x3e7e082470cd";
  var time = 12;
  timeline.push(new Event(id, time));
  timeline.push(new Event(id, time + 1));
  timeline.push(new Event(id, time + 2));
  timeline.push(new Event(id, time + 3));
  timeline.push(new Event(id, time + 3));
  var startTime = time;
  var endTime = time + 2;
  timeline.selectTimeRange(startTime, endTime);
  assertTimeRangeSelection(timeline, [time, time + 1, time + 2]);

  var entryIdx = timeline.find(time + 1);
  var entry = timeline.at(entryIdx);
  assertEquals(entry.time, time + 1);

})();
