
// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

class SelectionEvent extends CustomEvent {
  constructor(typeArg, entries,
    customEventInit = {bubbles: true, composed: true},
    ){
    super(typeArg, customEventInit);
    if(!Array.isArray(entries) || entries.length === 0){
       throw 'No valid entries!';
    }
    this.entries = entries;
  }
}

export {SelectionEvent};