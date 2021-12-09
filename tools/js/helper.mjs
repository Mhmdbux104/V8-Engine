// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const KB = 1024;
const MB = KB * KB;
const GB = MB * KB;
const kMillis2Seconds = 1 / 1000;

// Define a custom html element.
function defineCustomElement(name, generator) {
  let htmlTemplatePath = name + "-template.html";
  fetch(htmlTemplatePath)
    .then((stream) => stream.text())
    .then((templateText) =>
      customElements.define(name, generator(templateText))
    );
}

// Get the offset in the 4GB virtual memory cage.
function calcOffsetInVMCage(address) {
  let mask = (1n << 32n) - 1n;
  let ret = Number(address & mask);
  return ret;
}

export { KB, MB, GB, kMillis2Seconds, defineCustomElement, calcOffsetInVMCage };
