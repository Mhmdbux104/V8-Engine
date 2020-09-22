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
        const scriptNode = document.createElement("pre");
        scriptNode.classList.add('scriptNode');
        const sourceLines = this.#script.source.split("\n");

        const sourcePositions = this.#script.sourcePositions;
        let sourcePositionIndex = 0;

        for (let lineIndex = 0; lineIndex < sourceLines.length; lineIndex++) {
          const line = sourceLines[lineIndex];
          const lineNode = document.createElement("span");
          let column = 0;
          while(true) {
            if (sourcePositionIndex >= sourcePositions.length) break;
            const currentSourcePosition = sourcePositions[sourcePositionIndex];
            if (currentSourcePosition.line-1 != lineIndex) break;
            const nextColumn = currentSourcePosition.column - 1;
            lineNode.appendChild(
                document.createTextNode(
                  line.substring(column, nextColumn)));
            column = nextColumn;
            const marker = document.createElement("mark");
            marker.classList.add('marked');
            marker.textContent = line[column];
            column++;
            marker.sourcePosition = currentSourcePosition;
            marker.onclick = (e) => this.handleSourcePositionClick(e);
            lineNode.appendChild(marker);
            sourcePositionIndex++;
          } 
          lineNode.appendChild(
              document.createTextNode(line.substring(column) + "\n"));
          scriptNode.appendChild(lineNode);
        }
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
