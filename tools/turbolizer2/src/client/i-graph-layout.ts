import { Block, Operation } from "./graph";

export class HitResult {
  hasHit: boolean;
  block?: Block;
  operation?: Operation;

  constructor(hasHit: boolean, block: Block | undefined = undefined,
      operation: Operation | undefined = undefined) {
    this.hasHit = hasHit;
    this.block = block;
    this.operation = operation;
  }
}

export interface IGraphLayout {
  hitTest(positionX: number, positionY: number): HitResult;
}