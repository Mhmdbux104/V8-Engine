import { Block, BlockType, BranchHint, BranchOp, ComparisonOp, ConstantOp, GotoOp, Graph, LoadOp, MemoryRepresentation, Opcode, Operation, ParameterOp, Representation } from "./graph";

export class ParseError {
  text: string;

  constructor(text: string) {
    this.text = text;
  }

  static UnexpectedPropertyValue(propertyName: string, value: string): ParseError {
    return new ParseError(`Found unexpected value '${value}' for property '${propertyName}'`);
  }

  static InvalidPropertyFormat(propertyName: string, value: string): ParseError {
    return new ParseError(`Value '${value}' for property '${propertyName}' has an unexpected format`);
  }
}

function blockType(type: string): BlockType {
  switch(type) {
    case "BLOCK":
      return BlockType.kBlock;
    case "MERGE":
      return BlockType.kMerge;
    default:
      throw "Invalid block type";
  }
}

class OperationData {
  id: number;
  blockId: number;
  title: string;
  property: string = "";

  constructor(id: number, blockId: number,title: string) {
    this.id = id;
    this.blockId = blockId;
    this.title = title;
  }
}

function parseProperties(d: OperationData, regex: RegExp): Array<string> {
  const match = d.property.match(regex);
  if(!match) throw ParseError.InvalidPropertyFormat("properties", d.property);
  const x = match.slice(1);
  // console.log(x);
  return x;
}

function parseConstantOpKind(text: string): ConstantOp.Kind {
  switch(text) {
    case "word32": return ConstantOp.Kind.kWord32;
    case "word64": return ConstantOp.Kind.kWord64;
    case "float32": return ConstantOp.Kind.kFloat32;
    case "float64": return ConstantOp.Kind.kFloat64;
    case "smi": return ConstantOp.Kind.kSmi;
    // kNumber,
    // kTaggedIndex,
    case "external": return ConstantOp.Kind.kExternal;
    case "heap object": return ConstantOp.Kind.kHeapObject;
    case "compressed heap object": return ConstantOp.Kind.kCompressedHeapObject;
    // kTrustedHeapObject,
    // kRelocatableWasmCall,
    // kRelocatableWasmStubCall,
    // kRelocatableWasmIndirectCallTarget,
    // kRelocatableWasmCanonicalSignatureId
    default:
      throw ParseError.UnexpectedPropertyValue("kind", text);
  }
}

function parseConstantOpStorage(kind: ConstantOp.Kind, storage: string): [string, string] {
  switch(kind) {
    case ConstantOp.Kind.kWord32:
    case ConstantOp.Kind.kWord64:
    case ConstantOp.Kind.kFloat32:
    case ConstantOp.Kind.kFloat64:
    case ConstantOp.Kind.kSmi:
    case ConstantOp.Kind.kNumber:
    case ConstantOp.Kind.kTaggedIndex:
      return [storage, ""];
    case ConstantOp.Kind.kExternal:
    case ConstantOp.Kind.kHeapObject:
    case ConstantOp.Kind.kCompressedHeapObject:
    case ConstantOp.Kind.kTrustedHeapObject:
    case ConstantOp.Kind.kRelocatableWasmCall:
    case ConstantOp.Kind.kRelocatableWasmStubCall:
    case ConstantOp.Kind.kRelocatableWasmIndirectCallTarget:
    case ConstantOp.Kind.kRelocatableWasmCanonicalSignatureId: {
      const match = storage.match(/(0x[0-9a-fA-F]+)(?: (<.*>))?/);
      if(!match) throw ParseError.InvalidPropertyFormat("storage", storage);
      return match!.slice(1, 3) as [string, string];
    }
  }
}

function parseBranchHint(text: string): BranchHint {
  switch(text) {
    case "None":  return BranchHint.kNone;
    case "True": return BranchHint.kTrue;
    case "False": return BranchHint.kFalse;
    default:
      throw ParseError.UnexpectedPropertyValue("BranchHint", text);
  }
}

function parseComparisonOpKind(text: string): ComparisonOp.Kind {
  switch(text) {
    case "Equal":
      return ComparisonOp.Kind.kEqual;
    case "SignedLessThan":
      return ComparisonOp.Kind.kSignedLessThan;
    case "SignedLessThanOrEqual":
      return ComparisonOp.Kind.kSignedLessThanOrEqual;
    case "UnsignedLessThan":
      return ComparisonOp.Kind.kUnsignedLessThan;
    case "UnsignedLessThanOrEqual":
      return ComparisonOp.Kind.kUnsignedLessThanOrEqual;
    default:
      throw ParseError.UnexpectedPropertyValue("kind", text);
  }
}

function parseRepresentation(text: string): Representation {
  switch(text) {
  case "None": return Representation.kNone;  
  case "Word32": return Representation.kWord32;
  case "Word64": return Representation.kWord64;
  case "Float32": return Representation.kFloat32;
  case "Float64": return Representation.kFloat64;
  case "Tagged": return Representation.kTagged;
  case "Compressed": return Representation.kCompressed;
  default:
    throw ParseError.UnexpectedPropertyValue("rep", text);
  }
}

function parseMemoryRepresentation(text: string): MemoryRepresentation {
  switch(text) {
    case "Int8":                      return MemoryRepresentation.kInt8;
    case "Uint8":                     return MemoryRepresentation.kUint8;
    case "Int16":                     return MemoryRepresentation.kInt16;
    case "Uint16":                    return MemoryRepresentation.kUint16;
    case "Int32":                     return MemoryRepresentation.kInt32;
    case "Uint32":                    return MemoryRepresentation.kUint32;
    case "Int64":                     return MemoryRepresentation.kInt64;
    case "Uint64":                    return MemoryRepresentation.kUint64;
    case "Float16":                   return MemoryRepresentation.kFloat16;
    case "Float32":                   return MemoryRepresentation.kFloat32;
    case "Float64":                   return MemoryRepresentation.kFloat64;
    case "AnyTagged":                 return MemoryRepresentation.kAnyTagged;
    case "TaggedPointer":             return MemoryRepresentation.kTaggedPointer;
    case "TaggedSigned":              return MemoryRepresentation.kTaggedSigned;
    case "AnyUncompressedTagged":     return MemoryRepresentation.kAnyUncompressedTagged;
    case "UncompressedTaggedPointer": return MemoryRepresentation.kUncompressedTaggedPointer;
    case "UncompressedTaggedSigned":  return MemoryRepresentation.kUncompressedTaggedSigned;
    case "ProtectedPointer":          return MemoryRepresentation.kProtectedPointer;
    case "IndirectPointer":           return MemoryRepresentation.kIndirectPointer;
    case "SandboxedPointer":          return MemoryRepresentation.kSandboxedPointer;
    case "Simd128":                   return MemoryRepresentation.kSimd128;
    case "Simd256":                   return MemoryRepresentation.kSimd256;
    default: 
      throw ParseError.UnexpectedPropertyValue("MemoryRepresentation", text);
  }
}

function parseOperationFromData(d: OperationData): Operation {
  switch(d.title) {
    case "Parameter": {
      const [parameterIndex, debugName] = parseProperties(d, /\[(\d+)(?:, (.*))?\]/);
      return new ParameterOp(d.id, Representation.kTagged,
        parseInt(parameterIndex), debugName ?? "");
    }
    case "Constant": {
      const [kindStr, storage] = parseProperties(d, /\[([^:]+): (.*)\]$/);
      const kind = parseConstantOpKind(kindStr);
      const [valueOrAddress, valueName] = parseConstantOpStorage(kind, storage);
      return new ConstantOp(d.id, ConstantOp.representationForKind(kind), kind, valueOrAddress, valueName);
    }
    case "Goto": {
      const [targetStr, backedge] = parseProperties(d, /\[B(\d+), \d\]/);
      const target = parseInt(targetStr);
      // We ignore backedge here and compute that from the graph when necessary.
      return new GotoOp(d.id, target);
    }
    case "Branch": {
      const [trueBlockStr, falseBlockStr, hintStr] = parseProperties(d, /\[B(\d+), B(\d+), (.+)\]/);
      const trueBlock = parseInt(trueBlockStr);
      const falseBlock = parseInt(falseBlockStr);
      const hint = parseBranchHint(hintStr);
      return new BranchOp(d.id, trueBlock, falseBlock, hint);
    }
    case "Comparison": {
      const [kindStr, repStr] = parseProperties(d, /\[(.*), (.*)\]/);
      const kind = parseComparisonOpKind(kindStr);
      const rep = parseRepresentation(repStr);
      return new ComparisonOp(d.id, kind, rep);
    }
    case "Load": {
      // const props = parseProperties(d, /\[(tagged base|raw)(, unaligned)?,.*\]/);
      const props = d.property.substring(1, d.property.length - 1).split(',').map(s => s.trim());
      let i = 0;
      const taggedBase = (props[i++] === "tagged base");
      let maybe_unaligned = false;
      if(props[i] === "unaligned") {
        maybe_unaligned = true;
        ++i;
      }
      let with_trap_handler = false;
      if(props[i] === "protected") {
        with_trap_handler = true;
        ++i;
      }
      let loadedRep = parseMemoryRepresentation(props[i++]);
      let resultRep = parseRepresentation(props[i++]);
      let elementSizeLog2 = 0;
      let offset = 0;
      if(i < props.length) {
        let match = props[i].match(/element size: (\d+)/);
        if(match) {
          elementSizeLog2 = parseInt(match[1]);
          ++i;
        }
      }
      if(i < props.length) {
        let match = props[i].match(/offset: (\d+)/);
        if(match) {
          offset = parseInt(match[1]);
          ++i;
        }
      }
      if(i !== props.length) {
        throw ParseError.InvalidPropertyFormat("property", d.property);
      }
      return new LoadOp(d.id, resultRep, taggedBase, loadedRep, elementSizeLog2, offset);
    }
    default: {
      const msg = `Unhandled operation: ${d.id}:${d.title}${d.property}`;
      console.error(msg);
      // throw msg;
      return new Operation(d.id, Representation.kNone, Opcode.kUnhandled);
    }
  }
}

export function parseGraphFromJson(json: any, phaseName: string): Graph | undefined {
  const operationData = new Map<number, OperationData>();

  for(let phaseIndex = 0; phaseIndex < json.phases.length; ++phaseIndex) {
    const phase = json.phases[phaseIndex];
    if(phase.type === 'turboshaft_graph' && phase.name === phaseName) {
      const g = new Graph();

      phase.data.blocks.forEach((b: any) => {
        const block = g.createBlock(b.id, blockType(b.type));
        for(const p of b.predecessors) {
          const pred: Block = g.block(p);
          Block.addEdge(pred, block);
        }
      });

      phase.data.nodes.forEach((n: any) => {
        operationData.set(n.id, new OperationData(n.id, n.block_id, n.title));
        // const operation = parseOperationFromJson(n);
        // g.getBlock(n.block_id).addOperation(operation, false);
      });

      // g.layout();

     // Parse 'Properties' data.
      {
        const propertiesPhase = json.phases[++phaseIndex];
        propertiesPhase.data.forEach((p: any) => {
          operationData.get(p.key)!.property = p.value;
        });
      }

      // Create operations.
      operationData.forEach((d: OperationData) => {
        const operation = parseOperationFromData(d);
        g.addOperation(d.blockId, operation);
      });

      // Add operation's inputs.
      phase.data.edges.forEach((e: any) => {
        const def = g.getOperation(e.source);
        const use = g.getOperation(e.target);
        def.addUse(use);
        use.addInput(def);
      });

      console.log(g);
      return g;
    }
  }

  return undefined;
}