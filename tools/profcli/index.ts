// Types for the JSON file.

interface DeoptInfo {
  tm : number;
  inliningId : number;
  scriptOffset: number;
  posText : string;
  reason : string;
  bailoutType: string;
}

interface SourceData {
  script : number;
  start : number;
  end : number;
  positions : string | number[];
  inlined : string | number[];
  fns : number[];
}

interface FunctionData {
  name : string;
  codes : number[];
}

interface CodeData {
  name : string;
  type : string;
  kind? : string;
  func? : number;
  tm? : number;
  source? : SourceData;
  deopt? : DeoptInfo;
}

interface TickData {
  tm : number;    // Timestamp.
  vm : number;    // VM state.
  s : number[];   // Stack trace, sequence of pairs <code-id>, <offset>.
  src : number[]; // Sequence of triples <SFI>,<pos>,<idx>
                  // where <SFI>  is an index to the SFI table,
                  //       <code> is an index to the original entry in s.
                  //       <pos>  is source position inside the <SFI> function.
}

interface ScriptData {
  name : string;
  source : string;
  lineOffsets? : number[];
}

interface ProfileData {
  code : CodeData[];
  functions : FunctionData[];
  ticks : TickData[];
  scripts? : (string | ScriptData)[];
}

function resolveCodeKind(code : CodeData) : string {
  if (!code || !code.type) {
    return "UNKNOWN";
  } else if (code.type === "CPP") {
    return "CPP";
  } else if (code.type === "SHARED_LIB") {
    return "LIB";
  } else if (code.type === "CODE") {
    if (code.kind === "LoadIC" ||
        code.kind === "StoreIC" ||
        code.kind === "KeyedStoreIC" ||
        code.kind === "KeyedLoadIC" ||
        code.kind === "LoadGlobalIC" ||
        code.kind === "Handler") {
      return "IC";
    } else if (code.kind === "BytecodeHandler") {
      return "BC";
    } else if (code.kind === "Stub") {
      return "STUB";
    } else if (code.kind === "Builtin") {
      return "BUILTIN";
    } else if (code.kind === "RegExp") {
      return "REGEXP";
    }
    console.log("Unknown CODE: '" + code.kind + "'.");
    return "CODE";
  } else if (code.type === "JS") {
    if (code.kind === "Builtin") {
      return "JSUNOPT";
    } else if (code.kind === "Opt") {
      return "JSOPT";
    } else if (code.kind === "Unopt") {
      return "JSUNOPT";
    }
  }
  console.log("Unknown code type '" + code.type + "'.");
}

export enum TreeStyle {
  BottomUp,
  TopDown,
  CategorizedBottomUp
}

export enum TreeExpansion {
  CodeObject,
  InlinedCode,
  InlinedCodeWithSourcePositions
}

export class TreeParameters {
  filter : (codeId : number, data : ProfileData) => boolean;
  style : TreeStyle;
  isBottomUp : boolean;
  expansion : TreeExpansion;
}

function resolveCodeKindAndVmState(code : CodeData, vmState : number) : string {
  let kind = resolveCodeKind(code);
  if (kind === "CPP") {
    if (vmState === 1) {
      kind = "CPPGC";
    } else if (vmState === 2) {
      kind = "CPPCOMP";
    } else if (vmState === 4) {
      kind = "CPPEXT";
    }
  }
  return kind;
}


// Utility functions for working with sources.
const sourcePosRe = /(\d+)O(\d+)(I(\d)+)?/;

// Expands source position and inliningh position data from string format
// to a number array format.
// TODO remove export.
export function expandSourceData(source : SourceData) {
  // Expand source positions to arrays.
  if (typeof source.inlined === "string") {
    const inlined = source.inlined.split("F");
    const unpacked : number[] = [];
    for (let i = 1; i < inlined.length; i++) {
      const m = inlined[i].match(sourcePosRe);
      unpacked.push(parseInt(m[1]));  // Function id.
      unpacked.push(parseInt(m[2]));  // Offset.
      const outer = m[4] ? parseInt(m[4]) : -1;
      unpacked.push(outer);  // Outer (parent) inlined.
      if (outer === - 1) {
        unpacked.push(0);  // Inlining depth.
      } else {
        // Check that the outer frame is in the array.
        console.assert(outer < i - 1);
        // Take inlining depth from parent.
        unpacked.push(unpacked[outer * 4 + 3] + 1);
      }
    }
    source.inlined = unpacked;
  }

  if (typeof source.positions === "string") {
    const positions = source.positions.split("C");
    const unpacked = [];
    for (let i = 1; i < positions.length; i++) {
      const m = positions[i].match(sourcePosRe);
      unpacked.push(parseInt(m[1]));  // Code offset.
      unpacked.push(parseInt(m[2]));  // Source offset.
      const outer = m[4] ? parseInt(m[4]) : -1;
      unpacked.push(outer);  // Index of outer (parent) inlined frame.
      if (outer === - 1) {
        unpacked.push(0);  // Inlining depth.
      } else {
        // Take inlining depth from parent.
        unpacked.push(source.inlined[outer * 4 + 3] + 1);
      }
    }
    source.positions = unpacked;
  }
}

// TODO remove export.
export function expandScriptData(scriptId : number, data : ProfileData) {
  if (!data.scripts[scriptId]) return;
  // If the script data is a string, make it into an object.
  if (typeof data.scripts[scriptId] === "string") {
    data.scripts[scriptId] = {
      name : "<" + scriptId + ">",
      source : data.scripts[scriptId] as string
    };
  }
  let scriptData = data.scripts[scriptId] as ScriptData;

  // Ensure line end offsets are computed.
  if (!scriptData.lineOffsets) {
    let s = scriptData.source;
    const lineEnds = [];
    let i = s.indexOf("\n");
    while (i !== -1) {
      lineEnds.push(i);
      i = s.indexOf("\n", i + 1);
    }
    scriptData.lineOffsets = lineEnds;
  }
  return scriptData;
}

// TODO remove export.
export function findLineForPosition(scriptId : number, position : number,
                             data : ProfileData) : [number, number] {
  let script = expandScriptData(scriptId, data);
  let lineEnds = script.lineOffsets;

  let l = 0;
  let h = lineEnds.length - 1;

  while (l + 1 < h) {
    let m = (l + h) >> 1;
    if (position <= lineEnds[m - 1]) {
      h = m;
    } else {
      l = m;
    }
  }
  if (l > 0) {
    position -= lineEnds[l - 1];
  }
  return [l, position];
}

class SourcePosition {
  functionId : number;
  position : number;
  inliningDepth : number

  constructor(functionId : number, position : number, inliningDepth : number) {
    this.functionId = functionId;
    this.position = position;
    this.inliningDepth = inliningDepth;
  }

  toString() : string {
    return "F" + this.functionId +
           "P" + this.position +
           "I" + this.inliningDepth;
  }
}

function findSourcePositionOffset(codeOffset : number,
                      source : SourceData) : number {
  expandSourceData(source);
  let positions = source.positions as number[];
  let positionCount = positions.length / 4;

  // Search for the code offset.
  let pos : number;
  if (codeOffset < positions[0]) {
    // The offset is before the first position.
    pos = 0;
  } else if (codeOffset >= positions[positionCount * 4]) {
    // The offset is at or after the last position
    pos = positionCount - 1;
  } else {
    // Do binary search.
    let l = 0;
    let h = positionCount - 1;
    while (l + 1 < h) {
      const m = (l + h) >> 1;
      if (codeOffset < positions[4 * m]) {
        h = m;
      } else {
        l = m;
      }
    }
    pos = l;
  }
  return pos;
}

function getInliningDepthFromPos(pos : number, source : SourceData) : number {
  let positions = source.positions as number[];
  return positions[4 * pos + 3];
}

function getInliningDepthFromCodeOffset(codeOffset : number,
                                        source : SourceData) : number {
  let pos = findSourcePositionOffset(codeOffset, source);
  return getInliningDepthFromPos(pos, source);
}

// Finds a source position for given {codeOffset} and {inliningDepth},
// counted from the top of the stack. For {inliningDepth} === -1,
// it returns the position at the bottom of the stack.
export function searchSource(pos : number,
                      inliningDepth : number,
                      currentFunction : number,
                      source : SourceData) : SourcePosition {
  let positions = source.positions as number[];
  // Now we have the position, let us find the frame at the requested
  // inlining depth.
  const inlineDepthAtPosition = positions[4 * pos + 3];
  if (inliningDepth > inlineDepthAtPosition) {
    return null;
  }
  if (inliningDepth === -1) {
    inliningDepth = inlineDepthAtPosition - 1;
  }
  // Shortcut for depth 0.
  if (inliningDepth === 0) {
    return {
      functionId : currentFunction,
      position : positions[4 * pos + 1],
      inliningDepth : inliningDepth
    }
  }

  let position = positions[4 * pos + 1];
  let inlineId = positions[4 * pos + 2];
  const inlined = source.inlined as number[];
  // Count from the top of the stack.
  for (let i = 0; i < inliningDepth; i++) {
    position = inlined[4 * inlineId + 1];
    inlineId = inlined[4 * inlineId + 2];
  }
  if (inlineId !== -1) {
    currentFunction = source.fns[inlined[4 * inlineId]];
  }
  return new SourcePosition(currentFunction, position, inliningDepth);
}

export function defaultTreeParameters() : TreeParameters {
  return {
    filter : null,
    style : TreeStyle.BottomUp,
    isBottomUp : true,
    expansion : TreeExpansion.CodeObject
  };
}

// Main class encapsulating the profile data.
export class Profile {
  data : ProfileData;

  constructor(json : any) {
    this.data = json;
  }

  createTree(params? : TreeParameters) : TreeNode {
    params = Object.assign(defaultTreeParameters(), params);
    if (params.style === TreeStyle.BottomUp ||
        params.style === TreeStyle.TopDown) {
      params = Object.assign({}, params,
          { isBottomUp : (params.style === TreeStyle.BottomUp)});
      return this.createPlainTree(params);
    } else if (params.style === TreeStyle.CategorizedBottomUp) {
      params = Object.assign({}, params, { isBottomUp : true });
      return this.createCategorizedBottomUpTree(params);
    }
    throw "Not implemented - unknown style";
  }

  private createPlainTree(parameters : TreeParameters) : TreeNode {
    let tree = new ExpandableTreeNode(this.data, "root", "ROOT", parameters);

    for (let i = 0; i < this.data.ticks.length; i++) {
      let stack = this.data.ticks[i].s;
      let depth = parameters.isBottomUp ? 0 : stack.length - 2;
      tree.frameList.addFrameToFrameList(i, FramePosition.initialDepth);
      tree.tickCount++;
    }

    return tree;
  }

  private createCategorizedBottomUpTree(parameters : TreeParameters) : TreeNode {
    let tree = new FixedTreeNode("root", "ROOT");

    let categories = new Map<string, ExpandableTreeNode>();
    let addCategory = (name : string, types : string[]) => {
      let node = new ExpandableTreeNode(this.data, name, "CAT", parameters);
      for (let i = 0; i < types.length; i++) {
        categories.set(types[i], node);
      }
      tree.addChild(new TreeNodeChild(node));
    }
    addCategory("JS Optimized", [ "JSOPT" ]);
    addCategory("JS Unoptimized", [ "JSUNOPT", "BC" ]);
    addCategory("IC", [ "IC" ]);
    addCategory("RegExp", [ "REGEXP" ]);
    addCategory("Other generated", [ "STUB", "BUILTIN" ]);
    addCategory("C++", [ "CPP", "LIB" ]);
    addCategory("C++/GC", [ "CPPGC" ]);
    addCategory("C++/Compiler", [ "CPPCOMP" ]);
    addCategory("C++/External", [ "CPPEXT" ]);
    addCategory("Unknown", [ "UNKNOWN" ]);
    for (let i = 0; i < this.data.ticks.length; i++) {
      let stack = this.data.ticks[i].s;
      let vmState = this.data.ticks[i].vm;
      if (stack.length === 0) continue;

      // Get the category from the top-most frame.
      let codeId = stack[0];
      let code = codeId >= 0 ? this.data.code[codeId] : undefined;
      let kind = resolveCodeKindAndVmState(code, vmState);
      let node = categories.get(kind);

      node.frameList.addFrameToFrameList(i, FramePosition.initialDepth);
      node.tickCount++;
      tree.tickCount++;
    }
    return tree;
  }
}

class FrameList {
  // We store list of ticks and positions within the ticks stack by
  // storing flattened triplets of { tickIndex, depth, count }.
  // Triplet { 123, 2, 3 } encodes positions in ticks 123, 124, 125,
  // all of them at depth 2. The flattened array is used to encode
  // position within the call-tree.
  pathList : number[];

  constructor() {
    this.pathList = [];
  }

  // The following function helps to encode such triplets.
  addFrameToFrameList(
      pathIndex : number, depth : number) {
    // Try to combine with the previous code run.
    let paths = this.pathList;
    if (paths.length > 0 &&
        paths[paths.length - 3] + 1 === pathIndex &&
        paths[paths.length - 2] === depth) {
      paths[paths.length - 1]++;
    } else {
      paths.push(pathIndex, depth, 1);
    }
  }
}

export enum TreeSort {
  TickCount,
  Name
}

export interface PrintTreeParameters {
  indent : number;
  depth : number;
  sort : TreeSort;
  minimumTicks : number;
}

function defaultPrintTreeParameters() : PrintTreeParameters {
  return {
    indent : 0,
    depth : 1000,
    sort : TreeSort.TickCount,
    minimumTicks : 1
  };
}

function childPrintTreeParameters(p : PrintTreeParameters) : PrintTreeParameters {
  return {
    indent : p.indent + 1,
    depth : p.depth - 1,
    sort : TreeSort.TickCount,
    minimumTicks : 1
  };
}

class GetChildrenFlags {
  isBottomUp : boolean;
  expansion : TreeExpansion;
}

export class TreeNode {
  name : string;
  type : string;
  tickCount : number = 0;

  constructor(name : string, type : string) {
    this.name = name;
    this.type = type;
  }

  protected defaultChildrenFlags() : GetChildrenFlags {
    return null;
  }

  static tickColumnWidth = 8;

  print(p? : PrintTreeParameters, flags? : GetChildrenFlags) {
    flags = flags || this.defaultChildrenFlags();
    p = p || defaultPrintTreeParameters();

    let tickString = this.tickCount.toString();
    tickString += " ".repeat(TreeNode.tickColumnWidth - tickString.length);

    let indent = "  ".repeat(p.indent);
    let name = "'" + this.name + "'";
    let kind = "[" + this.type + "] ";

    console.log(tickString + indent + kind + name);

    if (p.depth <= 0) return;

    p = childPrintTreeParameters(p);
    const children = this.getChildren(flags);
    switch (p.sort) {
      case TreeSort.Name:
        children.sort((l, r) => {
          if (l.node.name < r.node.name) return -1;
          else if (l.node.name === r.node.name) return 0;
          else return 1;
        });
        break;
      case TreeSort.TickCount:
        children.sort((l, r) => r.node.tickCount - l.node.tickCount);
        break;
    }
    children.forEach((c) => {
      c.node.print(p, flags);
    });
  }

  getChildren(flags? : GetChildrenFlags) : TreeNodeChild[] {
    return [];
  }
}

export class FunctionId {
  functionId : number;
  optimized : boolean;

  constructor(functionId : number, optimized : boolean) {
    this.functionId = functionId;
    this.optimized = optimized;
  }
}

export class CodeId {
  id : number;

  constructor(id : number) {
    this.id = id;
  }
}

export class FunctionIdAndPosition extends FunctionId {
  position : number;

  constructor(functionId : number, optimized : boolean, position : number) {
    super(functionId, optimized);
    this.position = position;
  }

  toString() : string {
    const opt = this.optimized ? "*" : "~";
    return opt + this.functionId + ":" + this.position;
  }
}

class SourcePositionWithCount {
  position : FunctionIdAndPosition;
  tickCount : number;
}

class TreeNodeChild {
  node? : TreeNode;
  edge? : Map<string, SourcePositionWithCount>;

  constructor(node : TreeNode) {
    this.node = node;
  }

  addTickAt(position : FunctionIdAndPosition) {
    if (!this.edge) this.edge = new Map();
    let key = position.toString();
    let positionAndCount = this.edge.get(key);
    if (!positionAndCount) {
      positionAndCount = { position, tickCount : 0 };
      this.edge.set(key, positionAndCount);
    }
    positionAndCount.tickCount++;
  }
}

export class FixedTreeNode extends TreeNode {
  children : TreeNodeChild[];

  constructor(name : string, type : string) {
    super(name, type);
    this.children = [];
  }

  addChild(node : TreeNodeChild) {
    this.children.push(node);
  }

  getChildren(flags? : GetChildrenFlags) : TreeNodeChild[] {
    return this.children;
  }
}

export class CallTreeNodeChildren {
  private parameters : TreeParameters;
  private data : ProfileData;
  private children : Map<string, TreeNodeChild> = new Map();

  constructor(data : ProfileData, parameters : TreeParameters) {
    this.data = data;
    this.parameters = parameters;
  }

  asArray() : TreeNodeChild[] {
    return Array.from(this.children.values());
  }

  private childIdFromCode(codeId : number, code : CodeData,
      sourcePosition : FunctionIdAndPosition,
      expansion : TreeExpansion) : string {
    // For JavaScript function, pretend there is one instance of optimized
    // function and one instance of unoptimized function per SFI.
    // Otherwise, just compute the id from code id.
    if (code.type !== "JS") return "!" + codeId;

    let id;
    if (expansion === TreeExpansion.CodeObject ||
        sourcePosition === null) {
      id = code.func.toString();
    } else if (expansion === TreeExpansion.InlinedCode) {
      id = sourcePosition.functionId.toString();
    } else {
      id = sourcePosition.functionId + "@" + sourcePosition.position;
    }
    return (code.kind === "Opt" ? "*" : "~") + id;
  }

  private findNextFrame(
      stack : number[], pos : FramePosition, flags : GetChildrenFlags) {
    let codeId = -1;
    let code = null;
    while (pos.valid()) {
      codeId = stack[pos.stackDepth];
      code = codeId >= 0 ? this.data.code[codeId] : undefined;
      if (!this.parameters.filter) return;
      let type = code ? code.type : undefined;
      let kind = code ? code.kind : undefined;
      if (this.parameters.filter(codeId, this.data)) return;
      pos.advance(flags, stack, this.data);
    }
  }

  static ownTicksName = "<BODY>";

  // Internal.
  addOrUpdateChildNode(stackIndex : number, pos : FramePosition,
                       flags : GetChildrenFlags,
                       sourcePosition : FunctionIdAndPosition) {
    let stack = this.data.ticks[stackIndex].s;

    // Get to the next frame that has not been filtered out.
    this.findNextFrame(stack, pos, flags);

    if (!pos.valid()) {
      // We reached the end without finding the next step.
      // If we are doing top-down call tree, update own ticks.
      if (!flags.isBottomUp) {
        let child = this.children.get(CallTreeNodeChildren.ownTicksName);
        let childNode;
        if (!child) {
          childNode = new TreeNode(CallTreeNodeChildren.ownTicksName,
              "OWN");
          child = new TreeNodeChild(childNode);
          this.children.set(CallTreeNodeChildren.ownTicksName, child);
          } else {
            childNode = child.node;
          }
        childNode.tickCount++;
        if (sourcePosition) {
          child.addTickAt(sourcePosition);
        }
      }
    } else {
      let codeId = stack[pos.stackDepth];
      let code = codeId >= 0 ? this.data.code[codeId] : undefined;

      console.assert(pos.stackDepth >= 0 && pos.stackDepth < stack.length);
      // We found a child node.
      let childId =
          this.childIdFromCode(codeId, code, sourcePosition, flags.expansion);
      let child = this.children.get(childId) as TreeNodeChild;
      let childNode;
      if (!child) {
        childNode = new CallTreeNode(this.data, codeId, this.parameters);
        child = new TreeNodeChild(childNode);
        this.children.set(childId, child);
      } else {
        childNode = child.node as CallTreeNode;
      }
      childNode.tickCount++;
      childNode.frameList.addFrameToFrameList(stackIndex, pos.encode());
      if (sourcePosition) {
        child.addTickAt(sourcePosition);
      }
    }
  }
}

class FramePosition {
  static initialDepth = -2;
  static invalidDepth = -1;
  static maxDepthLog2 = 6;

  stackDepth : number;

  // Confusingly, meaning of {inliningDepth} changes depending on whether we go
  // bottom-up or top-down. For top-down walk, {inliningDepth} = 0 means
  // top-most frame. For bottom-up walk, {inliningDepth} = 0 means the bottom-most
  // frame.
  inliningDepth : number;

  getFunctionIdAndPosition(isBottomUp : boolean, stack : number[], data : ProfileData)
      : FunctionIdAndPosition {
    if (this.stackDepth < 0) return null;
    const codeId = stack[this.stackDepth];
    if (codeId < 0)  return null;
    const code = data.code[codeId];
    if (code.type !== "JS")  return null;
    let source = code.source;
    let index = findSourcePositionOffset(stack[this.stackDepth + 1],
        code.source);
    let inliningDepth = this.inliningDepth;
    if (!isBottomUp) {
      inliningDepth =
          getInliningDepthFromPos(index, source) - inliningDepth - 1;
    }
    let pos = searchSource(index, inliningDepth, code.func, source);
    return new FunctionIdAndPosition(
        pos.functionId, code.kind === "Opt", pos.position);
  }

  constructor(encodedDepth : number) {
    if (encodedDepth >= 0) {
      this.stackDepth = 2 * (encodedDepth & ((1 << FramePosition.maxDepthLog2) - 1));
      this.inliningDepth = encodedDepth >> FramePosition.maxDepthLog2;
    } else {
      this.stackDepth = encodedDepth;
      this.inliningDepth = 0;
    }
  }

  encode() : number {
    console.assert((this.stackDepth >> 1) < (1 << FramePosition.maxDepthLog2));
    console.assert(this.stackDepth >= 0 || this.inliningDepth === 0);
    return (this.stackDepth >> 1) + (this.inliningDepth << FramePosition.maxDepthLog2);
  }

  advanceWithSourcePosition(flags : GetChildrenFlags, stack : number[], data : ProfileData) {
    let pos : FunctionIdAndPosition = null;
    if (!flags.isBottomUp) {
      pos = this.getFunctionIdAndPosition(flags.isBottomUp, stack, data);
    }
    this.advance(flags, stack, data);
    if (flags.isBottomUp) {
      pos = this.getFunctionIdAndPosition(flags.isBottomUp, stack, data);
    }
    return pos;
  }

  advance(flags : GetChildrenFlags, stack : number[], data : ProfileData) {
    if (flags.isBottomUp) {
      if (this.stackDepth === FramePosition.initialDepth) {
        // The initialization.
        this.stackDepth = 0;
        this.inliningDepth = 0;
        return;
      }
      if (flags.expansion === TreeExpansion.InlinedCode ||
          flags.expansion === TreeExpansion.InlinedCodeWithSourcePositions) {
        // If we are supposed to expand inlining, do it here. Note that it only
        // makes sense for optimized functions.
        const codeId = stack[this.stackDepth];
        if (codeId >= 0) {
          const code = data.code[codeId];
          if (code.type === "JS" && code.kind === "Opt") {
            this.inliningDepth++;
            let maxInliningDepth = getInliningDepthFromCodeOffset(
                stack[this.stackDepth + 1], code.source);
            if (this.inliningDepth <= maxInliningDepth) return;
          }
        }
      }
      this.stackDepth += 2;
      this.inliningDepth = 0;
      if (this.stackDepth >= stack.length) {
        this.invalidate();
      }
    } else {
      if (this.stackDepth === FramePosition.initialDepth) {
        // The initialization.
        this.stackDepth = stack.length - 2;
        this.inliningDepth = 0;
        return;
      }
      if (flags.expansion === TreeExpansion.InlinedCode ||
          flags.expansion === TreeExpansion.InlinedCodeWithSourcePositions) {
        // If we are supposed to expand inlining, do it here. Note that it only
        // makes sense for optimized functions.
        const codeId = stack[this.stackDepth];
        if (codeId >= 0) {
          const code = data.code[codeId];
          if (code.type === "JS" && code.kind === "Opt") {
            this.inliningDepth++;
            let maxInliningDepth = getInliningDepthFromCodeOffset(
                stack[this.stackDepth + 1], code.source);
            if (this.inliningDepth <= maxInliningDepth) return;
          }
        }
      }

      this.stackDepth -= 2;
      this.inliningDepth = 0;
      if (this.stackDepth < 0) {
        this.invalidate();
      }
    }
  }

  private invalidate() {
    this.stackDepth = FramePosition.invalidDepth;
    this.inliningDepth = 0;
  }

  valid() : boolean {
    return this.stackDepth !== FramePosition.invalidDepth;
  }
}

export class ExpandableTreeNode extends TreeNode {
  protected data : ProfileData;  // TODO: getter?
  protected parameters : TreeParameters;

  // Internal.
  frameList : FrameList;

  constructor(data : ProfileData, name : string, type : string,  parameters : TreeParameters) {
    super(name, type);
    this.data = data;

    this.parameters = parameters;
    this.frameList = new FrameList();
  }

  protected defaultChildrenFlags() : GetChildrenFlags {
    return {
      isBottomUp : this.parameters.isBottomUp,
      expansion : this.parameters.expansion
    };
  }

  getChildren(flags? : GetChildrenFlags) : TreeNodeChild[] {
    flags = flags || this.defaultChildrenFlags();
    let children = new CallTreeNodeChildren(this.data, this.parameters);
    let pathList = this.frameList.pathList;
    let isBottomUp = this.parameters.isBottomUp;

    let step = isBottomUp ? 2 : -2;

    for (let i = 0; i < pathList.length; i+= 3) {
      let firstStackIndex = pathList[i];
      let depth = pathList[i + 1];
      let count = pathList[i + 2];
      for (let j = 0; j < count; j++) {
        let stackIndex = firstStackIndex + j;
        let stack = this.data.ticks[stackIndex].s;

        // Get to the next frame that has not been filtered out.
        let pos = new FramePosition(depth);
        let sourcePosition : FunctionIdAndPosition = null;
        switch (flags.expansion) {
          case TreeExpansion.CodeObject:
            pos.advance(flags, stack, this.data);
            break;
          case TreeExpansion.InlinedCode:
          case TreeExpansion.InlinedCodeWithSourcePositions:
            sourcePosition =
                pos.advanceWithSourcePosition(flags, stack, this.data);
            break;
        }
        children.addOrUpdateChildNode(stackIndex, pos, flags, sourcePosition);
      }
    }

    return children.asArray();
  }
}

export class CallTreeNode extends ExpandableTreeNode {
  private codeId : number;

  constructor(data : ProfileData, codeId : number, parameters : TreeParameters) {
    let code = codeId >= 0 ? data.code[codeId] : undefined;
    super(data, code ? code.name : "UNKNOWN", resolveCodeKind(code), parameters);
    this.codeId = codeId;
    this.frameList = new FrameList();
  }
}

// Use cases:
//
// A. Bottom up
//   1. (tree?) with time%, tick#, code
//   2. filter code objects
//   3. top level categories
//   4. manual printing
//   4. manual inspection
//
// B. Top down
//   1. tree with time%, tick#, time-incl%, tick# incl, code
//   2. filter code objects
//   3. top level categories
//
// C. Functions
//   1. tree: [categories] - functions (SFIs) - butterflies (top-down, bottom-up).
//   2. filter code objects.
//   3. Function search.
//
// D. Opts/deopts/other events
//
// New features:
//
// E. For given time interval breakdown by category.
//
// F. Display call sites for chains.
//
// G. Display tick source positions.
//
// H. Display code position inside actual source code.
//
//
// Use case details:
//
// var prof = new Profile(JSON.parse(json));
//
// BOTTOM-UP
//
// A1.
//   var ticks = prof.getTicks().interval(1, 10);
//   var tree = ticks.createTree({ style : "bottom-up" });
//   tree.print();
//
// A2.
//   var tree = createTree(ticks, {
//     codeFilter : (c) => !c.isBytecodeHandler(),
//     style : "bottom-up",
//     categorize : true
//   });
//
// A3.
//   var tree = createTree(ticks, {
//     style : "bottom-up",
//     categorize : true
//   });
//
// A4.
//   var tree = createTree(ticks, {
//     style : "bottom-up",
//     categorize : true
//   });
//   tree.printChildren();
//
// A5.
//   var tree = createTree(ticks, {
//     style : "bottom-up",
//     categorize : true
//   });
//   var n = tree.childAt(3);
//   n.printChildren();
//   console.log(n.code.name);
//   console.log(n.tickCount);
//   console.log(n.ownTickCount)
//
// B.
//   var tree = createTree(ticks, {
//     style : "top-down",
//     categorize : true
//   });
//   ...
//
// C.
//   var tree = createTree(ticks, { style : "function" };
//   var tree1 = createTreeForFunction, { style : "bottom-up" }  // butterfly.
//
// D. var prof.getOptimizationStats();
//
// E. var stats = categoryStats(ticks);
//    stats.print();
//
// F.
//   var tree = createTree(ticks, {
//     style : "bottom-up",
//     categorize : true
//   });
//   var n = tree.childAt(3);
//   var t = n.getOwnTicks();


// Simpl example:
// const prof = require(".")
// const fs = require("fs")
// fs.readFile("s.json", (e, f) => {
//   const json = JSON.parse(f)
//   const p = new prof.Profile(json)
//   let tree = p.createTree(
//     { style : prof.TreeStyle.CategorizedBottomUp })
//   tree.print();
// });
