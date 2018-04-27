// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

"use strict";

class CodeSelection extends Selection {

  constructor(view) {
    super(sourcePositionToStringKey);
    this.selectionBase = null;
    this.lastSelection = null;
    this.view = view;
  }

  clear() {
    super.clear();
    this.selectionBase = null;
    this.lastSelection = null;
  }

  select(s, isSelected) {
    if (!isIterable(s)) { s = [s]; }
    super.select(s, isSelected);
    if (isSelected) {
      this.selectionBase = s[0];
      this.lastSelection = s[0];
    }
  }

  extendTo(pos) {
    if (pos == this.lastSelection || this.lastSelection === null) return;

    var pos_diff = this.selectionDifference(pos, true, this.lastSelection, false);
    var unselect_diff = [];
    if (pos_diff.length == 0) {
      pos_diff = this.selectionDifference(this.selectionBase, false, pos, true);
      if (pos_diff.length != 0) {
        unselect_diff = this.selectionDifference(this.lastSelection, true, this.selectionBase, false);
        this.clear();
        super.select(this.selectionBase, true);
        super.select(pos_diff, true);
      } else {
        unselect_diff = this.selectionDifference(this.lastSelection, true, pos, false);
        super.select(unselect_diff, false);
      }
    } else {
      unselect_diff = this.selectionDifference(this.selectionBase, false, this.lastSelection, true);
      if (unselect_diff != 0) {
        pos_diff = this.selectionDifference(pos, true, this.selectionBase, false);
        if (pos_diff.length == 0) {
          unselect_diff = this.selectionDifference(pos, false, this.lastSelection, true);
        }
        super.select(unselect_diff, false);
      }
      if (pos_diff.length != 0) {
        super.select(pos_diff, true);
      }
    }
    this.lastSelection = pos;
  }

  selectionDifference(span1, inclusive1, span2, inclusive2) {
    var pos1 = span1.start;
    var pos2 = span2.start;
    var result = [];
    var lineListDiv = this.view.getHtmlCodeLines();
    for (var i = 0; i < lineListDiv.length; i++) {
      var currentLineElement = lineListDiv[i];
      var spans = currentLineElement.childNodes;
      for (var j = 0; j < spans.length; ++j) {
        var currentSpan = spans[j];
        if (currentSpan.start > pos1 ||
          (inclusive1 && currentSpan.start == pos1)) {
          if (currentSpan.start < pos2 ||
            (inclusive2 && currentSpan.start == pos2)) {
            result.push(currentSpan);
          }
        }
      }
    }
    return result;
  }
}

class CodeView extends View {
  static get MAIN_SOURCE() {
    return "main function";
  }
  static get INLINED_SOURCE() {
    return "inlined function";
  }

  constructor(divID, PR, broker, sourceResolver) {
    super(divID, broker, null, false);
    let view = this;
    view.PR = PR;
    view.mouseDown = false;
    view.broker = broker;
    view.allSpans = [];
    view.source = null;
    view.sourceResolver = sourceResolver;

    var selectionHandler = {
      clear: function () {
        view.selection.clear();
        view.updateSelection();
      },
      select: function (spans, selected) {
        var broker = view.broker;
        var locations = [];
        for (var span of spans) {
          locations.push(span.sourcePosition);
        }
        if (locations.length == 0) return;
        view.selection.select(locations, selected);
        view.updateSelection();
        broker.broadcastSelect(selectionHandler, locations, selected);
      },
      brokeredSelect: function (locations, selected) {
        console.log("brokeredSelect", locations, selected);
        let firstSelect = view.selection.isEmpty();
        for (let location of locations) {
          location = sourceResolver.translateToSourceId(view.source.sourceId, location);
          if (typeof location.sourceId != 'undefined'
            && location.sourceId != view.source.sourceId) {
            continue;
          }
          let start = location.pos_start || location.scriptOffset || -1;
          let end = location.pos_end || start + 1;
          if (start && end) {
            let lower = 0;
            let upper = view.allSpans.length;
            if (upper > 0) {
              while ((upper - lower) > 1) {
                var middle = Math.floor((upper + lower) / 2);
                var lineStart = view.allSpans[middle].start;
                if (lineStart < start) {
                  lower = middle;
                } else if (lineStart > start) {
                  upper = middle;
                } else {
                  lower = middle;
                  break;
                }
              }
              var currentSpan = view.allSpans[lower];
              var currentLineElement = currentSpan.parentNode;
              if ((currentSpan.start <= start && start < currentSpan.end) ||
                (currentSpan.start <= end && end < currentSpan.end)) {
                if (firstSelect) {
                  makeContainerPosVisible(
                    view.divNode, currentLineElement.offsetTop);
                  firstSelect = false;
                }
                view.selection.select(currentSpan, selected);
              }
            }
          }
        }
      },
      brokeredClear: function () {
        selectionHandler.clear();
      },
    };
    view.selection = new CodeSelection(view);
    broker.addSelectionHandler(selectionHandler);

    view.handleSpanMouseDown = function (e) {
      e.stopPropagation();
      if (!e.shiftKey) {
        selectionHandler.clear();
        broker.broadcastClear(selectionHandler)
      }
      selectionHandler.select([this], true);
      view.mouseDown = true;
    }

    view.handleSpanMouseMove = function (e) {
      if (view.mouseDown) {
        view.selection.extendTo(this);
        view.updateSelection();
      }
    }

    view.handleCodeMouseDown = function (e) {
      selectionHandler.clear();
      broker.broadcastClear(selectionHandler)
    }

    document.addEventListener('mouseup', function (e) {
      view.mouseDown = false;
    }, false);
  }

  updateSelection() {
    const lineListDiv = this.getHtmlCodeLines();
    for (let i = 0; i < lineListDiv.length; i++) {
      const currentLineElement = lineListDiv[i];
      const spans = currentLineElement.childNodes;
      for (let j = 0; j < spans.length; ++j) {
        const currentSpan = spans[j];
        if (currentSpan.classList) {
          if (this.selection.isSelected(currentSpan.sourcePosition)) {
            currentSpan.classList.add("selected");
          } else {
            currentSpan.classList.remove("selected");
          }
        }
      }
    }
  }

  initializeContent(data, rememberedSelection) { this.data = data; }

  getCodeHtmlElementName() {
    return `source-pre-${this.source.sourceId}`;
  }

  getCodeHeaderHtmlElementName() {
    return `source-pre-${this.source.sourceId}-header`;
  }

  getHtmlCodeLines() {
    const lineListDiv = this.divNode.querySelector(`#${this.getCodeHtmlElementName()} ol`).childNodes;
    return lineListDiv;
  }

  initializeCode(source, codeMode) {
    this.source = source;
    const sourceText = source.sourceText;
    if (!sourceText) return;
    var view = this;
    var sourceContainer = document.createElement("div");
    sourceContainer.classList.add("source-container");
    if (codeMode == CodeView.MAIN_SOURCE) {
      sourceContainer.classList.add("main-source");
    } else {
      sourceContainer.classList.add("inlined-source");
    }
    view.divNode.appendChild(sourceContainer);
    var codeHeader = document.createElement("div");
    codeHeader.setAttribute("id", this.getCodeHeaderHtmlElementName());
    codeHeader.classList.add("code-header");
    var codeFileFunction = document.createElement("div");
    codeFileFunction.classList.add("code-file-function");
    codeFileFunction.innerHTML = `${source.sourceName}:${source.functionName}`;
    codeHeader.appendChild(codeFileFunction);
    var codeModeDiv = document.createElement("div");
    codeModeDiv.classList.add("code-mode");
    codeModeDiv.innerHTML = `${codeMode}`;
    codeHeader.appendChild(codeModeDiv);
    var clearDiv = document.createElement("div");
    clearDiv.style = "clear:both;"
    codeHeader.appendChild(clearDiv);
    sourceContainer.appendChild(codeHeader);
    var codePre = document.createElement("pre");
    codePre.setAttribute("id", this.getCodeHtmlElementName());
    codePre.classList.add("prettyprint");
    sourceContainer.appendChild(codePre);

    codeHeader.onclick = function myFunction() {
      if (codePre.style.display === "none") {
        codePre.style.display = "block";
      } else {
        codePre.style.display = "none";
      }
    }
    if (sourceText != "") {
      codePre.classList.add("linenums");
      codePre.textContent = sourceText;
      try {
        // Wrap in try to work when offline.
        view.PR.prettyPrint();
      } catch (e) {
      }

      view.divNode.onmousedown = this.handleCodeMouseDown;

      var base = source.startPosition;
      var current = 0;
      var lineListDiv = this.getHtmlCodeLines();

      for (let i = 0; i < lineListDiv.length; i++) {
        var currentLineElement = lineListDiv[i];
        currentLineElement.id = "li" + i;
        var pos = base + current;
        currentLineElement.pos = pos;
        var spans = currentLineElement.childNodes;
        for (let j = 0; j < spans.length; ++j) {
          var currentSpan = spans[j];
          if (currentSpan.nodeType == 1) {
            currentSpan.start = pos;
            currentSpan.end = pos + currentSpan.textContent.length;
            currentSpan.sourcePosition = this.sourceResolver.sourcePositionFor(source.sourceId, pos);
            currentSpan.onmousedown = this.handleSpanMouseDown;
            currentSpan.onmousemove = this.handleSpanMouseMove;
            view.allSpans.push(currentSpan);
          }
          current += currentSpan.textContent.length;
          pos = base + current;
        }
        while ((current < sourceText.length) &&
          (sourceText[current] == '\n' || sourceText[current] == '\r')) {
          ++current;
        }
      }
    }
  }

  deleteContent() { }
}
