// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
import { V8CustomElement, defineCustomElement } from "./helper.mjs";

defineCustomElement(
  "source-panel",
  (templateText) =>
    class SourcePanel extends V8CustomElement {
      #selectedSourcePositions;
      constructor() {
        super(templateText);
      }
      get sources() {
        return this.$('#sources');
      }
      get sourceNodes() {
        return this.$('.sources');
      }
      set source(sources) {
        for (const source of sources) {
          this.renderSourcePanel(source);
        }
        //this.updateSource();
      }
      set selectedSourcePositions(sourcePositions) {
        this.#selectedSourcePositions = sourcePositions;
        this.renderSourcePanelSelectedHighlight();
      }
      get selectedSourcePositions() {
        return this.#selectedSourcePositions;
      }
      highlightSourcePosition(line, col, sourcePositionLogEvent) {
        let codeNodes = this.sourceNodes.children;
        for (let index = 1; index <= codeNodes.length; index++) {
          if (index != line) continue;
          let lineText = codeNodes[index - 1].innerHTML;
          for (let char = 1; char <= lineText.length; char++) {
            if (char != col) continue;
            let target = char - 1;
            codeNodes[line - 1].innerHTML = lineText.slice(0, target) +
              "<span class='highlight'> </span>" +
              lineText.slice(target, lineText.length);
            this.addCodeNodeEntry(codeNodes[line - 1], sourcePositionLogEvent);
          }
        }
      }
      addCodeNodeEntry(codeNode, sourcePositionLogEvent) {
        for (const codeNodeChild of codeNode.childNodes) {
          if (codeNodeChild != Node.TEXT_NODE) {
            codeNodeChild.entry = sourcePositionLogEvent;
            codeNodeChild.addEventListener('click', e =>
              this.handleSourcePositionClick(e));
          }
        }
      }
      handleSourcePositionClick(e) {
        //TODO(zcankara) Dispatch an event to update other panels...
        // singleEntry -> FocusEvent
        // multipleEntries -> SelectionEvent
        console.log("source position entry: ", e.target.entry);
      }
      createSourcesNode() {
        let sources = document.createElement("pre");
        sources.classList.add('sources');
        return sources;
      }
      renderSourcePanel(source) {
        let sourceNode = this.createSourcesNode();
        let sourceLines = source.split("\n");
        for (let line = 1; line <= sourceLines.length; line++) {
          let codeNode = document.createElement("code");
          codeNode.classList.add("line" + line);
          codeNode.innerHTML = sourceLines[line - 1] + "\n";
          sourceNode.appendChild(codeNode);
        }
        let oldSourceNode = this.sources.childNodes[1];
        this.sources.replaceChild(sourceNode, oldSourceNode);
      }
      renderSourcePanelSelectedHighlight() {
        for (const sourcePosition of this.selectedSourcePositions) {
          let line = sourcePosition.line;
          let col = sourcePosition.col;
          this.highlightSourcePosition(line, col, sourcePosition);
        }
      }
      upateSource() {
        //TODO(zcankara) Initialise the source panel with clickable markers
      }
    }
);
