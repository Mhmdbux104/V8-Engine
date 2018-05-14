// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

"use strict";

class ScheduleView extends TextView {

  createViewElement() {
    const pane = document.createElement('div');
    pane.setAttribute('id', "schedule");
    pane.innerHTML =
    `<pre id='schedule-text-pre' class='prettyprint prettyprinted'>
       <ul id='schedule-list' class='nolinenums noindent'>
       </ul>
     </pre>`;
    return pane;
  }

  constructor(parentId, broker) {
    super(parentId, broker, null, false);
    let view = this;
    let BLOCK_STYLE = {
      css: 'tag'
    };
    const BLOCK_HEADER_COMMENT_STYLE = {
      css: ['com', 'block']
    };
    const BLOCK_HEADER_STYLE = {
      css: ['com', 'block'],
      blockId: function (text) {
        let matches = /\d+/.exec(text);
        if (!matches) return undefined;
        BLOCK_HEADER_STYLE.block_id = Number(matches[0]);
        return BLOCK_HEADER_STYLE.block_id;
      },
      linkHandler: function (text) {
        let matches = /\d+/.exec(text);
        if (!matches) return undefined;
        const blockId = matches[0];
        return function (e) {
          e.stopPropagation();
          if (!e.shiftKey) {
            view.blockSelectionHandler.clear();
          }
          view.blockSelectionHandler.select([blockId], true);
        };
      }
    };
    const BLOCK_LINK_STYLE = {
      css: ['com', 'block'],
      blockId: function (text) {
        let matches = /\d+/.exec(text);
        if (!matches) return undefined;
        return Number(matches[0]);
      },
      linkHandler: function (text) {
        const blockId = text.substr(1);
        return function (e) {
          e.stopPropagation();
          if (!e.shiftKey) {
            view.blockSelectionHandler.clear();
          }
          view.blockSelectionHandler.select([blockId], true);
        };
      }
    };
    const ID_STYLE = {
      css: 'tag',
      linkHandler: function (text) {
        const matches = /\d+/.exec(text);
        if (!matches) return undefined;
        const id = matches[0];
        return function (e) {
          e.stopPropagation();
          if (!e.shiftKey) {
            view.selectionHandler.clear();
          }
          view.selectionHandler.select([id], true);
        };
      },
      nodeId: function (text) {
        const matches = /\d+/.exec(text);
        if (!matches) return undefined;
        return matches[0];
      },
      assignBlockId: function () {
        return BLOCK_HEADER_STYLE.block_id;
      }
    };
    const ID_LINK_STYLE = {
      css: 'tag',
      linkHandler: function (text) {
        const matches = /\d+/.exec(text);
        if (!matches) return undefined;
        const id = matches[0];
        return function (e) {
          e.stopPropagation();
          if (!e.shiftKey) {
            view.selectionHandler.clear();
          }
          view.selectionHandler.select([id], true);
        };
      },
      nodeId: function (text) {
        const matches = /\d+/.exec(text);
        if (!matches) return undefined;
        return matches[0];
      }
    };
    const NODE_STYLE = { css: 'pln' };
    const GOTO_STYLE = {
      css: 'kwd',
      goto_id: -2,
    }
    const ARROW_STYLE = { css: 'kwd' };
    let patterns = [
      [
        [/^--- BLOCK B\d+/, BLOCK_HEADER_STYLE, 1],
        [/^\s+\d+: /, ID_STYLE, 2],
        [/^\s+Goto/, GOTO_STYLE, 6],
        [/^.*/, null, -1]
      ],
      [
        [/^ +/, null],
        [/^\(deferred\)/, BLOCK_HEADER_COMMENT_STYLE],
        [/^B\d+/, BLOCK_LINK_STYLE],
        [/^<-/, ARROW_STYLE],
        [/^->/, ARROW_STYLE],
        [/^,/, null],
        [/^---/, BLOCK_HEADER_COMMENT_STYLE, -1]
      ],
      // Parse opcode including []
      [
        [/^[A-Za-z0-9_]+(\[.*\])?$/, NODE_STYLE, -1],
        [/^[A-Za-z0-9_]+(\[(\[.*?\]|.)*?\])?/, NODE_STYLE, 3]
      ],
      // Parse optional parameters
      [
        [/^ /, null, 4],
        [/^\(/, null],
        [/^\d+/, ID_LINK_STYLE],
        [/^, /, null],
        [/^\)$/, null, -1],
        [/^\)/, null, 4],
      ],
      [
        [/^ -> /, ARROW_STYLE, 5],
        [/^.*/, null, -1]
      ],
      [
        [/^B\d+$/, BLOCK_LINK_STYLE, -1],
        [/^B\d+/, BLOCK_LINK_STYLE],
        [/^, /, null]
      ],
      [
        [/^ -> /, ARROW_STYLE],
        [/^B\d+$/, BLOCK_LINK_STYLE, -1]
      ]
    ];
    this.setPatterns(patterns);
  }

  attachSelection(s) {
    const view = this;
    if (!(s instanceof Set)) return;
    view.selectionHandler.clear();
    view.blockSelectionHandler.clear();
    view.sourcePositionSelectionHandler.clear();
    const selected = new Array();
    for (const key of s) selected.push(key);
    view.selectionHandler.select(selected, true);
  }

  initializeContent(data, rememberedSelection) {
    super.initializeContent(data, rememberedSelection);
    this.attachSelection(rememberedSelection);
  }

  detachSelection() {
    this.blockSelection.clear();
    this.sourcePositionSelection.clear();
    return this.selection.detachSelection();
  }

  searchInputAction(view, searchBar) {
    d3.event.stopPropagation();
  }
}
