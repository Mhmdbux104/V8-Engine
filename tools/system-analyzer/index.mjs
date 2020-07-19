// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import CustomIcProcessor from "./ic-processor.mjs";
import {State} from './map-model.mjs';
import {MapProcessor} from './map-processor.mjs';
import {palette} from './helper.mjs';
import './ic-panel.mjs';
import './timeline-panel.mjs';
import './map-panel.mjs';
import './log-file-reader.mjs';

class App {
  constructor(mapPanelId, timelinePanelId, icPanelId) {
    this.mapPanelId_ =  mapPanelId;
    this.timelinePanelId_ =  timelinePanelId;
    this.icPanelId_ =  icPanelId;
    this.icPanel_ = this.$(icPanelId);
    this.changeTheme();
    document.addEventListener('keydown', e => this.handleKeyDown(e));
    this.$('#themeBtn').value = "Dark Theme";
    this.fileLoaded = false;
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
      this.icPanel_.entries = entries;
      this.icPanel_.count.innerHTML = entries.length;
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
      document.state.timeline = this.handleLoadTextMapProcessor(fileData.chunk);
    } catch (error) {
      console.log(error);
    }
    this.loadICLogFile(fileData);
    this.fileLoaded = true;
  }

  handleMapAddressSearch(e) {
    if(!e.detail.isValidMap) return;
    document.state.map = e.detail.map;
  }

  handleShowMaps(e) {
    //document.state.view.transitionView.showMaps(e.detail);
    document.state.mapPanel.showMaps(e.detail);
  }

  handleSelectIc(e){
    if(!e.detail) return;
    // Set selected IC events on the View
    document.state.filteredEntries = e.detail;
  }


  changeTheme(e){
    let currentvalue = this.$('#themeBtn').value;
    if(currentvalue == "Dark Theme" && !this.fileLoaded){
      this.$('#themeBtn').value = "Light Theme";
      this.$('#themeBtn').innerHTML = "Light Theme";
      palette.setTheme("lightTheme");
      this.$(':root').style.setProperty('--background-color', '#FFFFFF');
      this.$(':root').style.setProperty('--surface-color', '#FFFFFF');
      this.$(':root').style.setProperty('--primary-color', '#6200EE');
      this.$(':root').style.setProperty('--secondary-color', '#03DAC5');
      this.$(':root').style.setProperty('--on-surface-color', '#000000');
      this.$(':root').style.setProperty('--on-background-color', '#000000');
      this.$(':root').style.setProperty('--on-primary-color', '#FFFFFF');
      this.$(':root').style.setProperty('--on-secondary-color', '#000000');
      this.$(':root').style.setProperty('--default-color', '#3700B3');
      this.$(':root').style.setProperty('--error-color', '#B00020');
      this.$(':root').style.setProperty('--map-background-color', '#5e5454');
      this.$(':root').style.setProperty('--timeline-background-color', '#EEEEEE');
      this.$(':root').style.setProperty('--green', '#7db300');
      this.$(':root').style.setProperty('--yellow', '#FFFF00');
      this.$(':root').style.setProperty('--blue', '#0024b3');
      this.$(':root').style.setProperty('--orange', '#b33600');
      this.$(':root').style.setProperty('--violet', '#8f00b3');
      this.$(':root').style.setProperty('--red', '#B71C1C');
    }
    if(currentvalue == "Light Theme" && !this.fileLoaded) {
      this.$('#themeBtn').value = "Dark Theme";
      this.$('#themeBtn').innerHTML = "Dark Theme";
      palette.setTheme("darkTheme");
      this.$(':root').style.setProperty('--background-color', '#000000');
      this.$(':root').style.setProperty('--surface-color', '#121212');
      this.$(':root').style.setProperty('--primary-color', '#BB86FC');
      this.$(':root').style.setProperty('--secondary-color', '#03DAC6');
      this.$(':root').style.setProperty('--on-surface-color', '#ffffff');
      this.$(':root').style.setProperty('--on-background-color', '#f5f0f0');
      this.$(':root').style.setProperty('--on-primary-color', '#000000');
      this.$(':root').style.setProperty('--on-secondary-color', '#000000');
      this.$(':root').style.setProperty('--default-color', '#9B6EDC');
      this.$(':root').style.setProperty('--error-color', '#CF6679');
      this.$(':root').style.setProperty('--map-background-color', '#5e5454');
      this.$(':root').style.setProperty('--timeline-background-color', '#1f1f1f');
      this.$(':root').style.setProperty('--red', '#dc6eae');
      this.$(':root').style.setProperty('--green', '#aedc6e');
      this.$(':root').style.setProperty('--yellow', '#EEFF41');
      this.$(':root').style.setProperty('--blue', '#6e77dc');
      this.$(':root').style.setProperty('--orange', '#dc9b6e');
      this.$(':root').style.setProperty('--violet', '#d26edc');
      this.$(':root').style.setProperty('--red', '#dc6eae');
      this.$(':root').style.setProperty('--green', '#aedc6e');
    }
  }
}

export {App};
