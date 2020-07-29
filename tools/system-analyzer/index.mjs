// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import CustomIcProcessor from "./ic-processor.mjs";
import {State, Navigation} from './app-model.mjs';
import {MapProcessor, V8Map} from './map-processor.mjs';
import {$} from './helper.mjs';
import './ic-panel.mjs';
import './timeline-panel.mjs';
import './map-panel.mjs';
import './log-file-reader.mjs';
class App {
  #timeSelection = {start: 0, end: Infinity};
  #view;
  #navigation;
  constructor(fileReaderId, mapPanelId, timelinePanelId,
      icPanelId, mapTrackId, icTrackId) {
    this.#view = {
      logFileReader: $(fileReaderId),
      icPanel: $(icPanelId),
      mapPanel: $(mapPanelId),
      timelinePanel: $(timelinePanelId),
      mapTrack: $(mapTrackId),
      icTrack: $(icTrackId),
    }
    document.state = new State(this.#view);
    this.#navigation = new Navigation(document.state, this.#view);
    this.#view.logFileReader.addEventListener('fileuploadstart',
      e => this.handleFileUpload(e));
    this.#view.logFileReader.addEventListener('fileuploadend',
      e => this.handleDataUpload(e));
    document.addEventListener('keydown', e => this.handleKeyDown(e));
    this.toggleSwitch = $('.theme-switch input[type="checkbox"]');
    this.toggleSwitch.addEventListener('change', e => this.switchTheme(e));
    this.#view.timelinePanel.addEventListener(
      'mapchange', e => this.handleMapChange(e));
    this.#view.timelinePanel.addEventListener(
      'showmaps', e => this.handleShowMaps(e));
    this.#view.mapPanel.addEventListener(
      'mapchange', e => this.handleMapChange(e));
    this.#view.mapPanel.addEventListener(
      'selectmapdblclick', e => this.handleDblClickSelectMap(e));
    this.#view.mapPanel.addEventListener(
      'sourcepositionsclick', e => this.handleClickSourcePositions(e));
    this.#view.icPanel.addEventListener(
      'ictimefilter', e => this.handleICTimeFilter(e));
    this.#view.icPanel.addEventListener(
      'mapclick', e => this.handleMapClick(e));
    this.#view.mapPanel.addEventListener(
        'click', e => this.handleMapAddressSearch(e));
    this.#view.mapPanel.addEventListener(
      'change', e => this.handleShowMapsChange(e));
    this.#view.icPanel.addEventListener(
      'filepositionclick', e => this.handleFilePositionClick(e));
  }
  handleMapClick(e) {
    //TODO(zcankara) Direct the event based on the key and value
    console.log("map: ", e.detail.key);
  }
  handleFilePositionClick(e) {
    //TODO(zcankara) Direct the event based on the key and value
    console.log("filePosition: ", e.detail.key);
  }
  handleClickSourcePositions(e){
    //TODO(zcankara) Handle source position
    console.log("source position map detail: ", e.detail);
  }
  handleDblClickSelectMap(e){
    //TODO(zcankara) Handle double clicked map
    console.log("double clicked map: ", e.detail);
  }
  handleMapChange(e){
    if (!(e.detail instanceof V8Map)){
      console.error("selected entry not a V8Map instance");
      return;
    }
    document.state.map = e.detail;
    this.#view.mapTrack.selectedEntry = e.detail;
    this.#navigation.updateUrl();
    this.#view.mapPanel.map = e.detail;
  }
  handleShowMaps(e){
    if (!(e.detail instanceof V8Map)){
      console.error("selected entry not a V8Map instance");
      return;
    }
    this.#view.mapPanel.mapEntries = e.detail.filter();
  }
  handleICTimeFilter(event) {
    this.#timeSelection.start = event.detail.startTime;
    this.#timeSelection.end = event.detail.endTime;
    this.#view.icTrack.data.selectTimeRange(this.#timeSelection.start,
      this.#timeSelection.end);
    this.#view.icPanel.filteredEntries = this.#view.icTrack.data.selection;
  }
  handleMapAddressSearch(e) {
    if(!e.detail.map) return;
    document.state.map = e.detail.map;
    this.#view.mapTrack.selectedEntry = e.detail.map;
    this.#navigation.updateUrl();
    this.#view.mapPanel.map = e.detail.map;
  }
  handleShowMapsChange(e) {
    this.#view.mapPanel.mapEntries = e.detail;
  }
  get view(){
    return this.#view;
  }
  get navigation(){
    return this.#navigation;
  }
  handleFileUpload(e){
    $('#container').style.display = 'none';
  }
  handleKeyDown(event) {
    let nav = this.#navigation;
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
        this.#view.timelinePanel.nofChunks *= 1.5;
        document.state.nofChunks *= 1.5;
        break;
      case "-":
        this.#view.timelinePanel.nofChunks /= 1.5;
        document.state.nofChunks /= 1.5;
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
      //TODO(zcankara) Assign timeline directly to the ic panel
      //TODO(zcankara) Exe: this.#icPanel.timeline = document.state.icTimeline
      this.#view.icTrack.data = icProcessor.processString(fileData.chunk);
      this.#view.icPanel.filteredEntries = this.#view.icTrack.data.all;
      this.#view.icPanel.count.innerHTML = this.#view.icTrack.data.all.length;
    }
    reader.readAsText(fileData.file);
    this.#view.icPanel.initGroupKeySelect();
  }

  // call when a new file uploaded
  handleDataUpload(e) {
    if(!e.detail) return;
    $('#container').style.display = 'block';
    // instantiate the app logic
    let fileData = e.detail;
    try {
      const timeline = this.handleLoadTextMapProcessor(fileData.chunk);
      // Transitions must be set before timeline for stats panel.
      this.#view.mapPanel.transitions = timeline.transitions;
      this.#view.mapTrack.data = timeline;
      document.state.chunks = this.#view.mapTrack.chunks;
      this.#view.mapPanel.timeline = timeline;
    } catch (error) {
      console.log(error);
    }
    this.loadICLogFile(fileData);
    this.fileLoaded = true;
  }

  switchTheme(event) {
    if(this.fileLoaded) return;
    document.documentElement.dataset.theme =
      event.target.checked ? 'dark' : 'light';
  }
}


export {App};
