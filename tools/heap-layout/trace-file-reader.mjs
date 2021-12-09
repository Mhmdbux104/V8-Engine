// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import { kSpaceNames } from "./space-categories.mjs";
import { defineCustomElement, calcOffsetInVMCage } from "../js/helper.mjs";

class TraceLogParseHelper {
  static re_gc_header = /(Before|After) GC:\d/;
  static re_page_info =
    /\{owner:.+,address:.+,size:.+,allocated_bytes:.+,wasted_memory:.+\}/;
  static re_owner = /(?<=owner:)[a-z_]+_space/;
  static re_address = /(?<=address:)0x[a-f0-9]+(?=,)/;
  static re_size = /(?<=size:)\d+(?=,)/;
  static re_allocated_bytes = /(?<=allocated_bytes:)\d+(?=,)/;
  static re_wasted_memory = /(?<=wasted_memory:)\d+(?=})/;

  static matchGCHeader(content) {
    return this.re_gc_header.test(content);
  }

  static matchPageInfo(content) {
    return this.re_page_info.test(content);
  }

  static parsePageInfo(content) {
    const owner = this.re_owner.exec(content)[0];
    const address = calcOffsetInVMCage(
      BigInt(this.re_address.exec(content)[0], 16)
    );
    const size = parseInt(this.re_size.exec(content)[0]);
    const allocated_bytes = parseInt(this.re_allocated_bytes.exec(content)[0]);
    const wasted_memory = parseInt(this.re_wasted_memory.exec(content)[0]);
    const info = [
      owner,
      address,
      address + size,
      allocated_bytes,
      wasted_memory,
    ];
    return info;
  }

  // Create a empty snapshot.
  static createSnapShotData() {
    let snapshot = { header: null, data: {} };
    for (let space_name of kSpaceNames) {
      snapshot.data[space_name] = [];
    }
    return snapshot;
  }
}

defineCustomElement(
  "trace-file-reader",
  (templateText) =>
    class TraceFileReader extends HTMLElement {
      constructor() {
        super();
        const shadowRoot = this.attachShadow({ mode: "open" });
        shadowRoot.innerHTML = templateText;
        this.addEventListener("click", (e) => this.handleClick(e));
        this.addEventListener("dragover", (e) => this.handleDragOver(e));
        this.addEventListener("drop", (e) => this.handleChange(e));
        this.$("#file").addEventListener("change", (e) => this.handleChange(e));
        this.$("#fileReader").addEventListener("keydown", (e) =>
          this.handleKeyEvent(e)
        );
      }

      $(id) {
        return this.shadowRoot.querySelector(id);
      }

      get section() {
        return this.$("#fileReaderSection");
      }

      updateLabel(text) {
        this.$("#label").innerText = text;
      }

      handleKeyEvent(event) {
        if (event.key == "Enter") this.handleClick(event);
      }

      handleClick(event) {
        this.$("#file").click();
      }

      handleChange(event) {
        // Used for drop and file change.
        event.preventDefault();
        var host = event.dataTransfer ? event.dataTransfer : event.target;
        this.readFile(host.files[0]);
      }

      handleDragOver(event) {
        event.preventDefault();
      }

      connectedCallback() {
        this.$("#fileReader").focus();
      }

      readFile(file) {
        if (!file) {
          this.updateLabel("Failed to load file.");
          return;
        }
        this.$("#fileReader").blur();
        this.section.className = "loading";
        const reader = new FileReader();

        reader.onload = (e) => {
          this.processRawText(file, e.target.result);
          this.section.className = "success";
          this.$("#fileReader").classList.add("done");
        };

        setTimeout(() => reader.readAsText(file), 0);
      }

      processRawText(file, result) {
        let contents = result.split("\n");
        let snapshots = this.createModelFromV8TraceFile(contents);
        this.updateLabel("Finished loading '" + file.name + "'.");
        this.dispatchEvent(
          new CustomEvent("change", {
            bubbles: true,
            composed: true,
            detail: snapshots,
          })
        );
      }

      createModelFromV8TraceFile(contents) {
        let snapshots = [];
        let snapshot = TraceLogParseHelper.createSnapShotData();

        // Fill data info a snapshot, then push it into snapshots.
        for (let content of contents) {
          if (TraceLogParseHelper.matchGCHeader(content)) {
            if (snapshot.header != null) {
              snapshots.push(snapshot);
            }
            snapshot = TraceLogParseHelper.createSnapShotData();
            snapshot.header = content;
            continue;
          }

          if (TraceLogParseHelper.matchPageInfo(content)) {
            let pageinfo = TraceLogParseHelper.parsePageInfo(content);
            try {
              snapshot.data[pageinfo[0]].push(pageinfo);
            } catch (e) {
              console.error(e);
            }
          }
        }
        // EOL, push the last.
        if (snapshot.header != null) {
          snapshots.push(snapshot);
        }
        return snapshots;
      }
    }
);
