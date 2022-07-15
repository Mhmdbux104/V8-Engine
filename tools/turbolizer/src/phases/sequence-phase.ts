// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import { Phase, PhaseType } from "./phase";

export class SequencePhase extends Phase {
  blocks: Array<any>;
  registerAllocation: RegisterAllocation;

  constructor(name: string, blocksJSON, registerAllocationJSON) {
    super(name, PhaseType.Sequence);
    this.parseBlocksFromJSON(blocksJSON);
    this.parseRegisterAllocationFromJSON(registerAllocationJSON);
  }

  private parseBlocksFromJSON(blocksJSON): void {
    if (!blocksJSON) return;
    this.blocks = blocksJSON;
  }

  private parseRegisterAllocationFromJSON(registerAllocationJSON): void {
    if (!registerAllocationJSON) return;
    this.registerAllocation = new RegisterAllocation();
    this.registerAllocation.fixedDoubleLiveRanges = registerAllocationJSON.fixedDoubleLiveRanges;
    this.registerAllocation.fixedLiveRanges = registerAllocationJSON.fixedLiveRanges;
    this.registerAllocation.liveRanges = registerAllocationJSON.liveRanges;
  }
}

export class SequenceBlock {
}

export class RegisterAllocation {
  fixedDoubleLiveRanges: Map<string, Range>;
  fixedLiveRanges: Map<string, Range>;
  liveRanges: Map<string, Range>;

  constructor() {
    this.fixedDoubleLiveRanges = new Map<string, Range>();
    this.fixedLiveRanges = new Map<string, Range>();
    this.liveRanges = new Map<string, Range>();
  }
}

export interface Range {
  childRanges: Array<ChildRange>;
  isDeferred: boolean;
}

export interface ChildRange {
  id: string;
  type: string;
  op: any;
  intervals: Array<[number, number]>;
  uses: Array<number>;
}
