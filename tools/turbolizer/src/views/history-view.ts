// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import { View } from "./view";
import { SelectionBroker } from "../selection/selection-broker";
import { SourceResolver } from "../source-resolver";
import { GraphNode } from "../phases/graph-phase/graph-node";
import { HistoryHandler } from "../selection/selection-handler";

export class HistoryView extends View {
  broker: SelectionBroker;
  sourceResolver: SourceResolver;
  historyHandler: HistoryHandler;

  constructor(id: string, broker: SelectionBroker, sourceResolver: SourceResolver) {
    super(id);
    this.broker = broker;
    this.sourceResolver = sourceResolver;
    this.historyHandler = this.initializeNodeSelectionHandler();
    this.broker.addHistoryHandler(this.historyHandler);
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
    console.log(phaseName, node);
  }
}
