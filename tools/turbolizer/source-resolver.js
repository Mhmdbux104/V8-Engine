// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function sourcePositionLe(a, b) {
  if (a.inliningId == b.inliningId) {
    return a.scriptOffset - b.scriptOffset;
  }
  return a.inliningId - b.inliningId;
}

function sourcePositionEq(a, b) {
  return a.inliningId == b.inliningId &&
    a.scriptOffset == b.scriptOffset;
}

function sourcePositionToStringKey(sourcePosition) {
  if (!sourcePosition) return "undefined";
  return "" + sourcePosition.inliningId + ":" + sourcePosition.scriptOffset;
}

class SourceResolver {
  constructor() {
    // Maps node ids to source positions.
    this.nodePositionMap = [];
    // Maps source ids to source objects.
    this.sources = [];
    // Maps inlining ids to inlining objects.
    this.inlinings = [];
    // Maps source position keys to inlinings.
    this.inliningsMap = new Map();
  }

  setSources(sources) {
    if (!sources) return;
    for (let [sourceId, source] of Object.entries(sources)) {
      this.sources[sourceId] = source;
      this.sources[sourceId].sourcePositions = [];
    }
  }

  setInlinings(inlinings) {
    if (!inlinings) return;
    for (const [inliningId, inlining] of Object.entries(inlinings)) {
      this.inlinings[inliningId] = inlining;
      this.inliningsMap.set(sourcePositionToStringKey(inlining.inliningPosition), inlining);
    }
    // This is a default entry for the script itself that helps
    // keep other code more uniform.
    this.inlinings[-1] = { sourceId: -1 };
  }

  setNodePositionMap(map) {
    if (!map) return;
    if (typeof map[0] != 'object') return;

    for (const [nodeId, sourcePosition] of Object.entries(map)) {
      if (sourcePosition == undefined)
        console.log(nodeId, sourcePosition);
      const inliningId = sourcePosition.inliningId;
      const sourceId = this.inlinings[inliningId].sourceId;
      this.sources[sourceId].sourcePositions.push(sourcePosition);
      this.nodePositionMap[nodeId] = sourcePosition;
    }
    for (const [sourceId, source] of Object.entries(this.sources)) {
      source.sourcePositions = sortUnique(source.sourcePositions,
        sourcePositionLe, sourcePositionEq);
    }
  }

  forEachSource(f) {
    this.sources.forEach(f);
  }

  translateToSourceId(sourceId, location) {
    console.log("translateToSourceId", sourceId, location);
    for (const position of this.getInlineStack(location)) {
      let inlining = this.inlinings[position.inliningId];
      if (inlining.sourceId == sourceId) {
        console.log(inlining);
        return position;
      }
    }
    return location;
  }

  addInliningPositions(sourcePosition, locations) {
    let inlining = this.inliningsMap.get(sourcePositionToStringKey(sourcePosition));
    if (!inlining) return;
    let sourceId = inlining.sourceId
    const source = this.sources[sourceId];
    for (const sp of source.sourcePositions) {
      locations.push(sp);
      this.addInliningPositions(sp, locations);
    }
  }

  sourcePositionFor(sourceId, scriptOffset) {

    if (!this.sources[sourceId]) {
      console.log("sourcePositionFor", sourceId, scriptOffset, " -> ", null);
      return null;
    }
    let list = this.sources[sourceId].sourcePositions;
    for (let i = 0; i < list.length; i++) {
      const sourcePosition = list[i]
      let position = sourcePosition.scriptOffset;
      let nextPosition = list[Math.min(i + 1, list.length - 1)].scriptOffset;
      if ((position <= scriptOffset && scriptOffset < nextPosition)) {
        console.log("sourcePositionFor", sourceId, scriptOffset, " -> ", sourcePosition);
        return sourcePosition;
      }
    }
    console.log("sourcePositionFor", sourceId, scriptOffset, " -> ", null);
    return null;
  }

  getInlineStack(sourcePosition) {
    if (!sourcePosition) {
      return [];
    }
    let inliningStack = [];
    let cur = sourcePosition;
    while (cur && cur.inliningId != -1) {
      inliningStack.push(cur);
      let inlining = this.inlinings[cur.inliningId];
      if (!inlining) {
        break;
      }
      cur = inlining.inliningPosition;
    }
    if (cur && cur.inliningId == -1) {
      inliningStack.push(cur);
    }
    return inliningStack;
  }

  appendSourcePositionsFor(sourceId, range, locations) {
    console.log("appendSourcePositionsFor", sourceId, range, locations);
    let list = this.sources[sourceId].sourcePositions;
    console.log("sortedPositionList", list);
    for (let i = 0; i < list.length; i++) {
      const sourcePosition = list[i]
      let position = sourcePosition.scriptOffset;
      let nextPosition = list[Math.min(i + 1, list.length - 1)].scriptOffset;
      if ((position <= range.pos_start && range.pos_start < nextPosition)
        || (range.pos_start <= position && position <= range.pos_end)) {
        console.log(i, " : ", position, " -> ", sourcePosition);
        locations.push(sourcePosition);
      }
    }
  }

  rangeFromNodeId(newLocation) {
    if (this.nodePositionMap
      && this.nodePositionMap[newLocation.node_id]
      && this.nodePositionMap[newLocation.node_id].scriptOffset) {
      newLocation.pos_start = this.nodePositionMap[newLocation.node_id].scriptOffset;
      newLocation.pos_end = newLocation.pos_start + 1;
    }
  }
}
