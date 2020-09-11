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
      #allSourcePositions;
      #script;
      constructor() {
        super(templateText);
        this.scriptDropdown.addEventListener(
          'change', e => this.updateScript(e));
      }
      get script() {
        return this.$('#script');
      }
      get scriptNode() {
        return this.$('.scriptNode');
      }
      set script(script) {
        this.#script = script;
        this.renderSourcePanel(script.source);
      }
      set selectedSourcePositions(sourcePositions) {
        this.#selectedSourcePositions = sourcePositions;
        this.renderSourcePanelSelectedHighlight();
      }
      get selectedSourcePositions() {
        return this.#selectedSourcePositions;
      }
      set data(value) {
        this.#allSourcePositions = value;
        let nameToScript = new Map();
        for (const entry of this.#allSourcePositions) {
          if (!nameToScript.has(entry.script.name)) {
            nameToScript.set(entry.script.name, entry.script);
          }
        }
        this.initializeScriptDropdown(nameToScript);
        this.updateScript();
      }
      get scriptDropdown() {
        return this.$("#script-dropdown");
      }
      initializeScriptDropdown(nameToScript) {
        let select = this.scriptDropdown;
        select.options.length = 0;
        let cache = []
        nameToScript.forEach((script, name) => {
          cache.push([name, script]);
        });
        cache.sort(function compare(key1, key2) {
          return key1[0] - key2[0];
        });
        for (const item of cache) {
          let option = document.createElement("option");
          option.text = item[0];
          option.script = item[1];
          select.add(option);
        }
      }

      updateScript(e) {
        let select = this.scriptDropdown;
        if (!select.options[select.selectedIndex]) {
          console.error("Enable --log-source-code flag for script info!");
          return;
        }
        let script = select.options[select.selectedIndex].script;
        this.script = script;
        this.addMarkers();
      }
      addMarkers() {
        let codeNodes = this.scriptNode.children;
        for (const marker of this.#allSourcePositions) {
          if (marker.script.name !== this.#script.name) continue;
          let line = marker.line;
          let col = marker.col;
          let lineText = codeNodes[line - 1].textContent;
          codeNodes[line - 1].innerHTML = lineText.slice(0, col) +
            "<mark class='mark'>" + lineText[col] + "</mark>" +
            lineText.slice(col + 1, lineText.length);
          this.addCodeNodeEntries(codeNodes[line - 1], marker.entries);
        }
      }
      addCodeNodeEntries(codeNode, entries) {
        for (const codeNodeChild of codeNode.childNodes) {
          if (codeNodeChild != Node.TEXT_NODE) {
            codeNodeChild.entries = entries;
            codeNodeChild.addEventListener('click', e =>
              this.handleSourcePositionClick(e));
          }
        }
      }
      handleSourcePositionClick(e) {
        let icLogEvents = [];
        let mapLogEvents = [];
        for (const entry of e.target.entries) {
          if (entry instanceof MapLogEvent) {
            mapLogEvents.push(entry);
          } else if (entry instanceof IcLogEvent) {
            icLogEvents.push(entry);
          }
        }
        this.dispatchEvent(new SelectionEvent(icLogEvents));
        this.dispatchEvent(new SelectionEvent(mapLogEvents));
        this.dispatchEvent(new FocusEvent(icLogEvents[0]));
        this.dispatchEvent(new FocusEvent(mapLogEvents[0]));
      }

      highlightSourcePosition(sourcePosition) {
        this.script = sourcePosition.script;
        this.addMarkers();
        let codeNodes = this.scriptNode.children;
        for (let index = 1; index <= codeNodes.length; index++) {
          if (index != sourcePosition.line) continue;
          let lineText = codeNodes[index - 1].textContent;
          for (let char = 1; char <= lineText.length; char++) {
            if (char != sourcePosition.col) continue;
            codeNodes[sourcePosition.line - 1].innerHTML =
              lineText.slice(0, char) + "<mark class='marked'>" +
              lineText[char] + "</mark>" +
              lineText.slice(char + 1, lineText.length);
          }
        }
      }
      createScriptNode() {
        let scriptNode = document.createElement("pre");
        scriptNode.classList.add('scriptNode');
        return scriptNode;
      }
      renderSourcePanel(source) {
        let scriptNode = this.createScriptNode();
        let sourceLines = source.split("\n");
        for (let line = 1; line <= sourceLines.length; line++) {
          let codeNode = document.createElement("code");
          codeNode.classList.add("line" + line);
          codeNode.innerHTML = sourceLines[line - 1] + "\n";
          scriptNode.appendChild(codeNode);
        }
        let oldScriptNode = this.script.childNodes[1];
        this.script.replaceChild(scriptNode, oldScriptNode);
      }
      renderSourcePanelSelectedHighlight() {
        for (const sourcePosition of this.selectedSourcePositions) {
          if (!(sourcePosition.line && sourcePosition.col
            && sourcePosition.script)) continue;
          this.highlightSourcePosition(sourcePosition);
        }
      }
    }
);
