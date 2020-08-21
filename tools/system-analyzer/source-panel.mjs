// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
import { V8CustomElement, defineCustomElement } from "./helper.mjs";

defineCustomElement(
  "source-panel",
  (templateText) =>
    class SourcePanel extends V8CustomElement {
      #source;
      #position;
      constructor() {
        super(templateText);
      }
      get sources() {
        return this.$('.sources');
      }
      set source(source) {
        this.#source = source;
        this.removeAllChildren(this.sources);
        this.renderSourcePanel(source);
      }
      get source() {
        return this.#source;
      }
      set position(position) {
        this.#position = position;
        let line = position.line;
        let col = position.col;
        this.highlightPosition(line, col);
      }
      get position() {
        return this.#position;
      }
      highlightPosition(line, col) {
        let codeNodes = this.sources.children;
        for (let index = 1; index <= codeNodes.length; index++) {
          if (index != line) continue;
          let lineText = codeNodes[index - 1].innerHTML;
          for (let char = 1; char <= lineText.length; char++) {
            if (char != col) continue;
            let target = char - 1;
            codeNodes[line - 1].innerHTML = lineText.slice(0, target) +
              "<span class='highlight'>" + lineText[target] + "</span>" +
              lineText.slice(target + 1, lineText.length);

          }
        }
      }
      renderSourcePanel(source) {
        let sourceLines = source.split("\n");
        for (const sourceCodeLine of sourceLines) {
          let code = document.createElement("code");
          code.innerHTML = sourceCodeLine + "\n";
          this.sources.appendChild(code);
        }
      }
    }
);
