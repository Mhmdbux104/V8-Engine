// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import {$} from './helper.mjs';

class State {
  constructor(mapPanelId, timelinePanelId) {
    this._timeline = undefined;
    this.mapPanel_ = $(mapPanelId);
    this.timelinePanel_ = $(timelinePanelId);
    this._mapView = new MapView(this, mapPanelId);
    this._navigation = new Navigation(this);
    this.timelinePanel_.addEventListener(
      'mapchange', e => this.handleMapChange(e));
    this.timelinePanel_.addEventListener(
      'showmaps', e => this.handleShowMaps(e));
  }
  handleMapChange(e){
    this.map = e.detail;
  }
  handleShowMaps(e){
    this.mapPanel_.showMaps(e.detail.getUniqueTransitions());
  }

  set filteredEntries(value) {
    this._filteredEntries = value;
    if (this._filteredEntries) {
      //TODO(zcankara) update timeline view
    }
  }
  get filteredEntries() {
    return this._filteredEntries;
  }
  get timeline() {
    return this._timeline;
  }
  set timeline(value) {
    this._timeline = value;
    this.timelinePanel.timelineEntries = value;
    this.timelinePanel.updateTimeline(this.map);
    this.mapPanel_.updateStats(this.timeline);
  }
  get chunks() {
    return this.timelinePanel.chunks;
  }
  get nofChunks() {
    return this.timelinePanel.nofChunks;
  }
  set nofChunks(count) {
    this.timelinePanel.nofChunks = count;
    this.timelinePanel.updateTimeline(this.map);
  }
  get mapPanel() {
    return this.mapPanel_;
  }
  get timelinePanel() {
    return this.timelinePanel_;
  }
  get mapView() {
    return this._mapView;
  }
  get navigation() {
    return this._navigation
  }
  get map() {
    return this.timelinePanel.map;
  }
  set map(value) {
    if(!value) return;
    this.timelinePanel.map = value;
    this._navigation.updateUrl();
    this.mapPanel_.showMap(this.map);
  }

  get entries() {
    if (!this.map) return {};
    return {
      map: this.map.id, time: this.map.time
    }
  }
}

class Navigation {
  constructor(state) {
    this.state = state;
  }
  get map() {
    return this.state.map
  }
  set map(value) {
    this.state.map = value
  }
  get chunks() {
    return this.state.chunks
  }

  increaseTimelineResolution() {
    this.state.nofChunks *= 1.5;
  }

  decreaseTimelineResolution() {
    this.state.nofChunks /= 1.5;
  }

  selectNextEdge() {
    if (!this.map) return;
    if (this.map.children.length != 1) return;
    this.map = this.map.children[0].to;
  }

  selectPrevEdge() {
    if (!this.map) return;
    if (!this.map.parent()) return;
    this.map = this.map.parent();
  }

  selectDefaultMap() {
    this.map = this.chunks[0].at(0);
  }
  moveInChunks(next) {
    if (!this.map) return this.selectDefaultMap();
    let chunkIndex = this.map.chunkIndex(this.chunks);
    let chunk = this.chunks[chunkIndex];
    let index = chunk.indexOf(this.map);
    if (next) {
      chunk = chunk.next(this.chunks);
    } else {
      chunk = chunk.prev(this.chunks);
    }
    if (!chunk) return;
    index = Math.min(index, chunk.size() - 1);
    this.map = chunk.at(index);
  }

  moveInChunk(delta) {
    if (!this.map) return this.selectDefaultMap();
    let chunkIndex = this.map.chunkIndex(this.chunks)
    let chunk = this.chunks[chunkIndex];
    let index = chunk.indexOf(this.map) + delta;
    let map;
    if (index < 0) {
      map = chunk.prev(this.chunks).last();
    } else if (index >= chunk.size()) {
      map = chunk.next(this.chunks).first()
    } else {
      map = chunk.at(index);
    }
    this.map = map;
  }

  updateUrl() {
    let entries = this.state.entries;
    let params = new URLSearchParams(entries);
    window.history.pushState(entries, '', '?' + params.toString());
  }
}

class MapView {
  constructor(state, mapPanelId) {
    this.mapPanel_ = $(mapPanelId);
    this.state = state;
    this.mapPanel_.transitionView = state;
    this.isLocked = false;
    this._filteredEntries = [];
  }
  get chunks() {
    return this.state.chunks
  }
  get timeline() {
    return this.state.timeline
  }
  get map() {
    return this.state.map
  }
}

export { State };
