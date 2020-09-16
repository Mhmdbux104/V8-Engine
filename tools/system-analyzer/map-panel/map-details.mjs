// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
import { V8CustomElement, defineCustomElement } from "../helper.mjs";
import { FocusEvent } from "../events.mjs";

defineCustomElement(
  "./map-panel/map-details",
  (templateText) =>
    class MapDetails extends V8CustomElement {
      #sourcePositions;
      constructor() {
        super(templateText);
        this.#filePositionNode.addEventListener("click", e =>
          this.handleFilePositionClick(e)
        );
        this.selectedMap = undefined;
      }
      get mapDetails() {
        return this.$("#mapDetails");
      }

      get #filePositionNode() {
        return this.$("#filePositionNode");
      }

      setSelectedMap(value) {
        this.selectedMap = value;
      }

      set sourcePositions(value) {
        this.#sourcePositions = value;
      }

      set mapDetails(map) {
        let details = "";
        let clickableDetails = "";
        if (map) {
          clickableDetails += "ID: " + map.id;
          clickableDetails += "\nSource location: " + map.filePosition;
          details += "\n" + map.description;
          this.setSelectedMap(map);
        }
        this.#filePositionNode.innerText = clickableDetails;
        this.#filePositionNode.classList.add("clickable");
        this.#filePositionNode.entry = map;
        this.mapDetails.innerText = details;
      }

      handleFilePositionClick(e) {
        let filePosition =
          this.findSourcePosition(this.selectedMap.filePosition,
            this.selectedMap.script);
        this.dispatchEvent(new FocusEvent(filePosition));
      }

      findSourcePosition(filePositionLine, script) {
        // remove token
        if (!(/\s/.test(filePositionLine))) return;
        filePositionLine = filePositionLine.split(' ');
        let [_, line, col] = filePositionLine[1].split(':');
        for (const sourcePosition of this.#sourcePositions) {
          if (script.name == sourcePosition.script.name &&
            sourcePosition.line == line && sourcePosition.col == col) {
            return sourcePosition;
          }
        }
      }
    }
);
