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

interface ProfileData {
  code : CodeData[];
  functions : FunctionData[];
  ticks : TickData[];
  scripts? : string[];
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

// Main class encapsulating the profile data.
export class Profile {
  private data : ProfileData;

  constructor(json : any) {
    this.data = json;
  }

  getTicks() : Ticks {
    let numTicks = this.data.ticks.length;
    return new Ticks(Array.from({length : numTicks}, (v, i) => i), this.data);
  }
}

enum TreeStyle {
  BottomUp,
  TopDown,
  CategorizedBottomUp
}

enum TreeExpansion {
  CodeObject,
  InlinedCode,
  InlinedCodeWithSourcePositions
}

class TreeParameters {
  filter : (codeId : number, data : ProfileData) => boolean;
  style : TreeStyle;
  ascending : boolean;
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

function expandSourceData(source : SourceData) {
  // Expand source positions to arrays.
  if (typeof source.positions === "string") {

  }
  if (typeof source.inlined === "string") {

  }
}

export class Ticks {
  private tickList : number[];
  data : ProfileData;

  constructor(tickList : number[], data : ProfileData) {
    this.tickList = tickList;
    this.data = data;
  }

  createTree(params? : TreeParameters) : TreeNode {
    if (!params) {
      params = {
        filter : null,
        style : TreeStyle.CategorizedBottomUp,
        ascending : true,
        expansion : TreeExpansion.CodeObject
      }
    }
    if (params.style === TreeStyle.BottomUp ||
        params.style === TreeStyle.TopDown) {
      params = Object.assign(
          { ascending : (params.style === TreeStyle.BottomUp)}, params);
      return this.createPlainTree(params);
    } else if (params.style === TreeStyle.CategorizedBottomUp) {
      params = Object.assign({ ascending : true }, params);
      return this.createCategorizedBottomUpTree(params);
    }
    throw "Not implemented - unknown style";
  }

  private createPlainTree(parameters : TreeParameters) : TreeNode {
    let tree = new ExpandableTreeNode(this, "root", "ROOT", parameters);

    for (let i of this.tickList) {
      let stack = this.data.ticks[i].s;
      let depth = parameters.ascending ? 0 : stack.length - 2;
      tree.frameList.addFrameToFrameList(i, depth);
      tree.tickCount++;
    }

    return tree;
  }

  private createCategorizedBottomUpTree(parameters : TreeParameters) : TreeNode {
    let tree = new FixedTreeNode("root", "ROOT");

    let categories = new Map<string, ExpandableTreeNode>();
    function addCategory(name : string, types : string[]) {
      let node = new ExpandableTreeNode(this, name, "CAT", parameters);
      for (let i = 0; i < types.length; i++) {
        categories.set(types[i], node);
      }
      tree.addChild(node);
    }

    for (let i of this.tickList) {
      let stack = this.data.ticks[i].s;
      let vmState = this.data.ticks[i].vm;
      if (stack.length === 0) continue;

      // Get the category from the top-most frame.
      let codeId = stack[0];
      let code = codeId >= 0 ? this.data.code[codeId] : undefined;
      let kind = resolveCodeKindAndVmState(code, vmState);
      let node = categories.get(kind);

      node.frameList.addFrameToFrameList(i, 0);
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

export interface PrintTreeParameters {
}

class GetChildrenFlags {
  ascending : boolean;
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

  getChildren(flags? : GetChildrenFlags) : TreeNodeChild[] {
    return [];
  }
}

class FunctionId {
  functionId : number;
  optimized : boolean;
}

class CodeId {
  id : number;
}

class FunctionIdAndPosition extends FunctionId {
  position : number;
}

class TreeNodeChild {
  node? : TreeNode;
  edge? : FunctionId | CodeId | FunctionIdAndPosition;
  tickCount : number;
}

export class FixedTreeNode extends TreeNode {
  children : TreeNodeChild[];

  constructor(name : string, type : string) {
    super(name, type);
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
  private allTicks : Ticks;
  private get data() { return this.allTicks.data; }
  private children : Map<string, TreeNodeChild> = new Map();

  constructor(allTicks : Ticks, parameters : TreeParameters) {
    this.allTicks = allTicks;
    this.parameters = parameters;
  }

  asArray() : TreeNodeChild[] {
    return Array.from(this.children.values());
  }

  private childIdFromCode(codeId : number, code : CodeData) : string {
    // For JavaScript function, pretend there is one instance of optimized
    // function and one instance of unoptimized function per SFI.
    // Otherwise, just compute the id from code id.
    let type = resolveCodeKind(code);
    if (type === "JSOPT") {
      return "*" + code.func;
    } else if (type === "JSUNOPT") {
      return "~" + code.func;
    } else {
      return "!" + codeId;
    }
  }

  private findNextFrame(
      stack : number[], pos : FramePosition, flags : GetChildrenFlags) {
    let codeId = -1;
    let code = null;
    while (pos.valid()) {
      codeId = stack[pos.stackDepth];
      code = codeId >= 0 ? this.data.code[codeId] : undefined;

      if (this.parameters.filter) {
        let type = code ? code.type : undefined;
        let kind = code ? code.kind : undefined;
        if (this.parameters.filter(codeId, this.data)) return;
      }
      pos.advance(flags, stack, this.data);
    }
  }

  // Internal.
  addOrUpdateChildNode(stackIndex : number, pos : FramePosition, flags : GetChildrenFlags) {
    let stack = this.data.ticks[stackIndex].s;

    // Get to the next frame that has not been filtered out.
    this.findNextFrame(stack, pos, flags);

    if (!pos.valid()) {
      // We reached the end without finding the next step.
      // If we are doing top-down call tree, update own ticks.
      if (!flags.ascending) {
        let child = this.children.get("OWN") as TreeNodeChild;
        if (!child) {
          child = { tickCount : 0 };
          this.children.set("OWN", child);
        }
        child.tickCount++;
      }
    } else {
      let codeId = stack[pos.stackDepth];
      let code = codeId >= 0 ? this.data.code[codeId] : undefined;

      console.assert(pos.stackDepth >= 0 && pos.stackDepth < stack.length);
      // We found a child node.
      let childId = this.childIdFromCode(codeId, code);
      let child = this.children.get(childId) as TreeNodeChild;
      let childNode = child.node as CallTreeNode;
      if (!child) {
        childNode = new CallTreeNode(this.allTicks, codeId, this.parameters);
        this.children.set(childId, { node : childNode, tickCount : 1 });
      }
      childNode.tickCount++;
      childNode.frameList.addFrameToFrameList(stackIndex, pos.encode());
    }
  }
}

class FramePosition {
  stackDepth : number;
  inliningDepth : number;

  constructor(encodedDepth : number) {
    this.stackDepth = encodedDepth;
    this.inliningDepth = 0;
  }

  advance(flags : GetChildrenFlags, stack : number[], data : ProfileData) {
    if (flags.ascending) {
      this.stackDepth += 2;
      this.inliningDepth = 0;
      if (this.stackDepth >= stack.length) {
        this.invalidate();
      }
    } else {
      this.stackDepth -= 2;
      this.inliningDepth = 0;
      if (this.stackDepth < 0) {
        this.invalidate();
      }
    }
  }

  private invalidate() {
    this.stackDepth = -1;
    this.inliningDepth = 0;
  }

  valid() : boolean {
    return this.stackDepth !== -1;
  }

  encode() : number {
    console.assert(this.stackDepth < 64);
    console.assert(this.stackDepth >= 0 || this.inliningDepth === 0);
    return this.stackDepth + 64 * this.inliningDepth;
  }
}

export class ExpandableTreeNode extends TreeNode {

  protected allTicks : Ticks;
  protected data : ProfileData;  // TODO: getter?
  protected parameters : TreeParameters;

  // Internal.
  frameList : FrameList;

  constructor(ticks : Ticks, name : string, type : string,  parameters : TreeParameters) {
    super(name, type);
    this.data = ticks.data;

    this.allTicks = ticks;
    this.parameters = parameters;
    this.frameList = new FrameList();
  }

  print(p : PrintTreeParameters) {
    console.log("TODO");
  }

  private decodeDepth(depth : number, flags : GetChildrenFlags) {
  }

  getChildren(flags? : GetChildrenFlags) : TreeNodeChild[] {
    if (!flags) {
      flags = { ascending : this.parameters.ascending,
                expansion : this.parameters.expansion };
    }
    let children = new CallTreeNodeChildren(this.allTicks, this.parameters);
    let pathList = this.frameList.pathList;
    let ascending = this.parameters.ascending;

    let step = ascending ? 2 : -2;

    for (let i = 0; i < pathList.length; i+= 3) {
      let firstStackIndex = pathList[i];
      let depth = pathList[i + 1];
      let count = pathList[i + 2];
      for (let j = 0; j < count; j++) {
        let stackIndex = firstStackIndex + j;
        let stack = this.data.ticks[stackIndex].s;

        // Get to the next frame that has not been filtered out.
        let pos = new FramePosition(depth);
        pos.advance(flags, stack, this.data);
        children.addOrUpdateChildNode(stackIndex, pos, flags);
      }
    }

    return children.asArray();
  }
}

export class CallTreeNode extends ExpandableTreeNode {
  private codeId : number;

  constructor(ticks : Ticks, codeId : number, parameters : TreeParameters) {
    let code = codeId >= 0 ? ticks.data.code[codeId] : undefined;
    super(ticks, code ? code.name : "UNKNOWN", resolveCodeKind(code), parameters);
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
