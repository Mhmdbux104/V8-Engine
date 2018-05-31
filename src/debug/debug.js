// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

(function (global, utils) {
"use strict";

// -------------------------------------------------------------------
// Exports

utils.InstallConstants(global, [
  "Debug", {},
  "FrameMirror", function(break_id, index) {
    var kFrameDetailsFunctionIndex = 2;
    this.func = () => ({
      name: () => %FunctionGetName(
        %GetFrameDetails(break_id, index)[kFrameDetailsFunctionIndex])
    });
  }
]);

// Functions needed by the debugger runtime.
utils.InstallConstants(utils, [
  "MakeExecutionState", (break_id) => ({
    frameCount: () => %GetFrameCount(break_id),
    frame: (index) => new global.FrameMirror(break_id, index)
  }),
  "MakeExceptionEvent", (break_id, exception, uncaught, promise) => ({
    uncaught: () => uncaught
  }),
  "MakeCompileEvent", () => ({}),
]);

})
