// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const KB = 1024;
const MB = KB * KB;
const GB = MB * KB;
const kMillis2Seconds = 1 / 1000;

function formatBytes(bytes) {
  const units = ['B', 'KiB', 'MiB', 'GiB'];
  const divisor = 1024;
  let index = 0;
  while (index < units.length && bytes >= divisor) {
    index++;
    bytes /= divisor;
  }
  return bytes.toFixed(2) + units[index];
}

function formatSeconds(millis) {
  return (millis * kMillis2Seconds).toFixed(2) + 's';
}

function defineCustomElement(name, generator) {
  let htmlTemplatePath = name + '-template.html';
  fetch(htmlTemplatePath)
      .then(stream => stream.text())
      .then(
          templateText => customElements.define(name, generator(templateText)));
}

// DOM Helpers
function removeAllChildren(node) {
  let range = document.createRange();
  range.selectNodeContents(node);
  range.deleteContents();
}

function $(id) {
  return document.querySelector(id)
}

class ColorPalette {
  constructor(){
    this.theme = "darkTheme";
    this.darkTheme = {
      backgroundColor: '#000000',
      surfaceColor: '#121212',
      primaryColor: '#BB86FC',
      secondaryColor: '#03DAC6',
      onSurfaceColor: '#ffffff',
      onBackgroundColor: '#f5f0f0',
      onPrimaryColor: '#000000',
      onSecondaryColor: '#000000',
      defaultColor: '#9B6EDC',
      errorColor: '#CF6679',
      mapBackgroundColor: '#5e5454',
      timelineBackgroundColor: '#1f1f1f',
      red: '#dc6eae',
      green: '#aedc6e',
      yellow: '#EEFF41',
      blue: '#6e77dc',
      orange: '#dc9b6e',
      violet: '#d26edc'
    };
    this.lightTheme = {
      backgroundColor: '#FFFFFF',
      surfaceColor: '#FFFFFF',
      primaryColor: '#6200EE',
      secondaryColor: '#03DAC5',
      onSurfaceColor: '#000000',
      onBackgroundColor: '#000000',
      onPrimaryColor: '#FFFFFF',
      onSecondaryColor: '#000000',
      defaultColor: '#3700B3',
      errorColor: '#B00020',
      mapBackgroundColor: '#5e5454',
      timelineBackgroundColor:  '#EEEEEE',
      green:'#7db300',
      yellow: '#FFFF00',
      blue: '#0024b3',
      orange:'#b33600',
      violet: '#8f00b3',
      red: '#B71C1C'
    };
  }
  setTheme(value){
    this.theme = value;
  }

  getTheme(){
    return this.theme;
  }

  getColorPalette(){
    if(this.theme === "darkTheme"){
      return this.darkTheme;
    }
    return this.lightTheme;
  }

  getColor(color){
    let palette = this.getColorPalette();
    return palette[color];
  }
}

const palette = new ColorPalette();

function transitionTypeToColor(type) {
  switch (type) {
    case 'new':
      return palette.getColor('green');
    case 'Normalize':
      return palette.getColor('violet');
    case 'SlowToFast':
      return palette.getColor('orange');
    case 'InitialMap':
      return palette.getColor('yellow');
    case 'Transition':
      return palette.getColor('primaryColor');
    case 'ReplaceDescriptors':
      return palette.getColor('red');
  }
  return palette.getColor('primaryColor');
}


function div(classes) {
  let node = document.createElement('div');
  if (classes !== void 0) {
    if (typeof classes === 'string') {
      node.classList.add(classes);
    } else {
      classes.forEach(cls => node.classList.add(cls));
    }
  }
  return node;
}

class V8CustomElement extends HTMLElement {
  constructor(templateText) {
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

  div(classes) {return div(classes)}

  table(className) {
    let node = document.createElement('table')
    if (className) node.classList.add(className)
    return node;
  }

  td(textOrNode) {
    let node = document.createElement('td');
    if (typeof textOrNode === 'object') {
      node.appendChild(textOrNode);
    } else {
      node.innerText = textOrNode;
    }
    return node;
  }

  tr(){
    return document.createElement('tr');
  }

  removeAllChildren(node) { return removeAllChildren(node); }
}

export {defineCustomElement, V8CustomElement, removeAllChildren, $, div, palette, transitionTypeToColor};
