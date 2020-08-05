// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import CustomIcProcessor from "./ic-processor.mjs";
import {State} from './app-model.mjs';
import {MapProcessor, V8Map} from './map-processor.mjs';
import {Chunk} from './timeline.mjs';
import {$} from './helper.mjs';
import './ic-panel.mjs';
import './timeline-panel.mjs';
import './map-panel.mjs';
import './log-file-reader.mjs';
class App {
  #state
  #view;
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
    this.#state = new State();
    this.toggleSwitch = $('.theme-switch input[type="checkbox"]');
    this.toggleSwitch.addEventListener('change', e => this.switchTheme(e));
    // log file reader
    this.#view.logFileReader.addEventListener('fileuploadstart',
      e => this.handleFileUpload(e));
    this.#view.logFileReader.addEventListener('fileuploadend',
      e => this.handleDataUpload(e));
    // timeline panel
    this.#view.timelinePanel.addEventListener(
      'multimapselection', e => this.handleMultiMapSelection(e));
    this.#view.timelinePanel.addEventListener(
      'singlemapselection', e => this.handleSingleMapSelection(e));
    // map panel
    this.#view.mapPanel.addEventListener(
      'multimapselection', e => this.handleMultiMapSelection(e));
    this.#view.mapPanel.addEventListener(
      'singlemapselection', e => this.handleSingleMapSelection(e));
    this.#view.mapPanel.addEventListener(
      'sourcepositionselection', e => this.handleClickSourcePositions(e));
    // ic panel
    this.#view.icPanel.addEventListener(
      'ictimefilter', e => this.handleICTimeFilter(e));
    this.#view.icPanel.addEventListener(
      'singlemapselection', e => this.handleSingleMapSelection(e));
    this.#view.icPanel.addEventListener(
      'sourcepositionselection', e => this.handleClickSourcePositions(e));
  }
  handleMultiMapSelection(e){
    if (!(Array.isArray(e.entries)) || !e.entries){
      console.error("Maps not selected");
      return;
    }
    if(e.entries[0] instanceof V8Map){
      this.#view.mapPanel.mapEntries = e.entries;
    }
    else if(e.entries[0] instanceof Entry){
      console.log("IC Entry");
    }
    else {
      console.log("undefined");
    }
  }
  handleSingleMapSelection(e){
    if (!(Array.isArray(e.entries)) || !e.entries ||
     !(e.entries[0] instanceof V8Map)){
      console.error("No V8Map selected");
      return;
    }
    this.#state.map = e.entries[0];
    this.#view.mapTrack.selectedEntry = e.entries[0];
    this.#view.mapPanel.map = e.entries[0];
  }
  handleClickSourcePositions(e){
    //TODO(zcankara) Handle source position
    console.log("entry contsining source position: ", e.entries);
  }

  handleICTimeFilter(event) {
    this.#state.timeSelection.start = event.detail.startTime;
    this.#state.timeSelection.end = event.detail.endTime;
    this.#view.icTrack.data.selectTimeRange(this.#state.timeSelection.start,
      this.#state.timeSelection.end);
    this.#view.icPanel.filteredEntries = this.#view.icTrack.data.selection;
  }
  handleFileUpload(e){
    //TODO(zcankara) Set a state on the document.body. Exe: .loading, .loaded
    $('#container').style.display = 'none';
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
      //TODO(zcankara) Set the data of the State object first
      this.#state.icTimeline = icProcessor.processString(fileData.chunk);
      this.#view.icTrack.data = this.#state.icTimeline;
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
      this.#state.mapTimeline = timeline;
      this.#view.mapPanel.transitions = this.#state.mapTimeline.transitions;
      this.#view.mapTrack.data = this.#state.mapTimeline;
      this.#state.chunks = this.#view.mapTrack.chunks;
      this.#view.mapPanel.timeline = this.#state.mapTimeline;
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
