import { IRenderProperties } from "./i-render-properties";

export enum Representation {
  kNone,  
  kWord32,
  kWord64,
  kWordPtr,
  kFloat32,
  kFloat64,
  kTagged,
  kCompressed,
}

export enum MemoryRepresentation {
  kInt8,
  kUint8,
  kInt16,
  kUint16,
  kInt32,
  kUint32,
  kInt64,
  kUint64,
  kFloat16,
  kFloat32,
  kFloat64,
  kAnyTagged,
  kTaggedPointer,
  kTaggedSigned,
  kAnyUncompressedTagged,
  kUncompressedTaggedPointer,
  kUncompressedTaggedSigned,
  kProtectedPointer,
  kIndirectPointer,
  kSandboxedPointer,
  kSimd128,
  kSimd256  
}

export enum Opcode {
  kParameter,
  kConstant,
  kGoto,
  kBranch,
  kComparison,
  kLoad,
  // 
  kAdd,
  kUnhandled,
}

export enum BlockType {
  kBlock,
  kMerge,
}

export class Operation {
  index: number;
  outputRep: Representation;

  opcode: Opcode;
  inputs = new Array<Operation>();
  uses = new Array<Operation>();

  constructor(index: number, outputRep: Representation, opcode: Opcode) {
    this.index = index;
    this.outputRep = outputRep;
    this.opcode = opcode;
  }

  addUse(use: Operation) {
    this.uses.push(use);
  }

  addInput(input: Operation) {
    this.inputs.push(input);
  }

  input(index: number): Operation {
    return this.inputs[index];
  }
}

export class ParameterOp extends Operation {
  parameterIndex: number;
  debugName: string;

  constructor(index: number, outputRep: Representation, parameterIndex: number, debugName: string) {
    super(index, outputRep, Opcode.kParameter);
    this.parameterIndex = parameterIndex;
    this.debugName = debugName;
  }
}
export class ConstantOp extends Operation {
  kind: ConstantOp.Kind;
  valueOrAddress: string;
  valueName: string;

  constructor(index: number, outputRep: Representation, kind: ConstantOp.Kind,
      valueOrAddress: string, valueName: string) {
    super(index, outputRep, Opcode.kConstant);
    this.kind = kind;
    this.valueOrAddress = valueOrAddress;
    this.valueName = valueName;
  }
}

export module ConstantOp {
  export enum Kind {
    kWord32,
    kWord64,
    kFloat32,
    kFloat64,
    kSmi,
    kNumber,
    kTaggedIndex,
    kExternal,
    kHeapObject,
    kCompressedHeapObject,
    kTrustedHeapObject,
    kRelocatableWasmCall,
    kRelocatableWasmStubCall,
    kRelocatableWasmIndirectCallTarget,
    kRelocatableWasmCanonicalSignatureId
  }

  export function representationForKind(kind: Kind): Representation {
    switch(kind) {
    case Kind.kWord32:
    case Kind.kRelocatableWasmCanonicalSignatureId:
    case Kind.kRelocatableWasmIndirectCallTarget:
      return Representation.kWord32;
    case Kind.kWord64:
      return Representation.kWord64;
    case Kind.kFloat32:
      return Representation.kFloat32;
    case Kind.kFloat64:
      return Representation.kFloat64;

    case Kind.kSmi:
    case Kind.kHeapObject:
    case Kind.kNumber:
      return Representation.kTagged;
    
    case Kind.kCompressedHeapObject:
      return Representation.kCompressed;

    case Kind.kTaggedIndex:
    case Kind.kExternal:
    case Kind.kTrustedHeapObject:
    case Kind.kRelocatableWasmCall:
    case Kind.kRelocatableWasmStubCall:
      return Representation.kWordPtr;
    }
  }
}

export class GotoOp extends Operation {
  targetBlock: number;

  constructor(index: number, targetBlock: number) {
   super(index, Representation.kNone, Opcode.kGoto);
   this.targetBlock = targetBlock;
  }
}

export enum BranchHint {
  kNone,
  kTrue,
  kFalse,
}

export class BranchOp extends Operation {
  trueBlock: number;
  falseBlock: number;
  hint: BranchHint;

  constructor(index: number, trueBlock: number, falseBlock: number, hint: BranchHint) {
    super(index, Representation.kNone, Opcode.kBranch);
    this.trueBlock = trueBlock;
    this.falseBlock = falseBlock;
    this.hint = hint;
  }
}

export class ComparisonOp extends Operation {
  kind: ComparisonOp.Kind;
  rep: Representation;

  constructor(index: number, kind: ComparisonOp.Kind, rep: Representation) {
    super(index, Representation.kWord32, Opcode.kComparison);
    this.kind = kind;
    this.rep = rep;
  }
}

export module ComparisonOp {
  export enum Kind {
    kEqual,
    kSignedLessThan,
    kSignedLessThanOrEqual,
    kUnsignedLessThan,
    kUnsignedLessThanOrEqual
  }
}

export class LoadOp extends Operation {
  taggedBase: boolean;
  loadedRep: MemoryRepresentation;
  elementSizeLog2: number;
  offset: number;

  constructor(index: number, outputRep: Representation, taggedBase: boolean,
      loadedRep: MemoryRepresentation,
      elementSizeLog2: number, offset: number) {
    super(index, outputRep, Opcode.kLoad);
    this.taggedBase = taggedBase;
    this.loadedRep = loadedRep;
    this.elementSizeLog2 = elementSizeLog2;
    this.offset = offset;
  }
}

export class Block {
  type: BlockType;
  index: number;
  x: number;
  y: number;
  w: number = 270;
  h: number = 380;
  private _operations = new Array<Operation>();
  private _predecessors = new Array<Block>();
  private _successors = new Array<Block>();

  constructor(type: BlockType, index: number, x: number, y: number) {
    this.type = type;
    this.index = index;
    this.x = x;
    this.y = y;
  }

  // Do not call this directly. Use Graph.addOperation.
  _addOperation(operation: Operation) {
    this._operations.push(operation);
  }

  operations(): Array<Operation> {
    return this._operations;
  }

  operation(index: number): Operation {
    return this._operations[index];
  }

  successors(): Array<Block> {
    return this._successors;
  }

  layout(props: IRenderProperties) {
    this.h = this._operations.length * props.OPERATION_HEIGHT + props.OPERATION_MARGIN_TOP + props.OPERATION_MARGIN_BOTTOM;
  }

  static addEdge(from: Block, to: Block) {
    from._successors.push(to);
    to._predecessors.push(from);
  }
}

export class Graph {
  private _blocks = new Array<Block>();
  private _operations = new Array<Operation>();

  constructor() {}

  createBlock(index: number, type: BlockType): Block {
    if(this._blocks[index] !== undefined) throw "Block with this index already exists";
    this._blocks[index] = new Block(type, index, 0, 0); //200, 400 * index);
    return this._blocks[index];
  }

  addOperation(blockIndex: number, operation: Operation) {
    const operationIndex = operation.index;
    if(this._operations[operationIndex] !== undefined) {
      throw "Operation with this index already exists";
    }
    this._operations[operationIndex] = operation;
    this.getBlock(blockIndex)._addOperation(operation);
  }

  // createOperation(index: number, outputRep: Representation, opcode: Opcode, inputs: Array<Input>): Operation {
  //   if(this._operations[index] !== undefined) throw "Operation with this index already exists";
  //   this._operations[index] = new Operation(index, outputRep, opcode, inputs);
  //   return this._operations[index];
  // }

  getBlock(index: number): Block {
    return this._blocks[index];
  }

  blocks(): Array<Block> {
    return this._blocks;
  }

  block(index: number): Block {
    return this._blocks[index];
  }

  getOperation(index: number): Operation {
    return this._operations[index];
  }

  layout(props: IRenderProperties) {
    let y = 100;
    let x = 200;
    for(let i = 0; i < this._blocks.length; ++i) {
      const b = this._blocks[i];
      b.x = x;
      b.y = y;
      b.layout(props);
      y += b.h;
      y += props.MINIMUM_VERTICAL_BLOCK_SPACING;
    }
  }
}

