// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

class SourcePosition {
  constructor(script, line, col, entries = []) {
    this.script = script;
    this.line = line;
    this.col = col;
    this.entries = entries;
  }
  addEntry(entry) {
    this.entries.push(entry);
  }
}

export { SourcePosition };
