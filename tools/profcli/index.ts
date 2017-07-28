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
  positions : string;
  inlined : string;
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
  tm : number;   // Timestamp.
  vm : number;   // VM state.
  s : number[];  // Stack trace, sequence of pairs <code-id>, <offset>.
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

interface TreeParameters {
  filter : (number, ProfileData) => boolean;
}

export class Ticks {
  private tickList : number[];
  data : ProfileData;

  constructor(tickList : number[], data : ProfileData) {
    this.tickList = tickList;
    this.data = data;
  }

  createTree(params? : TreeParameters) : CallTreeNode {
    return null;
  }
}

class DelayedExpansion {
  frameList : number[];
  ascending : boolean;
}

export interface PrintTreeParameters {
}

export class CallTreeNode {
  name : string;  // TODO: getter?
  ownTickCount : number;
  tickCount : number;
  type : string;  // TODO: getter?

  private children : CallTreeNode[];
  private codeId : number;
  private allTicks : Ticks;
  private data : ProfileData;  // TODO: getter?
  private parameters : TreeParameters;
  private expansion? : DelayedExpansion;

  constructor(ticks : Ticks, codeId : number, parameters : TreeParameters) {
    this.data = ticks.data;
    this.codeId = codeId;
    let code = codeId >= 0 ? this.data.code[codeId] : undefined;
    this.name = code ? code.name : "UNKNOWN";
    this.type = resolveCodeKind(code);

    this.children = [];
    this.allTicks = ticks;
    this.parameters = parameters;
  }

  childAt(i : number) : CallTreeNode {
    this.ensureChildren();
    return this.children[i];
  }

  childrenLength() : number {
    this.ensureChildren();
    return this.children.length;
  }

  print(p : PrintTreeParameters) {
    console.log("TODO");
  }

  printChildren(p : PrintTreeParameters) {
    console.log("TODO");
  }

  private ensureChildren() {
    if (this.children != null) return;

    let { frameList, ascending } = this.expansion;

    let step = ascending ? 2 : -2;

    for (let i = 0; i < frameList.length; i+= 3) {
      let firstStackIndex = frameList[i];
      let depth = frameList[i + 1];
      let count = frameList[i + 2];
      for (let j = 0; j < count; j++) {
        let stackIndex = firstStackIndex + j;
        let stack = this.data.ticks[stackIndex].s;

        // Get to the next frame that has not been filtered out.
        let stackPos = findNextFrame(stack, depth + step, step);
        addOrUpdateChildNode(stackIndex, stackPos, ascending);
      }
    }
  }

  private findNextFrame(
      stack : number[], stackPos : number, step : number) : number {
    let codeId = -1;
    let code = null;
    while (stackPos >= 0 && stackPos < stack.length) {
      codeId = stack[stackPos];
      code = codeId >= 0 ? this.data.code[codeId] : undefined;

      if (this.parameters.filter) {
        let type = code ? code.type : undefined;
        let kind = code ? code.kind : undefined;
        if (this.parameters.filter(type, kind)) return stackPos;
      }
      stackPos += step;
    }
    return -1;
  }

  private childIdFromCode(codeId : number, code : CodeData) : number {
    // For JavaScript function, pretend there is one instance of optimized
    // function and one instance of unoptimized function per SFI.
    // Otherwise, just compute the id from code id.
    let type = resolveCodeKind(code);
    if (type === "JSOPT") {
      return code.func * 4 + 1;
    } else if (type === "JSUNOPT") {
      return code.func * 4 + 2;
    } else {
      return codeId * 4;
    }
  }

  private addOrUpdateChildNode(
      stackIndex : number, stackPos : number, ascending : boolean) {
    let stack = this.data.ticks[stackIndex].s;
    let codeId = stack[stackPos];
    let code = codeId >= 0 ? this.data.code[codeId] : undefined;
    if (stackPos === -1) {
      // We reached the end without finding the next step.
      // If we are doing top-down call tree, update own ticks.
      if (!ascending) {
        this.ownTickCount++;
      }
    } else {
      console.assert(stackPos >= 0 && stackPos < stack.length);
      // We found a child node.
      let childId = childIdFromCode(codeId, code);
      let child = this.children[childId];
      if (!child) {
        child = new CallTreeNode(this.allTicks, codeId, this.parameters);
        this.children[childId] = child;
      }
      child.tickCount++;
      addFrameToFrameList(child.expansion.frameList, stackIndex, stackPos);
    }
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
