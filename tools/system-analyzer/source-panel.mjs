// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
import { V8CustomElement, defineCustomElement } from "./helper.mjs";

defineCustomElement(
  "source-panel",
  (templateText) =>
    class SourcePanel extends V8CustomElement {
      #source;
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
