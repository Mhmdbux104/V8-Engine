// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import { Phase, PhaseType } from "../phase";
import { NodeLabel } from "../../node-label";
import { BytecodeOrigin, NodeOrigin } from "../../origin";
import { BytecodePosition, SourcePosition } from "../../position";
import { GraphNode } from "./graph-node";
import { GraphEdge } from "./graph-edge";

export class GraphPhase extends Phase {
  highestNodeId: number;
  data: GraphData;
  stateType: GraphStateType;
  nodeIdToNodeMap: Array<GraphNode>;
  originIdToNodesMap: Map<string, Array<GraphNode>>;
  rendered: boolean;
  transform: { x: number, y: number, scale: number };

  constructor(name: string, highestNodeId: number, dataJson, nodeMap?: Array<GraphNode>) {
    super(name, PhaseType.Graph);
    this.highestNodeId = highestNodeId;
    this.data = new GraphData();
    this.stateType = GraphStateType.NeedToFullRebuild;
    this.nodeIdToNodeMap = new Array<GraphNode>();
    this.originIdToNodesMap = new Map<string, Array<GraphNode>>();
    this.rendered = false;
    this.parseDataFromJSON(dataJson, nodeMap);
  }

  private parseDataFromJSON(dataJson, nodeMap: Array<GraphNode>): void {
    this.data = new GraphData();
    this.parseNodesFromJSON(dataJson.nodes, nodeMap);
    this.parseEdgesFromJSON(dataJson.edges);
  }

  private parseNodesFromJSON(nodesJSON, nodeMap: Array<GraphNode>): void {
    for (const node of nodesJSON) {
      let sourcePosition: SourcePosition = null;
      const sourcePositionJson = node.sourcePosition;
      if (sourcePositionJson) {
        const scriptOffset = sourcePositionJson.scriptOffset;
        const inliningId = sourcePositionJson.inliningId;
        sourcePosition = new SourcePosition(scriptOffset, inliningId);
      }

      let origin: NodeOrigin | BytecodeOrigin = null;
      let bytecodePosition: BytecodePosition = null;
      const originJson = node.origin;
      if (originJson) {
        const nodeId = originJson.nodeId;
        if (nodeId) {
          origin = new NodeOrigin(nodeId, nodeMap[nodeId], originJson.phase, originJson.reducer);
          bytecodePosition = nodeMap[nodeId]?.nodeLabel.bytecodePosition;
        } else {
          origin = new BytecodeOrigin(originJson.bytecodePosition, originJson.phase,
            originJson.reducer);
          bytecodePosition = new BytecodePosition(originJson.bytecodePosition,
            sourcePosition?.inliningId);
        }
      }

      const label = new NodeLabel(node.id, node.label, node.title, node.live, node.properties,
        sourcePosition, bytecodePosition, origin, node.opcode, node.control, node.opinfo,
        node.type);

      const newNode = new GraphNode(label);
      this.data.nodes.push(newNode);
      this.nodeIdToNodeMap[newNode.identifier()] = newNode;

      const previous = nodeMap[newNode.id];
      if (!newNode.equals(previous)) {
        if (previous) newNode.nodeLabel.setInplaceUpdatePhase(this.name);
        nodeMap[newNode.id] = newNode;
      }

      if (origin && origin instanceof NodeOrigin) {
        const identifier = origin.identifier();
        if (!this.originIdToNodesMap.has(identifier)) {
          this.originIdToNodesMap.set(identifier, new Array<GraphNode>());
        }
        this.originIdToNodesMap.get(identifier).push(newNode);
      }
    }
  }

  private parseEdgesFromJSON(edgesJSON): void {
    for (const edge of edgesJSON) {
      const target = this.nodeIdToNodeMap[edge.target];
      const source = this.nodeIdToNodeMap[edge.source];
      const newEdge = new GraphEdge(target, edge.index, source, edge.type);
      this.data.edges.push(newEdge);
      target.inputs.push(newEdge);
      source.outputs.push(newEdge);
      if (edge.type === "control") {
        source.cfg = true;
      }
    }
  }
}

export class GraphData {
  nodes: Array<GraphNode>;
  edges: Array<GraphEdge>;

  constructor() {
    this.nodes = new Array<GraphNode>();
    this.edges = new Array<GraphEdge>();
  }
}

export enum GraphStateType {
  NeedToFullRebuild,
  Cached
}
