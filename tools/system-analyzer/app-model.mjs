// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import {$} from './helper.mjs';
import { V8Map } from './map-processor.mjs';

class State {
  constructor(mapPanelId, timelinePanelId, mapTrackId, icTrackId) {
    this.mapPanel_ = $(mapPanelId);
    this.timelinePanel_ = $(timelinePanelId);
    this.mapTrack_ = $(mapTrackId);
    this.icTrack_ = $(icTrackId);
    this._navigation = new Navigation(this);
    this.timelinePanel_.addEventListener(
      'mapchange', e => this.handleMapChange(e));
    this.timelinePanel_.addEventListener(
      'showmaps', e => this.handleShowMaps(e));
    this.mapPanel_.addEventListener(
      'statemapchange', e => this.handleStateMapChange(e));
    this.mapPanel_.addEventListener(
      'selectmapdblclick', e => this.handleDblClickSelectMap(e));
    this.mapPanel_.addEventListener(
      'sourcepositionsclick', e => this.handleClickSourcePositions(e));
    this.mapTrack_.addEventListener(
      'updatechunks', e => this.handleChunkUpdate(e));
  }
  handleChunkUpdate(e){
    console.log("chunk update", e.detail)
  }
  get chunks(){
    //TODO(zcankara) for timeline dependency
    return this.mapTrack_.chunks;
  }

  handleMapChange(e){
    if (e.detail instanceof V8Map) this.selectedEntry = e.detail;
  }
  handleShowMaps(e){
    if (e.detail instanceof V8Map) this.mapPanel_.mapEntries = e.detail.filter();
  }
  set transitions(value) {
    this.mapPanel_.transitions = value;
  }
  set mapTimeline(value) {
    this.mapPanel_.timeline = value;
  }

  get nofChunks() {
    return this.timelinePanel.nofChunks;
  }
  set nofChunks(count) {
    this.timelinePanel.nofChunks = count;
  }
  get mapPanel() {
    return this.mapPanel_;
  }
  get timelinePanel() {
    return this.timelinePanel_;
  }
  get navigation() {
    return this._navigation
  }
  get selectedEntry() {
    return this.timelinePanel.selectedEntry;
  }
  set selectedEntry(value) {
    if(!value) return;
    this.timelinePanel.selectedEntry = value;
    this.mapTrack_.selectedEntry = value;
    this._navigation.updateUrl();
    this.mapPanel.map = value;
  }
  get entries() {
    if (!this.selectedEntry) return {};
    return {
      selectedEntry: this.selectedEntry.id, time: this.selectedEntry.time
    }
  }

  handleClickSourcePositions(e){
    //TODO(zcankara) Handle source position
    console.log("source position map detail: ", e.detail);
  }

  handleDblClickSelectMap(e){
    //TODO(zcankara) Handle double clicked map
    console.log("double clicked map: ", e.detail);
  }

  handleStateMapChange(e){
    this.selectedEntry = e.detail;
  }

}

class Navigation {
  constructor(state) {
    this.state = state;
  }
  get selectedEntry() {
    return this.state.selectedEntry
  }
  set selectedEntry(value) {
    this.state.selectedEntry = value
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
    if (!this.selectedEntry) return;
    if (this.selectedEntry.children.length != 1) return;
    this.selectedEntry = this.selectedEntry.children[0].to;
  }

  selectPrevEdge() {
    if (!this.selectedEntry) return;
    if (!this.selectedEntry.parent()) return;
    this.selectedEntry = this.selectedEntry.parent();
  }

  selectDefaultSelectedEntry() {
    this.selectedEntry = this.chunks[0].at(0);
  }
  moveInChunks(next) {
    if (!this.selectedEntry) return this.selectDefaultSelectedEntry();
    let chunkIndex = this.selectedEntry.chunkIndex(this.chunks);
    let chunk = this.chunks[chunkIndex];
    let index = chunk.indexOf(this.selectedEntry);
    if (next) {
      chunk = chunk.next(this.chunks);
    } else {
      chunk = chunk.prev(this.chunks);
    }
    if (!chunk) return;
    index = Math.min(index, chunk.size() - 1);
    this.selectedEntry = chunk.at(index);
  }

  moveInChunk(delta) {
    if (!this.selectedEntry) return this.selectDefaultSelectedEntry();
    let chunkIndex = this.selectedEntry.chunkIndex(this.chunks)
    let chunk = this.chunks[chunkIndex];
    let index = chunk.indexOf(this.selectedEntry) + delta;
    let selectedEntry;
    if (index < 0) {
      selectedEntry = chunk.prev(this.chunks).last();
    } else if (index >= chunk.size()) {
      selectedEntry = chunk.next(this.chunks).first()
    } else {
      selectedEntry = chunk.at(index);
    }
    this.selectedEntry = selectedEntry;
  }

  updateUrl() {
    let entries = this.state.entries;
    let params = new URLSearchParams(entries);
    window.history.pushState(entries, '', '?' + params.toString());
  }
}


export { State };