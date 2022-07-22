// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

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
  phaseIdToHistoryRecords: Map<number, Array<HistoryRecord>>;

  constructor(id: string, broker: SelectionBroker, sourceResolver: SourceResolver) {
    super(id);
    this.broker = broker;
    this.sourceResolver = sourceResolver;
    this.historyHandler = this.initializeNodeSelectionHandler();
    this.broker.addHistoryHandler(this.historyHandler);
    this.phaseIdToHistoryRecords = new Map<number, Array<HistoryRecord>>();
  }

  public createViewElement(): HTMLElement {
    return document.createElement("div");
  }

  public hide() {
    super.hide();
    this.broker.deleteHistoryHandler(this.historyHandler);
  }

  private initializeNodeSelectionHandler(): HistoryHandler {
    const view = this;
    return {
      showTurbofanNodeHistory: function (node: GraphNode, phaseName: string) {
        view.showTurbofanNodeHistory(node, phaseName);
      }
    };
  }

  private showTurbofanNodeHistory(node: GraphNode, phaseName: string): void {
    this.phaseIdToHistoryRecords.clear();
    const phaseId = this.sourceResolver.getPhaseIdByName(phaseName);
    const historyChain = this.getHistoryChain(phaseId, node);
    this.getPhaseHistory(historyChain);
    this.traceToConsole();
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
        this.addToHistory(i, new HistoryRecord(HistoryRecordType.Removed, prevNode));
      }

      if (node && phase.originIdToNodesMap.has(node.identifier())) {
        changed = this.addHistoryAncestors(node.identifier(), phase, uniqueAncestors) ?? changed;
      }

      if (prevNode && !prevNode.equals(node) && phase.originIdToNodesMap.has(prevNode.identifier())) {
        const prevNodeCurrentState = phase.nodeIdToNodeMap[prevNode.identifier()];
        const inplaceUpdate = prevNodeCurrentState?.nodeLabel?.inplaceUpdatePhase;
        if (!prevNodeCurrentState?.equals(node) && inplaceUpdate == phase.name) {
          this.addToHistory(i, new HistoryRecord(HistoryRecordType.InplaceUpdate,
            prevNodeCurrentState));
        }
        changed = this.addHistoryAncestors(prevNode.identifier(), phase, uniqueAncestors)
          ?? changed;
      }

      if (!node) {
        prevNode = null;
        continue;
      }

      if (node.nodeLabel.inplaceUpdatePhase && node.nodeLabel.inplaceUpdatePhase == phase.name) {
        this.addToHistory(i, new HistoryRecord(HistoryRecordType.InplaceUpdate, node));
      } else {
        const changeType = changed ? HistoryRecordType.Current : HistoryRecordType.NotChanged;
        this.addToHistory(i, new HistoryRecord(changeType, node));
      }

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
        this.addToHistory(phaseId, new HistoryRecord(HistoryRecordType.Lowered, ancestor));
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

  private addToHistory(phaseId: number, record: HistoryRecord): void {
    if (!this.phaseIdToHistoryRecords.has(phaseId)) {
      this.phaseIdToHistoryRecords.set(phaseId, new Array<HistoryRecord>());
    }
    this.phaseIdToHistoryRecords.get(phaseId).push(record);
  }

  private traceToConsole(): void {
    const keys = Array.from(this.phaseIdToHistoryRecords.keys()).sort((a, b) => a - b);
    for (const key of keys) {
      console.log(`${key} ${this.sourceResolver.getPhaseNameById(key)}`);
      for (const record of this.phaseIdToHistoryRecords.get(key)) {
        console.log(HistoryRecordType[record.changeType], record.node);
      }
    }
  }
}

export class HistoryRecord {
  changeType: HistoryRecordType;
  node: any;

  constructor(changeType: HistoryRecordType, node: any) {
    this.changeType = changeType;
    this.node = node;
  }
}

export enum HistoryRecordType {
  Current,
  NotChanged,
  Lowered,
  InplaceUpdate,
  Removed
}
