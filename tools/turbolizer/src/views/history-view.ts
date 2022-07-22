// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import * as C from "../common/constants";
import * as d3 from "d3";
import { createElement } from "../common/util";
import { View } from "./view";
import { SelectionBroker } from "../selection/selection-broker";
import { SourceResolver } from "../source-resolver";
import { GraphNode } from "../phases/graph-phase/graph-node";
import { HistoryHandler } from "../selection/selection-handler";
import { GraphPhase } from "../phases/graph-phase/graph-phase";
import { NodeOrigin } from "../origin";

export class HistoryView extends View {
  broker: SelectionBroker;
  sourceResolver: SourceResolver;
  historyHandler: HistoryHandler;
  phaseIdToHistory: Map<number, PhaseHistory>;
  node: GraphNode;
  svg: d3.Selection<any, any, any, any>;
  x: number;
  y: number;

  constructor(id: string, broker: SelectionBroker, sourceResolver: SourceResolver) {
    super(id);
    this.broker = broker;
    this.sourceResolver = sourceResolver;
    this.historyHandler = this.initializeNodeSelectionHandler();
    this.broker.addHistoryHandler(this.historyHandler);
    this.phaseIdToHistory = new Map<number, PhaseHistory>();

    this.x = 0;
    this.y = 0;

    this.initializeSvgHistoryContainer();
  }

  public createViewElement(): HTMLElement {
    return createElement("div", "history-container");
  }

  public hide(): void {
    super.hide();
    this.broker.deleteHistoryHandler(this.historyHandler);
  }

  private initializeSvgHistoryContainer(): void {
    this.svg = d3.select(this.divNode)
      .append("svg")
      .classed("history-svg-container", true)
      .attr("version", "2.0")
      .attr("transform", _ => `translate(${this.x},${this.y})`);

    const dragHandler = d3.drag().on("drag", () => {
      const clientRect = document.body.getBoundingClientRect();
      if (d3.event.dx > 0) {
        this.x = Math.min(clientRect.width - this.getWidth(), this.x + d3.event.dx);
      } else {
        this.x = Math.max(0, this.x + d3.event.dx);
      }
      if (d3.event.dy > 0) {
        this.y = Math.min(clientRect.height - this.getHeight(), this.y + d3.event.dy);
      } else {
        this.y = Math.max(0, this.y + d3.event.dy);
      }
      this.svg.attr("transform", _ => `translate(${this.x},${this.y})`);
    });

    this.svg.call(dragHandler);
  }

  private initializeNodeSelectionHandler(): HistoryHandler {
    const view = this;
    return {
      showTurbofanNodeHistory: function (node: GraphNode, phaseName: string) {
        view.show();
        view.phaseIdToHistory.clear();
        view.node = node;
        const phaseId = view.sourceResolver.getPhaseIdByName(phaseName);
        const historyChain = view.getHistoryChain(phaseId, node);
        view.getPhaseHistory(historyChain);
        view.updateHistoryVisibility();
        view.traceToConsole();
      }
    };
  }

  private updateHistoryVisibility(): void {
    const iconsPath = "img/history/";
    this.svg
      .attr("width", this.getWidth())
      .attr("height", this.getHeight());

    this.svg
      .append("text")
      .attr("text-anchor", "middle")
      .attr("x", this.getWidth() / 2)
      .append("tspan")
      .text(this.node.displayLabel);

    this.svg
      .append("image")
      .classed("close-button", true)
      .attr("xlink:href", `${iconsPath}close-window.svg`)
      .attr("height", this.node.labelBox.height * 0.75)
      .attr("x", this.getWidth() - this.node.labelBox.height * 0.75)
      .on("click", () => {
        d3.event.stopPropagation();
        this.svg.selectAll("*").remove();
        super.hide();
      });
  }

  private getPhaseHistory(historyChain: Map<number, GraphNode>): void {
    const uniqueAncestors = new Set<string>();
    let prevNode = null;
    for (let i = 0; i < this.sourceResolver.phases.length; i++) {
      const phase = this.sourceResolver.getPhase(i);
      if (!(phase instanceof GraphPhase)) continue;

      let changed = false;
      const node = historyChain.get(i);
      if (!node && prevNode) {
        this.addToHistory(i, prevNode, HistoryChange.Removed);
      }

      if (node && phase.originIdToNodesMap.has(node.identifier())) {
        changed = this.addHistoryAncestors(node.identifier(), phase, uniqueAncestors) ?? changed;
      }

      if (prevNode && !prevNode.equals(node) && phase.originIdToNodesMap.has(prevNode.identifier())) {
        const prevNodeCurrentState = phase.nodeIdToNodeMap[prevNode.identifier()];
        const inplaceUpdate = prevNodeCurrentState?.nodeLabel?.inplaceUpdatePhase;
        if (!prevNodeCurrentState) {
          this.addToHistory(i, prevNode, HistoryChange.Removed);
        } else if (!prevNodeCurrentState?.equals(node) && inplaceUpdate == phase.name) {
          this.addToHistory(i, prevNodeCurrentState, HistoryChange.InplaceUpdated);
        } else if (node.identifier() != prevNode.identifier()) {
          this.addToHistory(i, prevNodeCurrentState, HistoryChange.Survived);
        }
        changed = this.addHistoryAncestors(prevNode.identifier(), phase, uniqueAncestors) ?? changed;
      }

      if (!node) {
        prevNode = null;
        continue;
      }

      if (node.nodeLabel.inplaceUpdatePhase && node.nodeLabel.inplaceUpdatePhase == phase.name) {
        this.addToHistory(i, node, HistoryChange.InplaceUpdated);
        changed = true;
      }

      this.addToHistory(i, node, HistoryChange.Current);
      if (!changed) this.addToHistory(i, node, HistoryChange.NotChanged);
      prevNode = node;
    }
  }

  private addHistoryAncestors(key: string, phase: GraphPhase, uniqueAncestors: Set<string>):
    boolean {
    let changed = false;
    const phaseId = this.sourceResolver.getPhaseIdByName(phase.name);
    for (const ancestor of phase.originIdToNodesMap.get(key)) {
      const key = ancestor.identifier();
      if (!uniqueAncestors.has(key)) {
        this.addToHistory(phaseId, ancestor, HistoryChange.Lowered);
        uniqueAncestors.add(key);
        changed = true;
      }
    }
    return changed;
  }

  private getHistoryChain(phaseId: number, node: GraphNode): Map<number, GraphNode> {
    const leftChain = this.getLeftChain(phaseId, node);
    const rightChain = this.getRightChain(phaseId, node);
    return new Map([...leftChain, ...rightChain]);
  }

  private getLeftChain(phaseId: number, node: GraphNode): Map<number, GraphNode> {
    const leftChain = new Map<number, GraphNode>();

    for (let i = phaseId; i >= 0; i--) {
      const phase = this.sourceResolver.getPhase(i);
      if (!(phase instanceof GraphPhase)) continue;
      let currentNode = phase.nodeIdToNodeMap[node.identifier()];
      if (!currentNode) {
        const nodeOrigin = node.nodeLabel.origin;
        if (nodeOrigin instanceof NodeOrigin) {
          currentNode = phase.nodeIdToNodeMap[nodeOrigin.identifier()];
        }
        if (!currentNode) return leftChain;
      }
      leftChain.set(i, currentNode);
      node = currentNode;
    }

    return leftChain;
  }

  private getRightChain(phaseId: number, node: GraphNode): Map<number, GraphNode> {
    const rightChain = new Map<number, GraphNode>();

    for (let i = phaseId + 1; i < this.sourceResolver.phases.length; i++) {
      const phase = this.sourceResolver.getPhase(i);
      if (!(phase instanceof GraphPhase)) continue;
      const currentNode = phase.nodeIdToNodeMap[node.identifier()];
      if (!currentNode) return rightChain;
      rightChain.set(i, currentNode);
      node = currentNode;
    }

    return rightChain;
  }

  private addToHistory(phaseId: number, node: GraphNode, change: HistoryChange): void {
    if (!this.phaseIdToHistory.has(phaseId)) {
      this.phaseIdToHistory.set(phaseId, new PhaseHistory(phaseId));
    }
    this.phaseIdToHistory.get(phaseId).addChange(node, change);
  }

  private traceToConsole(): void {
    const keys = Array.from(this.phaseIdToHistory.keys()).sort((a, b) => a - b);
    for (const key of keys) {
      console.log(`${key} ${this.sourceResolver.getPhaseNameById(key)}`);
      const phaseHistory = this.phaseIdToHistory.get(key);
      for (const record of phaseHistory.nodeIdToRecord.values()) {
        const changes = Array.from(record.changes.values()).sort().map(i => HistoryChange[i]).join(", ");
        console.log(`[${changes}] `, record.node);
      }
    }
  }

  private getHeight(): number {
    const clientRect = document.body.getBoundingClientRect();
    return clientRect.height * C.HISTORY_DEFAULT_HEIGHT_PERCENT;
  }

  private getWidth(): number {
    return this.node.getWidth() + 1.5 * this.node.getHeight(false);
  }
}

export class PhaseHistory {
  phaseId: number;
  nodeIdToRecord: Map<string, HistoryRecord>;

  constructor(phaseId: number) {
    this.phaseId = phaseId;
    this.nodeIdToRecord = new Map<string, HistoryRecord>();
  }

  public addChange(node: GraphNode, change: HistoryChange): void {
    const key = node.identifier();
    if (!this.nodeIdToRecord.has(key)) {
      this.nodeIdToRecord.set(key, new HistoryRecord(node));
    }
    this.nodeIdToRecord.get(key).addChange(change);
  }
}

export class HistoryRecord {
  node: GraphNode;
  changes: Set<HistoryChange>;

  constructor(node: GraphNode) {
    this.node = node;
    this.changes = new Set<HistoryChange>();
  }

  public addChange(change: HistoryChange): void {
    this.changes.add(change);
  }
}

export enum HistoryChange {
  Current,
  NotChanged,
  Lowered,
  InplaceUpdated,
  Removed,
  Survived
}
