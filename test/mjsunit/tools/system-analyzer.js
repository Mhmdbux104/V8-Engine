// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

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
  let timeline = new Timeline();
  let id = "0x3e7e082470cd";
  let time = 12;
  timeline.push(new Event(id, time));
  timeline.push(new Event(id, time + 1));
  timeline.push(new Event(id, time + 2));
  timeline.push(new Event(id, time + 3));
  timeline.push(new Event(id, time + 3));
  let startTime = time;
  let endTime = time + 2;
  timeline.selectTimeRange(startTime, endTime);
  assertTimeRangeSelection(timeline, [time, time + 1, time + 2]);

  let entryIdx = timeline.find(time + 1);
  let entry = timeline.at(entryIdx);
  assertEquals(entry.time, time + 1);

})();
