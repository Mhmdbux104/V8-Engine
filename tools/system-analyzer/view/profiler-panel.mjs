// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import {delay} from '../helper.mjs';
import {DeoptLogEntry} from '../log/code.mjs';
import {TickLogEntry} from '../log/tick.mjs';
import {Flame, FlameBuilder, ProfileNode} from '../profiling.mjs';
import {Timeline} from '../timeline.mjs';
import {ToolTipEvent} from './events.mjs';
import {CollapsableElement, CSSColor, DOM, LazyTable} from './helper.mjs';
import {Track} from './timeline/timeline-overview.mjs'

DOM.defineCustomElement('view/profiler-panel',
                        (templateText) =>
                            class ProfilerPanel extends CollapsableElement {
  /** @type {Timeline<TickLogEntry>} */
  _timeline;
  /** @type {Timeline<TickLogEntry | TickLogEntry[]} */
  _displayedLogEntries;
  /** @type {Timeline<TickLogEntry | TickLogEntry[]} */
  _selectedLogEntries;
  _stats;
  _rowClickHandler = this._handleRowClick.bind(this);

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
    /** @type {TimelineOverview<TickLogEntry>} */
    this._timelineOverview = this.$('#overview');
    this._timelineOverview.countCallback = (tick, track) => {
      let count = 0;
      for (let j = 0; j < tick.stack.length; j++) {
        if (track.hasEntry(tick.stack[j])) count++
      }
      return count;
    } this._flameChart = this.$('#flameChart');
    this._flameChart.onmousemove = this._handleFlameChartMouseMove.bind(this);
    this._flameChart.onclick = this._handleFlameChartClick.bind(this);
  }

  /** @param {Timeline<TickLogEntry>} timeline */
  set timeline(timeline) {
    this._timeline = timeline;
    this._timelineOverview.timeline = timeline;
  }

  /** @param {Timeline<TickLogEntry | TickLogEntry[]} entries */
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

  /** @param {Timeline<TickLogEntry | TickLogEntry[]} entries */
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
          statsEntry = new ProfileNode(codeEntry);
          this._stats.set(codeEntry, statsEntry);
        }
        statsEntry.ticksAndPosition.push(tick, j);
        if (prevCodeEntry !== undefined) {
          statsEntry.inCodeEntries.push(prevCodeEntry);
          prevStatsEntry.outCodeEntries.push(codeEntry);
        }
        prevCodeEntry = codeEntry;
        prevStatsEntry = statsEntry;
      }
    }

    const array = Array.from(this._stats.values());
    array.sort((a, b) => b.selfCount() - a.selfCount());

    const body = DOM.tbody();
    for (let node of array) {
      /** @type {CodeEntry} */
      const codeEntry = node.codeEntry;
      const tr = DOM.tr('clickable');
      tr.insertCell().innerText = node.selfCount();
      tr.insertCell().innerText =
          `${(node.selfCount() / entries.length * 100).toFixed(1)}%`;
      tr.insertCell().innerText = node.totalCount();
      tr.insertCell().innerText =
          `${(node.totalCount() / totalEntries * 100).toFixed(1)}%`;
      tr.insertCell().innerText = '>';
      tr.insertCell().innerText = codeEntry.getName;
      tr.onclick = this._rowClickHandler
      tr.data = node;
      tr.insertCell().innerText = codeEntry.sourcePosition.toString()
      body.appendChild(tr);
    }
    this._tableNode.replaceChild(body, this._tableNode.tBodies[0]);

    this._updateOverview(array[0])
  }

  _handleRowClick(e) {
    const profileNode = e.currentTarget.data;
    if (!profileNode) return;
    this._updateOverview(profileNode);
    this._updateFlameChart(profileNode)
  }

  _updateOverview(profileNode) {
    if (profileNode === undefined) {
      this._timelineOverview.tracks = [];
      return;
    }
    const mainCode = profileNode.codeEntry;
    const secondaryCodeEntries = [];
    const deopts = [];
    const codeCreation = [mainCode.logEntry];
    if (mainCode.func?.codeEntries.size > 1) {
      for (let dynamicCode of mainCode.func.codeEntries) {
        for (let related of dynamicCode.logEntry.relatedEntries()) {
          if (related instanceof DeoptLogEntry) deopts.push(related);
        }
        if (dynamicCode === profileNode.codeEntry) continue;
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

  async _updateFlameChart(profileNode) {
    await delay(100);
    const codeEntry = profileNode.codeEntry;
    const stacksIn = profileNode.stacksIn();
    for (let i = 0; i < stacksIn.length; i++) {
      stacksIn[i].reverse();
    }
    const flameBuilderIn = FlameBuilder.forTicks(stacksIn);
    const flameBuilderOut = FlameBuilder.forTicks(profileNode.stacksOut());

    let fragment = new DocumentFragment();
    const kItemHeight = 12;
    const centerDepth = flameBuilderIn.maxDepth + 1;
    for (const flame of flameBuilderIn.flames) {
      // Ignore padded frames.
      if (flame.logEntry === undefined) continue;
      const codeEntry = flame.logEntry.entry;
      const flameProfileNode = this._stats.get(codeEntry);
      const y = (centerDepth - flame.depth - 1) * kItemHeight;
      fragment.appendChild(
          this._createFlame(flame, flameProfileNode, y, 'fsIn'));
    }

    const y = centerDepth * kItemHeight;
    // Create fake Flame for the main entry;
    const centerFlame =
        new Flame(0, codeEntry.logEntry, 0, profileNode.totalCount());
    fragment.appendChild(
        this._createFlame(centerFlame, profileNode, y, 'fsMain'));

    for (const flame of flameBuilderOut.flames) {
      if (flame.logEntry === undefined) continue;
      const codeEntry = flame.logEntry.entry;
      const flameProfileNode = this._stats.get(codeEntry);
      const y = (flame.depth + centerDepth + 1) * kItemHeight;
      fragment.appendChild(
          this._createFlame(flame, flameProfileNode, y, 'fsOut'));
    }
    this.$('#flameChart').innerHTML = '';
    this.$('#flameChart').appendChild(fragment);
  }

  _createFlame(flame, profileNode, y, className) {
    const ticksToPixel = 4;
    const x = flame.time * ticksToPixel;
    const width = flame.duration * ticksToPixel;
    const div = DOM.div(className);
    div.style = `left:${x}px;top:${y}px;width:${width}px`;
    div.innerText = flame.name;
    div.data = profileNode;
    return div;
  }

  _handleFlameChartMouseMove(e) {
    const profileNode = e.target.data;
    if (!profileNode) return;
    const logEntry = profileNode.codeEntry.logEntry;
    this.dispatchEvent(new ToolTipEvent(logEntry, e.target));
  }

  _handleFlameChartClick(e) {
    const profileNode = e.target.data;
    if (!profileNode) return;
    this._updateOverview(profileNode);
    this._updateFlameChart(profileNode)
  }
});
