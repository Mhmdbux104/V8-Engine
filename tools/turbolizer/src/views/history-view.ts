// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import { View } from "./view";
import { SelectionBroker } from "../selection/selection-broker";
import { SourceResolver } from "../source-resolver";

export class HistoryView extends View {
  broker: SelectionBroker;
  sourceResolver: SourceResolver;

  constructor(id: string, broker: SelectionBroker, sourceResolver: SourceResolver,) {
    super(id);
    this.broker = broker;
    this.sourceResolver = sourceResolver;
  }

  public createViewElement(): HTMLElement {
    return document.createElement("div");
  }

  public showTurbofanNodeHistory(nodeId: number, phaseId: number): void {
    console.log(nodeId, phaseId);
  }
}
