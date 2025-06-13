import { Rect } from "../rect";
import { ENABLE_BLOCK_CACHING, ENABLE_VIEWPORT_CULLING } from "./client";
import { Block, BlockType, BranchHint, BranchOp, ComparisonOp, ConstantOp, GotoOp, Graph, LoadOp, MemoryRepresentation, Opcode, Operation, ParameterOp, Representation } from "./graph";
import { IRenderProperties } from "./i-render-properties";

class CachedBlock {
  element: HTMLCanvasElement;
  context: CanvasRenderingContext2D;
  dirty: boolean = true;

  constructor(width: number, height: number) {
    this.element = document.createElement("canvas");
    this.element.width = width;
    this.element.height = height;
    this.context = this.element.getContext("2d")!;
  }
}

export class GraphRenderer implements IRenderProperties {
  // Render properties.
  readonly BLOCK_FONT: string = "bold 20px 'Lucida Console', monospace";
  readonly BLOCK_HEADER_MARGIN_TOP: number = 8;
 
  readonly OPERATION_FONT: string = "16px 'Lucida Console', monospace";
  readonly OPERATION_MARGIN_LEFT_RIGHT: number = 4;
  readonly OPERATION_MARGIN_TOP: number = 32;
  readonly OPERATION_MARGIN_BOTTOM: number = 4;
  readonly OPERATION_HEIGHT: number = 24;
  readonly OPERATION_PADDING_TOP: number = 6;
  readonly OPERATION_PADDING_LEFT: number = 4;
  readonly MINIMUM_VERTICAL_BLOCK_SPACING: number = 40;

  firstDraw: boolean = true;
  blockCache = new Map<number, CachedBlock>();
  blockCacheDirty = new Map<number, boolean>();
  // TODO: Should grab this from graph.
  representationForWordPtr: Representation = Representation.kWord64;

  constructor() {
  }

  isVisible(viewport: Rect, block: Block): boolean {
    if(!ENABLE_VIEWPORT_CULLING) return true;
    return viewport.overlapsWith(block.x, block.y, block.w, block.h);
  }

  draw(context: CanvasRenderingContext2D, viewport: Rect, graph: Graph) {
    graph.blocks().forEach((b) => {
      // Draw edge if either block is visible.
      if(this.isVisible(viewport, b)) {
        for(let s of b.successors()) this.drawEdge(context, b, s);
      } else {
        for(let s of b.successors()) {
          if(this.isVisible(viewport, s)) {
            this.drawEdge(context, b, s);
          }
        }
      }

      if(!ENABLE_VIEWPORT_CULLING || viewport.overlapsWith(b.x, b.y, b.w, b.h)) {
        this.drawBlock(context, b);
      }
    });
  }

  drawBlock(context: CanvasRenderingContext2D, block: Block) {
    if (!ENABLE_BLOCK_CACHING) {
      // Skip cache entirely.
      this.drawBlockImpl(context, block, block.x, block.y);
      return;
    }

    let cachedBlock = this.blockCache.get(block.index)!;
    if(cachedBlock === undefined) {
      cachedBlock = new CachedBlock(block.w, block.h);
      this.blockCache.set(block.index, cachedBlock);
    }
    if(cachedBlock.dirty) {
      // Redraw cached block.
      this.drawBlockImpl(cachedBlock.context, block, 0, 0);
      cachedBlock.dirty = false;
    }

    // Stamp cached block onto context.
    context.drawImage(cachedBlock.element, block.x, block.y);
  }

  drawBlockImpl(context: CanvasRenderingContext2D, block: Block, offsetX: number, offsetY: number) {
    // 1. Block background
    context.fillStyle = "lightblue";
    context.fillRect(offsetX, offsetY, block.w, block.h);
    context.strokeRect(offsetX, offsetY, block.w, block.h);

    // 2. Block header
    context.fillStyle = "black";
    context.font = this.BLOCK_FONT;
    context.textBaseline = "top";
    context.textAlign = "center";
    switch(block.type) {
      case BlockType.kBlock:
        context.fillText(`Block ${block.index}`, offsetX + block.w / 2,
          offsetY + this.BLOCK_HEADER_MARGIN_TOP, block.w);
        break;
      case BlockType.kMerge:
        context.fillText(`Merge ${block.index}`, offsetX + block.w / 2,
          offsetY + this.BLOCK_HEADER_MARGIN_TOP, block.w);
        break;
    }

    // 3. Operations
    // 3a Setup context.
    context.font = this.OPERATION_FONT;
    context.textAlign = "left";

    // 3b Draw operations.
    const opW = block.w - 2* this.OPERATION_MARGIN_LEFT_RIGHT;
    const opX = offsetX + this.OPERATION_MARGIN_LEFT_RIGHT;
    for(let i = 0; i < block.operations().length; ++i) {
      const opY = offsetY + this.OPERATION_MARGIN_TOP + i * this.OPERATION_HEIGHT;
      this.drawOperation(context, block.operation(i), opX, opY, opW, this.OPERATION_HEIGHT);
    }
  }

  drawEdge(context: CanvasRenderingContext2D, src: Block, dst: Block) {
      context.beginPath();
      context.moveTo(src.x + src.w / 2, src.y + src.h);
      context.lineTo(dst.x + dst.w / 2, dst.y);
      context.stroke();
  }

  repTag(rep: Representation): string {
    switch(rep) {
      case Representation.kNone: return "";
      case Representation.kWord32: return "w";
      case Representation.kWord64: return "W";
      case Representation.kWordPtr:
        return this.repTag(this.representationForWordPtr);
      case Representation.kFloat32: return "f";
      case Representation.kFloat64: return "F";
      case Representation.kTagged: return "t";
      case Representation.kCompressed: return "c";
    }
  }

  memTag(mem: MemoryRepresentation): string {
    switch(mem) {
      case MemoryRepresentation.kInt8: return "i8";
      case MemoryRepresentation.kUint8: return "u8";
      case MemoryRepresentation.kInt16: return "i16";
      case MemoryRepresentation.kUint16: return "u16";
      case MemoryRepresentation.kInt32: return "i32";
      case MemoryRepresentation.kUint32: return "u32";
      case MemoryRepresentation.kInt64: return "i64";
      case MemoryRepresentation.kUint64: return "u64";
      case MemoryRepresentation.kFloat16: return "f16";
      case MemoryRepresentation.kFloat32: return "f32";
      case MemoryRepresentation.kFloat64: return "f64";
      case MemoryRepresentation.kAnyTagged: return "t";
      case MemoryRepresentation.kTaggedPointer: return "tp";
      case MemoryRepresentation.kTaggedSigned: return "ts";
      case MemoryRepresentation.kAnyUncompressedTagged: return "ut";
      case MemoryRepresentation.kUncompressedTaggedPointer: return "utp";
      case MemoryRepresentation.kUncompressedTaggedSigned: return "uts";
      case MemoryRepresentation.kProtectedPointer: return "pp";
      case MemoryRepresentation.kIndirectPointer: return "ip";
      case MemoryRepresentation.kSandboxedPointer: return "sp";
      case MemoryRepresentation.kSimd128: return "s128";
      case MemoryRepresentation.kSimd256: return "s256";
    }
  }

  indexToString(index: number, rep: Representation): string {
    return `${this.repTag(rep)}${index}`;
  }

  inputToString(input: Operation): string {
    return this.indexToString(input.index, input.outputRep);
  }

  input(op: Operation, index: number): string {
    return this.inputToString(op.input(index));
  }

  drawPrefix(context: CanvasRenderingContext2D, index: number, rep: Representation, x: number, y: number): number {
    let text;
    if(rep == Representation.kWordPtr) rep = this.representationForWordPtr;
    switch(rep) {
      case Representation.kNone:
        context.fillStyle = "gray";
        context.fillText(` ${index} : `, x, y);
        context.fillStyle = "black";
        return x + context.measureText(` ${index} : `).width;
      case Representation.kWord32:
      case Representation.kWord64:
      case Representation.kFloat32:
      case Representation.kFloat64:
      case Representation.kTagged:
      case Representation.kCompressed:
        text = `${this.repTag(rep)}${index} = `;
        break;
      case Representation.kWordPtr:
        throw "Unreachable";
    }

    context.fillText(text, x, y);
    return x + context.measureText(text).width;
  }

  truncateTo(text: string, maxLength: number, preserveLast: number = 0): string {
    if(text.length <= maxLength) return text;
    return text.substring(0, maxLength - 2 - preserveLast) + ".." + text.substring(text.length - preserveLast);
  }

  drawOperation(context: CanvasRenderingContext2D, operation: Operation, x: number, y: number, w: number, h: number) {
    context.strokeRect(x, y, w, h);
    // context.fillStyle = "black";
    // context.font = this.OPERATION_FONT;
    y += this.OPERATION_PADDING_TOP;
    x += this.OPERATION_PADDING_LEFT;

    let cursor = this.drawPrefix(context, operation.index, operation.outputRep, x, y);
    switch(operation.opcode) {
      case Opcode.kAdd:
        context.fillText(`${this.input(operation, 0)} + ${this.input(operation, 1)}`, cursor, y);
        break;
      case Opcode.kParameter: {
        const op = operation as ParameterOp;
        if(op.debugName.length > 0) {
          context.fillText(`Param[${op.index},${op.debugName}]`, cursor, y);
        } else {
          context.fillText(`Param[${op.index}]`, cursor, y);
        }
        break;
      }
      case Opcode.kConstant: {
        const op = operation as ConstantOp;
        switch(op.kind) {
          case ConstantOp.Kind.kWord32:
          case ConstantOp.Kind.kWord64:
          case ConstantOp.Kind.kFloat32:
          case ConstantOp.Kind.kFloat64:
          case ConstantOp.Kind.kSmi:
          case ConstantOp.Kind.kNumber:
          case ConstantOp.Kind.kTaggedIndex:
            context.fillText(op.valueOrAddress, cursor, y);
            break;
          case ConstantOp.Kind.kExternal:
            context.fillText(op.valueOrAddress, cursor, y);
            break;
          case ConstantOp.Kind.kHeapObject:
          case ConstantOp.Kind.kCompressedHeapObject:
          case ConstantOp.Kind.kTrustedHeapObject:
          case ConstantOp.Kind.kRelocatableWasmCall:
          case ConstantOp.Kind.kRelocatableWasmStubCall:
          case ConstantOp.Kind.kRelocatableWasmIndirectCallTarget:
          case ConstantOp.Kind.kRelocatableWasmCanonicalSignatureId:
            context.fillText(this.truncateTo(op.valueName, 20, 1), cursor, y);
            break;
        }
        break;
      }
      case Opcode.kGoto: {
        const target = (operation as GotoOp).targetBlock;
        context.fillText(`Goto B${target}`, cursor, y);
        break;
      }
      case Opcode.kBranch: {
        const op = operation as BranchOp;
        switch(op.hint) {
          case BranchHint.kNone:
            context.fillText(`Branch ${this.input(op, 0)} B${op.trueBlock} B${op.falseBlock}`, cursor, y);
            break;
          case BranchHint.kTrue:
            context.fillText(`Branch ${this.input(op, 0)} [B${op.trueBlock}] B${op.falseBlock}`, cursor, y);
            break;
          case BranchHint.kFalse:
            context.fillText(`Branch ${this.input(op, 0)} B${op.trueBlock} [B${op.falseBlock}]`, cursor, y);
            break;
        }
        break;
      }
      case Opcode.kComparison: {
        const op = operation as ComparisonOp;
        const lhs = this.input(op, 0);
        const rhs = this.input(op, 1);
        let comp;
        switch(op.kind) {
          case ComparisonOp.Kind.kEqual:
            comp = "=";
            break;
          case ComparisonOp.Kind.kSignedLessThan:
            comp = "<";
            break;
          case ComparisonOp.Kind.kSignedLessThanOrEqual:
            comp = "\u2264";
            break;
          case ComparisonOp.Kind.kUnsignedLessThan:
            comp = "\u228F";
            break;
          case ComparisonOp.Kind.kUnsignedLessThanOrEqual:
            comp = "\u2291";
            break;
        }
        // Not showing rep for now. We could add this, though.
        context.fillText(`${lhs} ${comp} ${rhs}`, cursor, y);
        break;
      }
      case Opcode.kLoad: {
        const op = operation as LoadOp;
        let offsetStr = "";
        if(op.offset > 0) offsetStr = ` + ${op.offset}`;
        else if(op.offset < 0) offsetStr = ` - ${-op.offset}`;

        if(op.inputs.length === 1) {
          // No index input.
          context.fillText(`${this.memTag(op.loadedRep)}[${this.input(op, 0)}${offsetStr}]`, cursor, y);
        } else {
          let indexStr = `+ ${this.input(op, 1)}`;
          if(op.elementSizeLog2 > 0) indexStr += `*${2**op.elementSizeLog2}`;
          context.fillText(`${this.memTag(op.loadedRep)}[${this.input(op, 0)}${indexStr}${offsetStr}]`, cursor, y);
        }
        break;
      }
      default:
        break;
    }
  }
}