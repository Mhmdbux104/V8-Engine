// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import CustomIcProcessor from "./ic-processor.mjs";
import {State} from './app-model.mjs';
import {MapProcessor} from './map-processor.mjs';
import './ic-panel.mjs';
import './timeline-panel.mjs';
import './map-panel.mjs';
import './log-file-reader.mjs';
class App {
  #mapEntries;
  #icEntries;
  #timeSelection;
  constructor(fileReaderId, mapPanelId, timelinePanelId, icPanelId) {
    this.#timeSelection = {start: 0, end: Infinity};
    this.mapPanelId_ =  mapPanelId;
    this.timelinePanelId_ =  timelinePanelId;
    this.icPanelId_ =  icPanelId;
    this.icPanel_ = this.$(icPanelId);
    this.logFileReader_ = this.$(fileReaderId);
    this.logFileReader_.addEventListener('fileuploadstart',
      e => this.handleFileUpload(e));
    this.logFileReader_.addEventListener('fileuploadend',
      e => this.handleDataUpload(e));
    document.addEventListener('keydown', e => this.handleKeyDown(e));
    this.icPanel_.addEventListener(
      'ictimefilter', e => this.handleICTimeFilter(e));
    this.icPanel_.addEventListener(
      'mapclick', e => this.handleMapClick(e));
    this.icPanel_.addEventListener(
      'filepositionclick', e => this.handleFilePositionClick(e));
  }

  handleFileUpload(e){
    this.$('#container').style.display = 'none';
  }
  handleMapClick(e) {
    if(!e.detail.key) return;
     //TODO(zcankara) Direct the event based on the key and value
     console.log("map: ", e.detail.key);
  }
  handleFilePositionClick(e) {
    if(!e.detail.key) return;
    //TODO(zcankara) Direct the event based on the key and value
    console.log("filePosition: ", e.detail.key);
  }

  handleICTimeFilter(event) {
    if(!(event.detail.startTime && event.detail.endTime)) return;
    this.#timeSelection.start = event.detail.startTime;
    this.#timeSelection.end = event.detail.endTime;
    this.#icEntries.selectTimeRange(this.#timeSelection.start, this.#timeSelection.end);
    this.icPanel_.filteredEntries = this.#icEntries.selection;
  }


  $(id) { return document.querySelector(id); }

  handleKeyDown(event) {
    let nav = document.state.navigation;
    switch(event.key) {
      case "ArrowUp":
        event.preventDefault();
        if (event.shiftKey) {
          nav.selectPrevEdge();
        } else {
          nav.moveInChunk(-1);
        }
        return false;
      case "ArrowDown":
        event.preventDefault();
        if (event.shiftKey) {
          nav.selectNextEdge();
        } else {
          nav.moveInChunk(1);
        }
        return false;
      case "ArrowLeft":
        nav.moveInChunks(false);
        break;
      case "ArrowRight":
        nav.moveInChunks(true);
        break;
      case "+":
        nav.increaseTimelineResolution();
        break;
      case "-":
        nav.decreaseTimelineResolution();
        break;
    }
  }

  // Map event log processing
  handleLoadTextMapProcessor(text) {
    let mapProcessor = new MapProcessor();
    return mapProcessor.processString(text);
  }

  // IC event file reading and log processing
  loadICLogFile(fileData) {
    let reader = new FileReader();
    reader.onload = (evt) => {
      let icProcessor = new CustomIcProcessor();
      icProcessor.processString(fileData.chunk);
      let entries = icProcessor.entries;
      this.#icEntries = new Timeline(entries);
      this.icPanel_.filteredEntries = this.#icEntries.all;
      this.icPanel_.count.innerHTML = this.#icEntries.all.length;
    }
    reader.readAsText(fileData.file);
    this.icPanel_.initGroupKeySelect();
  }

  // call when a new file uploaded
  handleDataUpload(e) {
    if(!e.detail) return;
    this.$('#container').style.display = 'block';
    // instantiate the app logic
    let fileData = e.detail;
    document.state = new State(this.mapPanelId_, this.timelinePanelId_);
    try {
      let timeline = this.handleLoadTextMapProcessor(fileData.chunk);
      this.#mapEntries = new Timeline(timeline.values);
      document.state.timeline = timeline;
    } catch (error) {
      console.log(error);
    }
    this.loadICLogFile(fileData);
  }

  handleMapAddressSearch(e) {
    if(!e.detail.isValidMap) return;
    document.state.map = e.detail.map;
  }

  handleShowMaps(e) {
    document.state.mapPanel.mapEntries = e.detail;
  }

  handleSelectIc(e){
    if(!e.detail) return;
    // Set selected IC events on the View
    document.state.filteredEntries = e.detail;
  }
}

class Timeline {
  #entries;
  #filteredEntries;
  constructor(entries) {
    this.#entries = entries;
  }
  get all(){
    return this.#entries;
  }
  set all(value){
    this.#entries = value;
  }
  get selection(){
    return this.#filteredEntries;
  }
  set selection(value){
    this.#filteredEntries = value;
  }
  selectTimeRange(start, end){
    this.#filteredEntries =  this.all.filter(
      e => e.time >= start && e.time <= end);
  }
  getChunks(windowSizeMs){
    //TODO(zcankara) What is windowSizeMs
    //TODO(zcankara) How can I handle chunks, they processed in Timeline Class of Map Processor.mjs
    // any recommendations about making this class a wrapper of that class?
  }
}

export {App};
