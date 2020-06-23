// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

'use strict';

let entries = [];

export let properties = ['type', 'category', 'functionName', 'filePosition',
  'state', 'key', 'map', 'reason', 'file',
];

// For compatibility with console scripts:
print = console.log;


export class Group {
  constructor(property, key, entry) {
    this.property = property;
    this.key = key;
    this.count = 1;
    this.entries = [entry];
    this.percentage = undefined;
    this.groups = undefined;
  }

  add(entry) {
    this.count++;
    this.entries.push(entry)
  }

  createSubGroups() {
    this.groups = {};
    for (let i = 0; i < properties.length; i++) {
      let subProperty = properties[i];
      if (this.property == subProperty) continue;
      this.groups[subProperty] = groupBy(this.entries, subProperty);
    }
  }
}
