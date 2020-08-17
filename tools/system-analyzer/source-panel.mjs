// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
import { V8CustomElement, defineCustomElement } from "./helper.mjs";
import { FocusEvent } from "./events.mjs";

defineCustomElement(
  "source-panel",
  (templateText) =>
    class SourcePanel extends V8CustomElement {
      constructor() {
        super(templateText);
      }
      get sourceField() {
        return this.$('#sourceField');
      }
    }
);
