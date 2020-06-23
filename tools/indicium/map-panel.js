// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

'use strict';

defineCustomElement('map-panel', (templateText) =>
 class MapPanel extends HTMLElement {
  constructor() {
    super();
    const shadowRoot = this.attachShadow({mode: 'open'});
    shadowRoot.innerHTML = templateText;
    this.transitionViewSelect.addEventListener(
        'mousemove', e => this.handleTransitionViewChange(e));
    this.$('#searchBarBtn').addEventListener(
        'click', e => this.handleSearchBar(e));

    this._data = undefined;
    this.selection = undefined;
    // ZC: store state data here
    this.timeline = undefined;
  }

  connectedCallback() {
    // ZC: What is connected Call back
  }

  dataChanged() {
    /*
    this.selection = {categories: {}};
    this.resetUI(true);
    this.populateIsolateSelect();
    this.handleIsolateChange();
    this.$('#dataSelectionSection').style.display = 'block';
    */
  }

  set data(value) {
    /*
    this._data = value;
    this.dataChanged();
    */
  }

  get data() {
    return this._data;
  }

  get selectedData() {
    // ZC: might become useful laters
    return this._data;
  }

  $(id) {
    return this.shadowRoot.querySelector(id);
  }

  querySelectorAll(query) {
    return this.shadowRoot.querySelectorAll(query);
  }

  get transitionViewSelect() {
    return this.$('#transitionView');
  }

  get searchBarSelect() {
    return this.$('#searchBar');
  }

  get mapDetailsSelect() {
    return this.$('#mapDetails');
  }

  get tooltipSelect() {
    return this.$('#tooltip');
  }
  get tooltipContentsSelect() {
    return this.$('#tooltipContents');
  }

  handleTransitionViewChange(e){
    this.tooltipSelect.style.left = e.pageX + "px";
    this.tooltipSelect.style.top = e.pageY + "px";
    let map = e.target.map;
    if (map) {
        this.tooltipContentsSelect.innerText = map.description;
    }
  }

  handleSearchBar(e){
    let searchBar = this.$('#searchBarInput');
    let searchBarInput = searchBar.value;
    let selectedMap = V8Map.get(searchBarInput);
    if(selectedMap){
      let map = selectedMap;
      // ZC: Set the state of the view
      searchBar.className = "green";
      document.state.map = map;
    } else {
      searchBar.className = "red";
    }
  }
});
