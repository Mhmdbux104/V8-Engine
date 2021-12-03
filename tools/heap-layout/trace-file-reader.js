// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

'use strict';

defineCustomElement('trace-file-reader', (templateText) =>
  class TraceFileReader extends HTMLElement {
    constructor() {
      super();
      const shadowRoot = this.attachShadow({ mode: 'open' });
      shadowRoot.innerHTML = templateText;
      this.addEventListener('click', e => this.handleClick(e));
      this.addEventListener('dragover', e => this.handleDragOver(e));
      this.addEventListener('drop', e => this.handleChange(e));
      this.$('#file').addEventListener('change', e => this.handleChange(e));
      this.$('#fileReader').addEventListener('keydown', e => this.handleKeyEvent(e));
    }

    $(id) {
      return this.shadowRoot.querySelector(id);
    }

    get section() {
      return this.$('#fileReaderSection');
    }

    updateLabel(text) {
      this.$('#label').innerText = text;
    }

    handleKeyEvent(event) {
      if (event.key == "Enter") this.handleClick(event);
    }

    handleClick(event) {
      this.$('#file').click();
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
      this.$('#fileReader').focus();
    }

    readFile(file) {
      if (!file) {
        this.updateLabel('Failed to load file.');
        return;
      }
      this.$('#fileReader').blur();
      this.section.className = 'loading';
      const reader = new FileReader();

      reader.onload = (e) => {
        this.processRawText(file, e.target.result);
        this.section.className = 'success';
        this.$('#fileReader').classList.add('done');
      };

      setTimeout(() => reader.readAsText(file), 0);
    }

    processRawText(file, result) {
      let contents = result.split('\n');
      let snapshots = this.createModelFromV8TraceFile(contents);
      this.updateLabel('Finished loading \'' + file.name + '\'.');
      this.dispatchEvent(new CustomEvent(
        'change', { bubbles: true, composed: true, detail: snapshots }));
    }

    createModelFromV8TraceFile(contents) {
      function matchGCHeader(content) {
        var re = /(Before|After) GC:\d/;
        return re.test(content);
      }

      function matchPageInfo(content) {
        let re = /\{owner:.+,address:.+,size:.+,allocated_bytes:.+,wasted_memory:.+\}/;
        return re.test(content);
      }

      function parsePageInfo(content) {
        let re_owner = /(?<=owner:)[a-z_]+_space/;
        let re_address = /(?<=address:)0x[a-f0-9]+(?=,)/;
        let re_size = /(?<=size:)\d+(?=,)/;
        let re_allocated_bytes = /(?<=allocated_bytes:)\d+(?=,)/;
        let re_wasted_memory = /(?<=wasted_memory:)\d+(?=})/;

        let owner = re_owner.exec(content)[0];
        let address = calcOffsetInVMCage(BigInt(re_address.exec(content)[0], 16));
        let size = parseInt(re_size.exec(content)[0]);
        let allocated_bytes = parseInt(re_allocated_bytes.exec(content)[0]);
        let wasted_memory = parseInt(re_wasted_memory.exec(content)[0]);

        // owner, start, end, allocated_bytes, wasted_memory
        let info = [owner, address, address + size, allocated_bytes, wasted_memory];
        return info
      }

      function createSnapShotData() {
        let snapshot = { header: null, data: {} };
        for (let space_name of kSpaceNames) {
          snapshot.data[space_name] = [];
        }
        return snapshot;
      }

      let snapshots = [];
      let snapshot = createSnapShotData();

      for (let content of contents) {
        if (matchGCHeader(content)) {
          if (snapshot.header != null) {
            snapshots.push(snapshot);
          }
          snapshot = createSnapShotData();
          snapshot.header = content;
          continue;
        }

        if (matchPageInfo(content)) {
          let pageinfo = parsePageInfo(content);
          try {
            snapshot.data[pageinfo[0]].push(pageinfo);
          }
          catch (e) {
            console.log(e);
          }
        }
      }
      // EOL, push the last.
      if (snapshot.header != null) {
        snapshots.push(snapshot);
      }
      return snapshots;
    }

  });
