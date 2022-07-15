// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import { Phase, PhaseType } from "./phase";

export class SequencePhase extends Phase {
  blocks: Array<SequenceBlock>;
  registerAllocation: RegisterAllocation;

  constructor(name: string, blocksJSON, registerAllocationJSON) {
    super(name, PhaseType.Sequence);
    this.parseBlocksFromJSON(blocksJSON);
    this.parseRegisterAllocationFromJSON(registerAllocationJSON);
  }

  public getNumInstructions(): number {
    const lastBlock = this.lastBlock();
    return lastBlock.instructions[lastBlock.instructions.length - 1].id + 1;
  }

  public lastBlock(): SequenceBlock {
    if (this.blocks.length == 0) return null;
    return this.blocks[this.blocks.length - 1];
  }

  private parseBlocksFromJSON(blocksJSON): void {
    if (!blocksJSON) return;
    this.blocks = new Array<SequenceBlock>();
    for (const block of blocksJSON) {
      const newBlock = new SequenceBlock(block.id, block.deferred, block.loopHeader,
        block.loopEnd, block.predecessors, block.successors, block.instructions, block.phis);
      this.blocks.push(newBlock);
    }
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
  id: number;
  deferred: boolean;
  loopHeader: number;
  loopEnd: number;
  predecessors: Array<number>;
  successors: Array<number>;
  instructions: Array<any>;
  phis: Array<any>;

  constructor(id: number, deferred: boolean, loopHeader: number, loopEnd: number, predecessors: Array<number>, successors: Array<number>, instructions: Array<any>, phis: Array<any>) {
    this.id = id;
    this.deferred = deferred;
    this.loopHeader = loopHeader;
    this.loopEnd = loopEnd;
    this.predecessors = predecessors;
    this.successors = successors;
    this.instructions = instructions;
    this.phis = phis;
  }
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
