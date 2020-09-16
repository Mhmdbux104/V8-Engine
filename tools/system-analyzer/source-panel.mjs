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
        this.initializeScriptDropdown();
        this.updateScript();
      }
      get scriptDropdown() {
        return this.$("#script-dropdown");
      }
      initializeScriptDropdown() {
        let nameToScript = new Map();
        for (const entry of this.#allSourcePositions) {
          if (!nameToScript.has(entry.script.name)) {
            nameToScript.set(entry.script.name, entry.script);
          }
        }
        let select = this.scriptDropdown;
        select.options.length = 0;
        let cache = []
        nameToScript.forEach((script, name) => {
          cache.push([name, script]);
        });
        cache.sort((key1, key2) => {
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
      addMarkers(markSourcePosition = undefined) {
        let codeNodes = this.scriptNode.children;
        for (const sourcePosition of this.#script.sourcePositions) {
          let line = sourcePosition.line;
          let col = sourcePosition.col - 1;
          let lineText = codeNodes[line - 1].textContent;
          let highlightLine = lineText.slice(0, col);
          if (markSourcePosition && markSourcePosition.line == line &&
            markSourcePosition.col - 1 == col) {
            highlightLine +=
              "<mark class='marked'>" + lineText[col] + "</mark>";
          } else {
            highlightLine += "<mark class='mark'>" + lineText[col] + "</mark>";
          }
          highlightLine += lineText.slice(col + 1, lineText.length);
          codeNodes[line - 1].innerHTML = highlightLine;
          this.addCodeNodeEntries(codeNodes[line - 1],
            sourcePosition.entries);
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
        this.addMarkers(sourcePosition);
      }
      createScriptNode() {
        let scriptNode = document.createElement("pre");
        scriptNode.classList.add('scriptNode');
        return scriptNode;
      }
      createLineNode(line, content) {
        let codeNode = document.createElement("code");
        codeNode.classList.add("line" + line);
        codeNode.innerHTML = content;
        return codeNode;
      }
      renderSourcePanel(source) {
        let scriptNode = this.createScriptNode();
        let sourceLines = source.split("\n");
        for (let line = 1; line <= sourceLines.length; line++) {
          let content = sourceLines[line - 1] + "\n";
          let lineNode = this.createLineNode(line, content);
          scriptNode.appendChild(lineNode);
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
