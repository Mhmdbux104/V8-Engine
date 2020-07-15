// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import CustomIcProcessor from "./ic-processor.mjs";
import {State} from './map-model.mjs';
import {MapProcessor} from './map-processor.mjs';
import './ic-panel.mjs';
import './timeline-panel.mjs';
import './map-panel.mjs';
import './log-file-reader.mjs';

//TODO(zcankara) Should I take those inside App Class as well
document.onkeydown = handleKeyDown;
function handleKeyDown(event) {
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





class App {
  constructor(mapPanelId, timelinePanelId, icPanelId) {
    //TODO(zcankara) app panel id's are required
    this.mapPanelId_ =  mapPanelId;
    this.timelinePanelId_ =  timelinePanelId;
    this.icPanelId_ =  icPanelId;
    this.icPanel_ = this.$(icPanelId);
    this.appState_ = Object.create(null);
  }
  $(id) { return document.querySelector(id); }

// Update application state
updateDocumentState(){
  document.state = this.appState_.state;
  try {
    document.state.timeline = this.appState_.timeline;
  } catch (error) {
    console.log(error);
    console.log("cannot assign timeline to state!");
  }
}

// Map event log processing
handleLoadTextMapProcessor(text) {
  let mapProcessor = new MapProcessor();
  return mapProcessor.processString(text);
}

// IC event file reading and log processing
static loadFileIC(file, icPanel, callback) {
  let reader = new FileReader();
  reader.onload = function(evt) {
    let icProcessor = new CustomIcProcessor();
    icProcessor.processString(this.result);
    let entries = icProcessor.entries;
    callback(entries, icPanel);
  }
  reader.readAsText(file);
  icPanel.initGroupKeySelect();
}

  static fileLoaded(entries, icPanel){
    icPanel.entries = entries;
    icPanel.count.innerHTML = entries.length;
  }

// call when a new file uploaded
  handleDataUpload(e) {
    this.appState_.timeline = e.detail;
    if(!e.detail) return;
    this.$('#container').style.display = 'block';
    // instantiate the app logic
    this.appState_.fileData = e.detail;
    this.appState_.state = new State('#map-panel','#timeline-panel');
    this.appState_.timeline = this.handleLoadTextMapProcessor(this.appState_.fileData.chunk);
    this.updateDocumentState();
    // process the IC explorer
    App.loadFileIC(this.appState_.fileData.file, this.icPanel_, App.fileLoaded);
  }

  handleMapAddressSearch(e) {
    if(!e.detail.isValidMap) return;
    document.state.map = e.detail.map;
  }

  showMaps(e) {
  // show maps on the view
  document.state.view.transitionView.showMaps(e.detail);
  }

  handleSelectIc(e){
  if(!e.detail) return;
  // Set selected IC events on the View
  document.state.filteredEntries = e.detail;
  }

}

export {App};
