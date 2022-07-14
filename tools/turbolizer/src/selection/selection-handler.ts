// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

export interface ClearableHandler {
  brokeredClear(): void;
}

export interface NodeSelectionHandler {
  select(nodeIds: any, selected: boolean): void;
  clear(): void;
  brokeredNodeSelect(nodeIds: any, selected: boolean): void;
}

export interface BlockSelectionHandler {
  select(nodeIds: any, selected: boolean): void;
  clear(): void;
  brokeredBlockSelect(blockIds: any, selected: boolean): void;
}

export interface InstructionSelectionHandler {
  select(instructionIds: any, selected: boolean): void;
  clear(): void;
  brokeredInstructionSelect(instructionsOffsets: Array<[number, number]>, selected: boolean): void;
}

export interface SourcePositionSelectionHandler {
  select(nodeIds: any, selected: boolean): void;
  clear(): void;
  brokeredSourcePositionSelect(sourcePositions: any, selected: boolean): void;
}

export interface RegisterAllocationSelectionHandler {
  // These are called instructionIds since the class of the divs is "instruction-id"
  select(instructionIds: Array<string>, selected: boolean): void;
  clear(): void;
  brokeredRegisterAllocationSelect(instructionsOffsets: Array<[number, number]>, selected: boolean): void;
}
