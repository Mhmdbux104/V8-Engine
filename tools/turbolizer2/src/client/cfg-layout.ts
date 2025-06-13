import { Graph } from "./graph";
import { HitResult, IGraphLayout } from "./i-graph-layout";

export class CfgLayout implements IGraphLayout {
  private graph: Graph | undefined;
  private readonly noHit = new HitResult(false);

  constructor(graph?: Graph) {
    this.graph = graph;
  }

  hitTest(positionX: number, positionY: number): HitResult {
    if(this.graph === undefined) return this.noHit;
    // TODO:
    return this.noHit;
  }
}