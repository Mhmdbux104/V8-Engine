// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

defineCustomElement('stats-panel', (templateText) =>
 class StatsPanel extends HTMLElement {
  constructor() {
    super();
    const shadowRoot = this.attachShadow({mode: 'open'});
    shadowRoot.innerHTML = templateText;
  }

  $(id) {
    return this.shadowRoot.querySelector(id);
  }

  querySelectorAll(query) {
    return this.shadowRoot.querySelectorAll(query);
  }

  get statsSelect() {
    return this.$('#stats');
  }

  set data(value) {
    this._data = value;
  }

  get data() {
    return this._data;
  }

  isValid() {
    return this.data;
  }

  stateChanged() {
    if (this.isValid()) {
      // do smt
    } else {
      // do smt
    }
  }

  hide() {
    this.$('#container').style.display = 'none';
  }

  show() {
    this.$('#container').style.display = 'block';
  }
});
