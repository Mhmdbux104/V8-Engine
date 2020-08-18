// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import { defineCustomElement, V8CustomElement } from './helper.mjs';
import './timeline/timeline-track.mjs';

defineCustomElement('timeline-panel', (templateText) =>
  class TimelinePanel extends V8CustomElement {
    constructor() {
      super(templateText);
      this.timelineOverview.addEventListener(
        'mousemove', e => this.handleTimelineIndicatorMove(e));
      this.addEventListener(
        'overviewupdate', e => this.handleOverviewBackgroundUpdate(e));
      this.addEventListener(
        'scrolltrack', e => this.handleTrackScroll(e));
      this.addEventListener(
        'mousemovehandler', e => this.handleMouseMoveHandler(e));
      this.addEventListener(
        'initialisehandler', e => this.handleInitialiseHandler(e));
      this.backgroundCanvas = document.createElement('canvas');
      this.isLocked = false;
      this.isInitialiseHandler = false;
    }

    get timelineOverview() {
      return this.$('#timelineOverview');
    }

    get timelineOverviewIndicator() {
      return this.$('#timelineOverviewIndicator');
    }

    get timelineCanvas() {
      return this.timelineTracks[0].timelineCanvas;
    }

    get timeline() {
      return this.timelineTracks[0].timeline;
    }
    set nofChunks(count) {
      for (const track of this.timelineTracks) {
        track.nofChunks = count;
      }
    }
    get nofChunks() {
      return this.timelineTracks[0].nofChunks;
    }
    get timelineTracks() {
      return this.$("slot").assignedNodes().filter(
        track => track.nodeType === Node.ELEMENT_NODE);
    }
    handleTrackScroll(event) {
      //TODO(zcankara) add forEachTrack  helper method
      for (const track of this.timelineTracks) {
        track.scrollLeft = event.detail;
      }
    }

    handleInitialiseHandler(event) {
      if (event.detail.leftSelected) {
        this.isInitialiseHandler = true;
      }
      if (event.detail.rightSelected) {
        this.isInitialiseHandler = false;
      }
      this.handlerMouseMove(event.detail.leftSelected,
        event.detail.rightSelected, event.detail.posClickedX);
    }

    handleMouseMoveHandler(event) {
      if (event.detail.isSelected) {
        this.handlerMouseMove(event.detail.leftSelected,
          event.detail.rightSelected, event.detail.posClickedX);
      }
      if (this.isInitialiseHandler) {
        this.handlerMouseMove(false,
          true, event.detail.posClickedX);
      }
    }

    handlerMouseMove(leftSelected, rightSelected, posClickedX) {
      for (const track of this.timelineTracks) {
        let leftHandlerPosX = this.processHandlerPosition(track.leftHandler);
        let rightHandlerPosX = this.processHandlerPosition(track.rightHandler);
        if (leftSelected) {
          track.leftHandler.style.left = posClickedX + "px";
        }
        if (rightSelected) {
          track.rightHandler.style.left = posClickedX + "px";
        }
        track.selectionHandler.style.left =
          (rightHandlerPosX <= leftHandlerPosX)
            ? track.rightHandler.style.left : track.leftHandler.style.left;
        leftHandlerPosX = this.processHandlerPosition(track.leftHandler);
        rightHandlerPosX = this.processHandlerPosition(track.rightHandler);
        track.selectionHandler.style.width =
          Math.abs(rightHandlerPosX - leftHandlerPosX) + "px";
      }
    }

    processHandlerPosition(handler) {
      return parseInt(
        handler.style.left.replace("px", ""));
    }

    handleTimelineIndicatorMove(event) {
      if (event.buttons == 0) return;
      let timelineTotalWidth = this.timelineCanvas.offsetWidth;
      let factor = this.timelineOverview.offsetWidth / timelineTotalWidth;
      for (const track of this.timelineTracks) {
        track.timelineIndicatorMove(event.movementX / factor);
      }
    }

    updateOverviewWindow() {
      let indicator = this.timelineOverviewIndicator;
      let totalIndicatorWidth =
        this.timelineOverview.offsetWidth;
      let div = this.timeline;
      let timelineTotalWidth = this.timelineCanvas.offsetWidth;
      let factor = totalIndicatorWidth / timelineTotalWidth;
      let width = div.offsetWidth * factor;
      let left = div.scrollLeft * factor;
      indicator.style.width = width + 'px';
      indicator.style.left = left + 'px';
    }

    handleOverviewBackgroundUpdate(e) {
      this.timelineOverview.style.backgroundImage =
        'url(' + e.detail + ')';
    }

  });
