// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import {DeoptLogEntry} from '../log/code.mjs';
import {CollapsableElement, CSSColor, DOM, LazyTable} from './helper.mjs';
import {Track} from './timeline/timeline-overview.mjs'
import {FlameBuilder} from './timeline/timeline-track-tick.mjs';

DOM.defineCustomElement(
    'view/profiler-panel',
    (templateText) => class ProfilerPanel extends CollapsableElement {
      _timeline;
      _selection;
      _displayedLogEntries;
      _selectedLogEntries;
      _stats;
      _rowClickHandler = this.handleRowClick.bind(this);

      constructor() {
        super(templateText);
        this._tableNode = this.$('#table');
        this._showAllRadio = this.$('#show-all');
        this._showAllRadio.onclick = _ => this._showEntries(this._timeline);
        this._showTimeRangeRadio = this.$('#show-timerange');
        this._showTimeRangeRadio.onclick = _ =>
            this._showEntries(this._timeline.selectionOrSelf);
        this._showSelectionRadio = this.$('#show-selection');
        this._showSelectionRadio.onclick = _ =>
            this._showEntries(this._selectedLogEntries);
        this._timelineOverview = this.$('#overview');
      }

      set timeline(timeline) {
        this._timeline = timeline;
        this._timelineOverview.timeline = timeline;
      }

      set selectedLogEntries(entries) {
        if (entries === this._timeline) {
          this._showAllRadio.click();
        } else if (entries === this._timeline.selection) {
          this._showTimeRangeRadio.click();
        } else {
          this._selectedLogEntries = entries;
          this._showSelectionRadio.click();
        }
      }

      _showEntries(entries) {
        this._displayedLogEntries = entries;
        this.requestUpdate();
      }

      _update() {
        this._stats = new Map();
        const entries = this._displayedLogEntries?.values ?? [];
        let totalDuration = 0;
        let totalEntries = 0;
        for (let i = 0; i < entries.length; i++) {
          const tick = entries[i];
          totalDuration += tick.duration;
          const stack = tick.stack;
          let prevCodeEntry;
          let prevStatsEntry;
          for (let j = 0; j < stack.length; j++) {
            const codeEntry = stack[j];
            totalEntries++;
            let statsEntry = this._stats.get(codeEntry);
            if (statsEntry === undefined) {
              statsEntry = new StatsNode(codeEntry);
              this._stats.set(codeEntry, statsEntry);
            }
            statsEntry.self.push(tick, j);
            if (prevCodeEntry !== undefined) {
              statsEntry.in.push(prevCodeEntry);
              prevStatsEntry.out.push(codeEntry);
            }
            prevCodeEntry = codeEntry;
            prevStatsEntry = statsEntry;
          }
        }

        const array = Array.from(this._stats.values());
        array.sort((a, b) => b.selfCount() - a.selfCount());

        const body = DOM.tbody();
        for (let node of array) {
          const tr = DOM.tr();
          tr.insertCell().innerText = node.selfCount();
          tr.insertCell().innerText =
              `${(node.selfCount() / entries.length * 100).toFixed(1)}%`;
          tr.insertCell().innerText = node.totalCount();
          tr.insertCell().innerText =
              `${(node.totalCount() / totalEntries * 100).toFixed(1)}%`;
          tr.insertCell().innerText = '>';
          tr.insertCell().innerText = node.codeEntry.toString();
          tr.onclick = this._rowClickHandler
          tr.data = node;
          body.appendChild(tr);
        }
        this._tableNode.replaceChild(body, this._tableNode.tBodies[0]);

        this._updateOverview(array[0])
      }

      handleRowClick(e) {
        const statsNode = e.currentTarget.data;
        if (!statsNode) return;
        this._updateOverview(statsNode);
        this._updateFlameChart(statsNode)
      }

      _updateOverview(statsNode) {
        if (statsNode === undefined) {
          this._timelineOverview.tracks = [];
          return;
        }
        const mainCode = statsNode.codeEntry;
        const secondaryCodeEntries = [];
        const deopts = [];
        const codeCreation = [mainCode.logEntry];
        if (mainCode.func?.codeEntries.size > 1) {
          for (let dynamicCode of mainCode.func.codeEntries) {
            for (let related of dynamicCode.logEntry.relatedEntries()) {
              if (related instanceof DeoptLogEntry) deopts.push(related);
            }
            if (dynamicCode === statsNode.codeEntry) continue;
            codeCreation.push(dynamicCode.logEntry);
            secondaryCodeEntries.push(dynamicCode);
          }
        }
        this._timelineOverview.tracks = [
          Track.continuous([mainCode], CSSColor.primaryColor),
          Track.continuous(secondaryCodeEntries, CSSColor.secondaryColor),
          Track.discrete(deopts, CSSColor.red),
          Track.discrete(codeCreation, CSSColor.green),
        ];
      }

      _updateFlameChart(statsNode) {
        const flameBuilderIn = FlameBuilder.forTicks(statsNode.stacksIn());
        const flameBuilderOut = FlameBuilder.forTicks(statsNode.stacksOut());

        const ticksToPixel = 2;
        let buffer = '';
        const centerDepth = flameBuilderIn.maxDepth;
        const kItemHeight = 10;
        for (const flame of flameBuilderIn.flames) {
          const x = flame.time * ticksToPixel;
          const y = (centerDepth - flame.depth) * kItemHeight;
          const width = flame.duration * ticksToPixel;
          buffer += `<rect x=${x} y=${y} width=${width} height=${
              kItemHeight - 1} class=fsIn />`;
          buffer += `<text x=${x} y=${y}>${flame.name}</text>`;
        }
        for (const flame of flameBuilderOut.flames) {
          const x = flame.time * ticksToPixel;
          const y = (flame.depth + centerDepth + 1) * kItemHeight;
          const width = flame.duration * ticksToPixel;
          buffer += `<rect x=${x} y=${y} width=${width} height=${
              kItemHeight - 1} class=fsOut />`;
          buffer += `<text x=${x} y=${y}>${flame.name}</text>`;
        }
        this.$('#flameChart').innerHTML = buffer
      }
    });

class StackSorter {
  constructor(array) {
    this.stacks = array;
  }

  sorted() {
    this.sort();
    return this.stacks;
  }

  sort(start = 0, end = -1, level = 0) {
    if (end === -1) end = this.stacks.length;

    const length = end - start;
    if (length <= 1) return;
    let counts;

    {
      const kNoFrame = -1;
      let bag = new Map();

      for (let i = start; i < end; i++) {
        let code = this.stacks[i][level] ?? kNoFrame;
        const count = bag.get(code) ?? 0;
        bag.set(code, count + 1);
      }

      // If none of the stacks have frame at the current level, we're done with
      // this segment.
      if (bag.get(kNoFrame) === length) return;

      // If all the frames are the same at the current level, check the nex
      // level.
      if (bag.size === 1) return this.sort(start, end, level + 1);

      counts = Array.from(bag)
      counts.sort((a, b) => b[1] - a[1]);

      let currentIndex = start;
      let insertionIndices = bag;
      for (let i = 0; i < counts.length; i++) {
        const pair = counts[i];
        const code = pair[0];
        const count = pair[1];
        insertionIndices.set(code, currentIndex);
        currentIndex += count;
      }
      // TODO do copy-less
      let stacksSegment = this.stacks.slice(start, end);
      for (let i = 0; i < length; i++) {
        const stack = stacksSegment[i];
        const entry = stack[level] ?? kNoFrame;
        const insertionIndex = insertionIndices.get(entry);
        if (!Number.isFinite(insertionIndex)) {
          throw 'Invalid insertionIndex';
        }
        this.stacks[insertionIndex] = stack;
        insertionIndices.set(entry, insertionIndex + 1)
      }
      // Free up variables before recursing.
      insertionIndices.clear();
      insertionIndices = bag = stacksSegment = undefined;
    }

    // Sort sub-segments
    let segmentStart = start;
    let segmentEnd = start;
    for (let i = 0; i < counts.length; i++) {
      const segmentLength = counts[i][1];
      segmentEnd = segmentStart + segmentLength - 1;
      this.sort(segmentStart, segmentEnd, level + 1);
      segmentStart = segmentEnd + 1;
    }
  }
}

class StatsNode {
  constructor(codeEntry) {
    this.codeEntry = codeEntry;
    this.in = [];
    this.self = [];
    this.out = [];
    this._selfDuration = 0;
    this._totalDuration = 0;
  }

  stacksOut() {
    const stacks = [];
    for (let i = 0; i < this.self.length; i += 2) {
      const tick = this.self[i];
      const stackIndex = this.self[i + 1];
      stacks.push(tick.stack.slice(stackIndex + 1));
    }
    return new StackSorter(stacks).sorted();
  }

  stacksIn() {
    const stacks = [];
    for (let i = 0; i < this.self.length; i += 2) {
      const tick = this.self[i];
      const stackIndex = this.self[i + 1];
      const slice = tick.stack.slice(0, stackIndex);
      slice.reverse();
      stacks.push(slice);
    }
    return new StackSorter(stacks).sorted();
  }

  startTime() {
    return this.self[0].startTime;
  }
  endTime() {
    return this.self[this.self.length - 2].endTime;
  }

  duration() {
    return this.endTime() - this.startTime();
  }

  selfCount() {
    return this.totalCount() - this.out.length;
  }

  totalCount() {
    return this.self.length / 2;
  }

  totalDuration() {
    let duration = 0;
    for (let entry of this.self) duration += entry.duration;
    return duration;
  }

  selfDuration() {
    let duration = self.totalDuration;
    for (let entry of this.out) duration -= entry.duration;
    return duration;
  }
}
