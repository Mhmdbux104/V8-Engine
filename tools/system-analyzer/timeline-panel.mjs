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
        'mousemoveselection', e => this.handleMouseMoveHandle(e));
      this.addEventListener(
        'initialiseselection', e => this.handleInitiliseSelection(e));
      this.backgroundCanvas = document.createElement('canvas');
      this.isLocked = false;
      this.isInitialiseHandle = false;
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

    handleInitiliseSelection(event) {
      if (event.detail.leftSelected) {
        this.isInitialiseHandle = true;
      }
      if (event.detail.rightSelected) {
        this.isInitialiseHandle = false;
      }
      this.handlerMouseMove(event.detail.leftSelected,
        event.detail.rightSelected, event.detail.posClickedX);
    }

    handleMouseMoveHandle(event) {
      if (event.detail.isSelected) {
        this.handlerMouseMove(event.detail.leftSelected,
          event.detail.rightSelected, event.detail.posClickedX);
      }
      if (this.isInitialiseHandle) {
        this.handlerMouseMove(false,
          true, event.detail.posClickedX);
      }
    }

    handlerMouseMove(leftSelected, rightSelected, posClickedX) {
      for (const track of this.timelineTracks) {
        let leftHandlePosX = this.processHandlePosition(track.leftHandle);
        let rightHandlePosX = this.processHandlePosition(track.rightHandle);
        if (leftSelected) {
          track.leftHandle.style.left = posClickedX + "px";
        }
        if (rightSelected) {
          track.rightHandle.style.left = posClickedX + "px";
        }
        track.selection.style.left =
          (rightHandlePosX <= leftHandlePosX)
            ? track.rightHandle.style.left : track.leftHandle.style.left;
        leftHandlePosX = this.processHandlePosition(track.leftHandle);
        rightHandlePosX = this.processHandlePosition(track.rightHandle);
        track.selection.style.width =
          Math.abs(rightHandlePosX - leftHandlePosX) + "px";
      }
    }

    processHandlePosition(handler) {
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
