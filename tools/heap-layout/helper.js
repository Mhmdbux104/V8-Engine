// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const KB = 1024;
const MB = KB * KB;
const GB = MB * KB;
const kMillis2Seconds = 1 / 1000;


const kSpaceNames = [
  'to_space',
  'from_space',
  'old_space',
  'map_space',
  'code_space',
  'large_object_space',
  'new_large_object_space',
  'code_large_object_space',
  'ro_space'
];

const kSpaceColors = [
  '#5b8ff9',
  '#5ad8a6',
  '#5d7092',
  '#f6bd16',
  '#e8684a',
  '#6dc8ec',
  '#9270ca',
  '#ff9d4d',
  '#269a99',
];

function getColorFromSpaceName(space_name) {
  const index = kSpaceNames.indexOf(space_name);
  return kSpaceColors[index];
}

function defineCustomElement(name, generator) {
  let htmlTemplatePath = name + '-template.html';
  fetch(htmlTemplatePath)
    .then(stream => stream.text())
    .then(templateText => customElements.define(name, generator(templateText)));
}

function calcOffsetInVMCage(address) {
  let mask = (1n << 32n) - 1n;
  let ret = Number(address & mask);
  return ret;
}
