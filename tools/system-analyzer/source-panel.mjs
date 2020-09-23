// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
import { V8CustomElement, defineCustomElement } from "./helper.mjs";
import { SelectionEvent, FocusEvent } from "./events.mjs";
import { MapLogEvent } from "./log/map.mjs";
import { IcLogEvent } from "./log/ic.mjs";

defineCustomElement(
  "source-panel",
  (templateText) =>
    class SourcePanel extends V8CustomElement {
      #selectedSourcePositions;
      #scripts = [];
      #script;
      constructor() {
        super(templateText);
        this.scriptDropdown.addEventListener(
          'change', e => this.handleSelectScript(e));
      }
      get script() {
        return this.$('#script');
      }
      get scriptNode() {
        return this.$('.scriptNode');
      }
      set script(script) {
        this.#script = script;
        this.renderSourcePanel();
      }
      set selectedSourcePositions(sourcePositions) {
        this.#selectedSourcePositions = sourcePositions;
      }
      get selectedSourcePositions() {
        return this.#selectedSourcePositions;
      }
      set data(value) {
        this.#scripts = value;
        this.initializeScriptDropdown();
        this.script = this.#scripts[0];
      }
      get scriptDropdown() {
        return this.$("#script-dropdown");
      }
      initializeScriptDropdown() {
        this.#scripts.sort((a, b) => a.name.localeCompare(b.name));
        let select = this.scriptDropdown;
        select.options.length = 0;
        for (const script of this.#scripts) {
          const option = document.createElement("option");
          option.text = `${script.name} (id=${script.id})`;
          option.script = script;
          select.add(option);
        }
      }

      renderSourcePanel() {
        const builder = new LineBuilder(this, this.#script);
        const scriptNode = builder.createScriptNode();
        const oldScriptNode = this.script.childNodes[1];
        this.script.replaceChild(scriptNode, oldScriptNode);
      }

      handleSelectScript(e) {
        const option = this.scriptDropdown.options[this.scriptDropdown.selectedIndex];
        this.script = option.script;
      }

      handleSourcePositionClick(e) {
        let icLogEvents = [];
        let mapLogEvents = [];
        for (const entry of e.target.sourcePosition.entries) {
          if (entry instanceof MapLogEvent) {
            mapLogEvents.push(entry);
          } else if (entry instanceof IcLogEvent) {
            icLogEvents.push(entry);
          }
        }
        if (icLogEvents.length > 0 ) {
          this.dispatchEvent(new SelectionEvent(icLogEvents));
          this.dispatchEvent(new FocusEvent(icLogEvents[0]));
        }
        if (mapLogEvents.length > 0) {
          this.dispatchEvent(new SelectionEvent(mapLogEvents));
          this.dispatchEvent(new FocusEvent(mapLogEvents[0]));
        }
      }

    }
);


class LineBuilder {
  constructor(panel, script) {
    this.panel = panel;
    this.script = script;
    this.clickHandler = panel.handleSourcePositionClick.bind(panel);
    this.sourceLines = script.source.split("\n");
    this.sourcePositions = script.sourcePositions;
    this.sourcePositions.sort((a, b) => {
      if (a.line == b.line) return a.column - b.column;
      return a.line - b.line;
    })
    this.sourcePositionIndex = 0;
  }

  createScriptNode() {
    const scriptNode = document.createElement("pre");
    scriptNode.classList.add('scriptNode');
    for (let lineIndex = 0; lineIndex < this.sourceLines.length; lineIndex++) {
      scriptNode.appendChild(this.createLineNode(lineIndex));
    }
    return scriptNode;
  }

  createLineNode(lineIndex) {
    const line = this.sourceLines[lineIndex];
    const lineNode = document.createElement("span");
    let columnIndex  = 0;
    while(true) {
      const sourcePosition = this.getNextSourcePosition(lineIndex);
      if (sourcePosition === undefined) break;

      const nextColumnIndex = sourcePosition.column - 1;
      lineNode.appendChild(
          document.createTextNode(
            line.substring(columnIndex, nextColumnIndex)));
      columnIndex = nextColumnIndex;

      lineNode.appendChild(
          this.createMarkerNode(line[columnIndex], sourcePosition));
      columnIndex++;

      this.sourcePositionIndex++;
    } 
    lineNode.appendChild(
        document.createTextNode(line.substring(columnIndex) + "\n"));
    return lineNode;
  }

  getNextSourcePosition(lineIndex) {
    if (this.sourcePositionIndex < this.sourcePositions.length) {
      const sourcePosition = this.sourcePositions[this.sourcePositionIndex];
      if (sourcePosition.line - 1 == lineIndex) {
        return sourcePosition;
      }
    }
    return undefined;
  }

  createMarkerNode(text, sourcePosition) {
    const marker = document.createElement("mark");
    const panel = this.panel;
    marker.classList.add('marked');
    marker.textContent = text;
    marker.sourcePosition = sourcePosition;
    marker.onclick = this.clickHandler;
    return marker;
  }


}