// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

defineCustomElement('timeline-panel', (templateText) =>
 class TimelinePanel extends HTMLElement {
  constructor() {
    super();
    const shadowRoot = this.attachShadow({mode: 'open'});
    shadowRoot.innerHTML = templateText;
    this.timelineOverviewSelect.addEventListener(
      'mousemove', e => this.handleTimelineIndicatorMove(e));
    this.ruler.addEventListener(
      'mousedown', e => this.handleRulerMousedown(e));
    this.ruler.addEventListener(
      'mousemove', e => this.handleRulerMousemove(e));
    this.ruler.addEventListener(
      'mouseup', e => this.handleRulerMouseup(e));
      this.selecting = false;
    this._eventStartTime = 0;
    this._eventEndTime = 0;
  }

  $(id) {
    return this.shadowRoot.querySelector(id);
  }

  querySelectorAll(query) {
    return this.shadowRoot.querySelectorAll(query);
  }

  set eventStartTime(value) {
    this._eventStartTime = value;
  }
  set eventEndTime(value) {
    this._eventEndTime = value;
  }
  get eventStartTime() {
    return this._eventStartTime;
  }
  get eventEndTime() {
    return this._eventEndTime;
  }


  get timelineOverviewSelect() {
    return this.$('#timelineOverview');
  }

  get timelineOverviewIndicatorSelect() {
    return this.$('#timelineOverviewIndicator');
  }

  get timelineCanvasSelect() {
    return this.$('#timelineCanvas');
  }

  get timelineChunksSelect() {
    return this.$('#timelineChunks');
  }

  get timelineSelect() {
    return this.$('#timeline');
  }

  get ruler() {
    return this.$('div.ruler');
  }

  handleTimelineIndicatorMove(event) {
    if (event.buttons == 0) return;
    let timelineTotalWidth = this.timelineCanvasSelect.offsetWidth;
    let factor = this.timelineOverviewSelect.offsetWidth / timelineTotalWidth;
    this.timelineSelect.scrollLeft += event.movementX / factor;
  }

  removeAllChildren(node) {
    while (node.firstChild) {
      node.removeChild(node.firstChild);
    }
  }

  handleRulerMousedown(e) {
    if (e.buttons == 0) return;
    this.selectionStartX = e.clientX - this.ruler.offsetLeft;
    if (this.selectionStartX < 0) return;
    this.selectionEndX = e.clientX - this.ruler.offsetLeft;
    this.rulerEndPoint = this.ruler.offsetLeft + this.ruler.offsetWidth;
    if (this.selectionStartX > this.rulerEndPoint) return;
    this.drawLine(this.selectionStartX, this.selectionEndX);
    this.selecting = true;
  }

  handleRulerMousemove(e) {
    if (e.buttons == 0) return;
    if (!this.selecting) return;
    this.selectionEndX = e.clientX - this.ruler.offsetLeft;
    this.clearTimeSelectedText();
    this.drawLine(this.selectionStartX , this.selectionEndX);
  }

  handleRulerMouseup(e) {
    if (!this.selecting) return;
    if (this.selectionEndX > this.rulerEndPoint) return;
    this.selectionEndX = e.clientX - this.ruler.offsetLeft;

    this.drawLine(this.selectionStartX , this.selectionEndX);
    console.log("selected elapsed time: ", this.calculateDurationMs());
    const removeElements = (elms) => elms.forEach(el => el.remove());
    removeElements( this.shadowRoot.querySelectorAll(".line") );
    this.selecting = false;
  }

  clearTimeSelectedText(){
    const removeElements = (elms) => elms.forEach(el => el.remove());
    removeElements(this.shadowRoot.querySelectorAll(".lineText") );
  }

  //TODO(zcankara) Should I remove the parameters?
  drawLine(selectionStart, selectionEnd){
    if(selectionStart > selectionEnd) return;
    let fragment = document.createDocumentFragment();
    let line = document.createElement("div");
    line.className = "line";
    line.style.left = this.selectionStartX + "px";
    line.style.width = (this.selectionEndX-this.selectionStartX+1) + "px";
    this.updateTimeElapsedText(line);
    fragment.appendChild(line);
    this.ruler.appendChild(fragment);
  }

  calculateDurationMs(){
    if(!(this.eventStartTime || this.eventEndTime)) return;
    let timeElapsed = (this.eventEndTime)/1000;
    let timelineRulerWidth = this.ruler.offsetWidth;
    let timelineRulerSelectedWidth = this.selectionEndX - this.selectionStartX + 1;
    let timeElapsedSelected = (timelineRulerSelectedWidth/timelineRulerWidth) * timeElapsed;
    return timeElapsedSelected;
  }

  updateTimeElapsedText(node){
    let timeElapsedSelected = this.calculateDurationMs();
    let lineText = document.createElement("div");
    lineText.innerText = parseInt(timeElapsedSelected) + "ms";
    lineText.align = "center";
    lineText.style.fontSize = "12px";
    lineText.className = "lineText";
    node.appendChild(lineText);
  }

  updateRulerText(){
    if(!(this.eventStartTime || this.eventEndTime)) return;
    console.log("ruler text update");
    let timeGapMs =  (this.eventEndTime/10000);
    for (let index = 0; index < 11; index++) {
      let element = this.shadowRoot.querySelector('div.ruler div.cm:nth-of-type(' + (index+1) + ') .active');
      element.innerHTML = (parseInt(timeGapMs)*index) + "ms";
    }
  }

});
