// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
import {V8CustomElement} from '../helper.mjs';
import {kChunkWidth, kChunkHeight} from '../map-processor.mjs';

class TimelineTrackBase extends V8CustomElement {
  #timeline;
  #nofChunks = 400;
  #chunks;
  #selectedEntry;
  #colorPalette = ['#aedc6e', '#d26edc','#dc9b6e', '#EEFF41', '#9B6EDC', '#dc6eae'];
  constructor(templateText) {
    super(templateText);
    this.backgroundCanvas = document.createElement('canvas');
    this.isLocked = false;
  }

  get timelineCanvas() {
    return this.$('#timelineCanvas');
  }

  get timelineChunks() {
    return this.$('#timelineChunks');
  }

  get timeline() {
    return this.$('#timeline');
  }

  get timelineLegendContent() {
    return this.$('#timelineLegendContent');
  }

  set data(value) {
    this.#timeline = value;
    this.updateChunks();
    this.updateTimeline();
    this.updateStats();
  }

  get data() {
    return this.#timeline;
  }

  set nofChunks(count){
    this.#nofChunks = count;
    this.updateChunks();
    this.updateTimeline();
  }
  get nofChunks(){
    return this.#nofChunks;
  }
  updateChunks() {
    this.#chunks = this.data.chunks(this.nofChunks);
  }
  get chunks(){
    return this.#chunks;
  }
  set selectedEntry(value){
    this.#selectedEntry = value;
  }
  get selectedEntry(){
    return this.#selectedEntry;
  }

  updateStats(){
    let unique = new Map();
    for (const entry of this.data.all) {
      if(!unique.has(entry.type)) {
        unique.set(entry.type, 1);
      } else {
        unique.set(entry.type, unique.get(entry.type) + 1);
      }
    }
    console.log(unique);
    //TODO(zcankara) Update it to make it work without relying on hex colors
    //this.renderStatsWindow(unique);
  }

  renderStatsWindow(unique){
    //TODO(zcankara) Update legend with colors and entries
    let timelineLegendContent = this.timelineLegendContent;
    this.removeAllChildren(timelineLegendContent);
    let fragment = document.createDocumentFragment();
    let colorIterator = 0;
    unique.forEach((key, val) => {
      let dt = document.createElement("dt");
      dt.innerHTML = key;
      dt.style.backgroundColor = this.#colorPalette[colorIterator];
      dt.style.color = "black";
      fragment.appendChild(dt);
      let dd = document.createElement("dd");
      dd.innerHTML = val;
      fragment.appendChild(dd);
      colorIterator += 1;
    });
    timelineLegendContent.appendChild(fragment);
  }

  // TODO(zcankara) Emit event and handle data in timeline track
  handleTimelineIndicatorMove(offset) {
    this.timeline.scrollLeft += offset;
  }

  asyncSetTimelineChunkBackground(backgroundTodo) {
    const kIncrement = 100;
    let start = 0;
    let delay = 1;
    while (start < backgroundTodo.length) {
      let end = Math.min(start + kIncrement, backgroundTodo.length);
      setTimeout((from, to) => {
        for (let i = from; i < to; i++) {
          let [chunk, node] = backgroundTodo[i];
          this.setTimelineChunkBackground(chunk, node);
        }
      }, delay++, start, end);
      start = end;
    }
  }

  setTimelineChunkBackground(chunk, node) {
    // Render the types of transitions as bar charts
    const kHeight = chunk.height;
    const kWidth = 1;
    this.backgroundCanvas.width = kWidth;
    this.backgroundCanvas.height = kHeight;
    let ctx = this.backgroundCanvas.getContext('2d');
    ctx.clearRect(0, 0, kWidth, kHeight);
    let y = 0;
    let total = chunk.size();
    let type, count;
    if (true) {
      chunk.getBreakdown(selectedEntry =>
          selectedEntry.type).forEach(([type, count]) => {
        ctx.fillStyle = this.transitionTypeToColor(type);
        let height = count / total * kHeight;
        ctx.fillRect(0, y, kWidth, y + height);
        y += height;
      });
    } else {
      chunk.items.forEach(selectedEntry => {
        ctx.fillStyle = this.transitionTypeToColor(selectedEntry.type);
        let y = chunk.yOffset(selectedEntry);
        ctx.fillRect(0, y, kWidth, y + 1);
      });
    }

    let imageData = this.backgroundCanvas.toDataURL('image/webp', 0.2);
    node.style.backgroundImage = 'url(' + imageData + ')';
  }

  transitionTypeToColor(type) {
    return '#9B6EDC';
  }

  updateTimeline() {
    let chunksNode = this.timelineChunks;
    this.removeAllChildren(chunksNode);
    let chunks = this.chunks;
    let max = chunks.max(each => each.size());
    let start = this.data.startTime;
    let end = this.data.endTime;
    let duration = end - start;
    const timeToPixel = chunks.length * kChunkWidth / duration;
    let addTimestamp = (time, name) => {
      let timeNode = this.div('timestamp');
      timeNode.innerText = name;
      timeNode.style.left = ((time - start) * timeToPixel) + 'px';
      chunksNode.appendChild(timeNode);
    };
    let backgroundTodo = [];
    for (let i = 0; i < chunks.length; i++) {
      let chunk = chunks[i];
      let height = (chunk.size() / max * kChunkHeight);
      chunk.height = height;
      if (chunk.isEmpty()) continue;
      let node = this.div();
      node.className = 'chunk';
      node.style.left = (i * kChunkWidth) + 'px';
      node.style.height = height + 'px';
      node.chunk = chunk;
      backgroundTodo.push([chunk, node])
      chunksNode.appendChild(node);
    }
    this.asyncSetTimelineChunkBackground(backgroundTodo)

    // Put a time marker roughly every 20 chunks.
    let expected = duration / chunks.length * 20;
    let interval = (10 ** Math.floor(Math.log10(expected)));
    let correction = Math.log10(expected / interval);
    correction = (correction < 0.33) ? 1 : (correction < 0.75) ? 2.5 : 5;
    interval *= correction;

    let time = start;
    while (time < end) {
      addTimestamp(time, ((time - start) / 1000) + ' ms');
      time += interval;
    }
    this.drawOverview();

  }

  drawOverview() {
    const height = 50;
    const kFactor = 2;
    let canvas = this.backgroundCanvas;
    canvas.height = height;
    canvas.width = window.innerWidth;
    let ctx = canvas.getContext('2d');
    let chunks = this.data.chunkSizes(canvas.width * kFactor);
    let max = chunks.max();
    ctx.clearRect(0, 0, canvas.width, height);
    ctx.fillStyle = 'white';
    ctx.beginPath();
    ctx.moveTo(0, height);
    for (let i = 0; i < chunks.length; i++) {
      ctx.lineTo(i / kFactor, height - chunks[i] / max * height);
    }
    ctx.lineTo(chunks.length, height);
    ctx.strokeStyle = 'white';
    ctx.stroke();
    ctx.closePath();
    ctx.fill();
    let imageData = canvas.toDataURL('image/webp', 0.2);
  }
}

export {TimelineTrackBase};