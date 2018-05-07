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

  select(s, selected) {
    if (!isIterable(s)) { s = [s]; }
    super.select(s, selected);
    if (selected) {
      this.selectionBase = s[0];
      this.lastSelection = s[0];
    }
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
    view.source = null;
    view.sourceResolver = sourceResolver;
    this.lineToSourcePositions = new Map();
    this.sourcePositionToHtmlElement = new Map();
    this.showAdditionalInliningPosition = false;

    var selectionHandler = {
      clear: function () {
        view.selection.clear();
        view.updateSelection();
        broker.broadcastClear(selectionHandler)
      },
      select: function (sourcePositions, selected) {
        var broker = view.broker;
        var locations = [];
        for (var sourcePosition of sourcePositions) {
          locations.push(sourcePosition);
          sourceResolver.addInliningPositions(sourcePosition, locations);
        }
        if (locations.length == 0) return;
        view.selection.select(locations, selected);
        view.updateSelection();
        broker.broadcastSourcePositionSelect(selectionHandler, locations, selected);
      },
      brokeredSourcePositionSelect: function (locations, selected) {
        let firstSelect = view.selection.isEmpty();
        for (const location of locations) {
          const translated = sourceResolver.translateToSourceId(view.source.sourceId, location);
          if (!translated) continue;
          view.selection.select(translated, selected);
        }
        view.updateSelection(firstSelect);
      },
      brokeredClear: function () {
        view.selection.clear();
        view.updateSelection();
      },
    };
    view.selection = new CodeSelection(view);
    broker.addSourcePositionHandler(selectionHandler);
    this.selectionHandler = selectionHandler;
  }

  addSourcePositionToLine(lineNumber, sourcePosition) {
    const lineNumberString = anyToString(lineNumber);
    if (!this.lineToSourcePositions.has(lineNumberString)) {
      this.lineToSourcePositions.set(lineNumberString, []);
    }
    this.lineToSourcePositions.get(lineNumberString).push(sourcePosition);
  }

  addHtmlElementToSourcePosition(sourcePosition, element) {
    const key = sourcePositionToStringKey(sourcePosition);
    if (this.sourcePositionToHtmlElement.has(key)) {
      console.log("duplicate source position");
    }
    this.sourcePositionToHtmlElement.set(key, element);
  }

  getHtmlElementForSourcePosition(sourcePosition) {
    const key = sourcePositionToStringKey(lineNumber);
    return this.sourcePositionToHtmlElement.get(key);
  }

  updateSelection(firstSelect) {
    for (const [sp, el] of this.sourcePositionToHtmlElement.entries()) {
      el.classList.toggle("selected", this.selection.isKeySelected(sp));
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

  onSelectLine(lineNumber, doClear) {
    const sourcePositions = this.lineToSourcePositions.get(anyToString(lineNumber));
    if (doClear) {
      this.selectionHandler.clear();
    }
    if (!sourcePositions) return;
    this.selectionHandler.select(sourcePositions, undefined);
  }

  onSelectSourcePosition(sourcePosition, doClear) {
    if (doClear) {
      this.selectionHandler.clear();
    }
    this.selectionHandler.select([sourcePosition], undefined);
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

      view.divNode.onclick = function(e) {
        view.selectionHandler.clear();
      }

      var base = source.startPosition;
      var current = 0;
      var lineListDiv = this.getHtmlCodeLines();
      var pos = base + current;
      for (let i = 0; i < lineListDiv.length; i++) {
        var currentLineElement = lineListDiv[i];
        currentLineElement.id = "li" + i;
        // Line numbers are not zero-based.
        const lineNumber = i + 1;
        currentLineElement.dataset.lineNumber = lineNumber;
        currentLineElement.pos = pos;
        var spans = currentLineElement.childNodes;
        for (let j = 0; j < spans.length; ++j) {
          var currentSpan = spans[j];
          current += currentSpan.textContent.length;
          let end = base + current;
          const sps = this.sourceResolver.sourcePositionsInRange(source.sourceId, pos, end);
          for (const sourcePosition of sps) {
            view.addSourcePositionToLine(lineNumber, sourcePosition);
            const textnode = currentSpan.tagName == 'SPAN' ? currentSpan.firstChild : currentSpan;
            const replacementNode = textnode.splitText(sourcePosition.scriptOffset - pos);
            const span = document.createElement('span');
            span.setAttribute("scriptOffset", sourcePosition.scriptOffset);
            span.classList.add("source-position")
            const marker = document.createElement('span');
            marker.classList.add("top-marker")
            span.appendChild(marker);
            const inlining = this.sourceResolver.getInliningForPosition(sourcePosition);
            if (inlining != undefined && view.showAdditionalInliningPosition) {
              const sourceName = this.sourceResolver.getSourceName(inlining.sourceId);
              const inliningMarker = document.createElement('span');
              inliningMarker.classList.add("inlining-marker")
              inliningMarker.setAttribute("data-descr", `${sourceName} was inlined here`)
              span.appendChild(inliningMarker);
            }
            span.onclick = function (e) {
              e.stopPropagation();
              view.onSelectSourcePosition(sourcePosition, !e.shiftKey)
            };
            view.addHtmlElementToSourcePosition(sourcePosition, span);
            textnode.parentNode.insertBefore(span, replacementNode);
          }

          pos = base + current;
        }

        while ((current < sourceText.length) &&
            (sourceText[current] == '\n' || sourceText[current] == '\r')) {
            ++current;
        }
      }

      for (let i = 0; i < lineListDiv.length; i++) {
        const currentLineElement = lineListDiv[i];
        const lineNumber = i + 1;
        const lineNumberElement = document.createElement("div");
        lineNumberElement.classList.add("line-number");
        lineNumberElement.innerText = lineNumber;
        lineNumberElement.onclick = function (e) {
          e.stopPropagation();
          view.onSelectLine(lineNumber, !e.shiftKey);
        }
        currentLineElement.insertBefore(lineNumberElement, currentLineElement.firstChild)
      }
    }
  }

  deleteContent() { }
}
