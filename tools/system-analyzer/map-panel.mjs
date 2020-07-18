// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
import "./stats-panel.mjs";
import "./map-details.mjs";
import "./map-transitions.mjs";
import {V8Map} from "./map-processor.mjs";
import {defineCustomElement, V8CustomElement} from './helper.mjs';

defineCustomElement('map-panel', (templateText) =>
 class MapPanel extends V8CustomElement {
  constructor() {
    super(templateText);
    this.searchBarBtn.addEventListener(
        'click', e => this.handleSearchBar(e));
    this.addEventListener('change', e => this.handleMapShow(e))
    this.addEventListener(
      'handleUpdateMapDetails', e => this.handleUpdateMapDetails(e));
    //TODO(zcankara) Handle events reflected back to global state
    this.addEventListener(
      'handleIsLocked', e => this.handleIsLocked(e));
    this.addEventListener(
      'handleStateMapChange', e => this.handleStateMapChange(e));
  }

  // Custom Event handlers

  handleUpdateMapDetails(e){
    this.mapDetailsPanel.updateMapDetails(e.detail);
  }

  handleIsLocked(e){
    this.state.view.isLocked = e.detail;
  }

  handleStateMapChange(e){
    this.state.map = e.detail;
  }

  get statsPanel() {
    return this.$('#stats-panel');
  }

  get mapTransitionsPanel() {
    return this.$('#map-transitions');
  }

  get mapDetailsPanel() {
    return this.$('#map-details');
  }

  get searchBarBtn() {
    return this.$('#searchBarBtn');
  }

  /*
  get transitionView() {
    return this.$('#transitionView');
  }
  */

  get searchBar() {
    return this.$('#searchBar');
  }

  get mapDetails() {
    return this.mapDetailsPanel.mapDetails;
  }

  // send a timeline to the stats-panel
  get timeline() {
    return this.statsPanel.timeline;
  }
  set timeline(value) {
    console.assert(value !== undefined, "timeline undefined!");
    this.statsPanel.timeline = value;
    this.statsPanel.update();
  }

  handleSearchBar(e){
    let dataModel = Object.create(null);
    let searchBar = this.$('#searchBarInput');
    let searchBarInput = searchBar.value;
    //access the map from model cache
    let selectedMap = V8Map.get(searchBarInput);
    if(selectedMap){
      dataModel.isValidMap = true;
      dataModel.map = selectedMap;
      searchBar.className = "success";
    } else {
      dataModel.isValidMap = false;
      searchBar.className = "failure";
    }
    this.dispatchEvent(new CustomEvent(
      'click', {bubbles: true, composed: true, detail: dataModel}));
  }

  //TODO(zcankara) VIEW RELATED
  updateStats(timeline) {
    this.timeline = timeline;
  }

  updateMapDetails(map) {
    this.mapDetailsPanel.updateMapDetails(map);
  }

  //TODO(zcankara) TRANSITION VIEW METHODS
  set transitionView(state){
    this.state = state;
    this.mapTransitionsPanel.transitionViewChange();
  }

  selectMap(map) {
    this.mapTransitionsPanel.selectMap(map);
  }

  showMap(map) {
    this.mapTransitionsPanel.showMap(map);
  }

  showMaps(list) {
    this.mapTransitionsPanel.showMaps(list);
  }

  _showMaps(list) {
    this.mapTransitionsPanel._showMaps(list);
  }

  addMapAndParentTransitions(map) {
    this.mapTransitionsPanel.addMapAndParentTransitions(map);
  }

  addMapNode(map) {
    this.mapTransitionsPanel.addMapNode(map);
  }

  addSubtransitions(map) {
    this.mapTransitionsPanel.addSubtransitions(map);
  }

  addTransitionEdge(map) {
    this.mapTransitionsPanel.addTransitionEdge(map);
  }

  addTransitionTo(map) {
    his.mapTransitionsPanel.addTransitionTo(map);
  }

  toggleSubtree(event, node) {
    this.mapTransitionsPanel.toggleSubtree(event, node);
  }

});

