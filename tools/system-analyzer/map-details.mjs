// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
import {V8CustomElement, defineCustomElement} from './helper.mjs';

defineCustomElement('map-details', (templateText) =>
 class MapDetails extends V8CustomElement {
  constructor() {
    super(templateText);
  }
  get mapDetails() {
    return this.$('#mapDetails');
  }

  updateMapDetails(map) {
    let details = '';
    if (map) {
      details += 'ID: ' + map.id;
      details += '\nSource location: ' + map.filePosition;
      details += '\n' + map.description;
    }
    this.mapDetails.innerText = details;
  }

});
