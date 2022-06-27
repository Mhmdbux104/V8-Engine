// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

import * as d3 from "d3";
import { MovableView } from "./movable-view";
import { ClearableHandler, NodeSelectionHandler } from "../selection/selection-handler";
import { TurboshaftGraphPhase } from "../phases/turboshaft-graph-phase/turboshaft-graph-phase";
import { SelectionBroker } from "../selection/selection-broker";
import { SelectionMap } from "../selection/selection";
import { TurboshaftGraphBlock, TurboshaftGraphBlockType } from "../phases/turboshaft-graph-phase/turboshaft-graph-block";
import { TurboshaftGraphNode } from "../phases/turboshaft-graph-phase/turboshaft-graph-node";
import { TurboshaftGraphEdge } from "../phases/turboshaft-graph-phase/turboshaft-graph-edge";
import { TurboshaftGraph } from "../turboshaft-graph";
import { TurboshaftGraphLayout } from "../turboshaft-graph-layout";
import { GraphStateType } from "../phases/graph-phase/graph-phase";
import * as C from "../common/constants";
import { OutputVisibilityType } from "../node";
import { partial } from "../common/util";

export class TurboshaftGraphView extends MovableView<TurboshaftGraph> {
  graphLayout: TurboshaftGraphLayout;
  visibleBlocks: d3.Selection<any, TurboshaftGraphBlock, any, any>;
  visibleNodes: d3.Selection<any, TurboshaftGraphNode, any, any>;
  visibleEdges: d3.Selection<any, TurboshaftGraphEdge<TurboshaftGraphBlock>, any, any>;
  visibleBubbles: d3.Selection<any, any, any, any>;
  blockDrag: d3.DragBehavior<any, TurboshaftGraphBlock, TurboshaftGraphBlock>;

  constructor(idOrContainer: string | HTMLElement, broker: SelectionBroker,
              showPhaseByName: (name: string) => void, toolbox: HTMLElement) {
    super(idOrContainer, broker, showPhaseByName, toolbox);

    this.state.selection = new SelectionMap((b: TurboshaftGraphBlock) => b.identifier());

    this.visibleBlocks = this.graphElement.append("g");
    this.visibleEdges = this.graphElement.append("g");
    this.visibleNodes = this.graphElement.append("g");

    this.blockDrag = d3.drag<any, TurboshaftGraphBlock, TurboshaftGraphBlock>()
      .on("drag",  (block: TurboshaftGraphBlock) => {
        block.x += d3.event.dx;
        block.y += d3.event.dy;
        this.updateGraphVisibility();
      });
  }

  public initializeContent(data: TurboshaftGraphPhase, rememberedSelection: Map<string, any>):
    void {
    this.show();
    this.addImgInput("layout", "layout graph",
      partial(this.layoutAction, this));
    this.addImgInput("show-all", "show all nodes",
      partial(this.showAllBlocksAction, this));
    this.addToggleImgInput("toggle-properties", "toggle propetries",
      this.state.showProperties, partial(this.togglePropertiesAction, this));
    this.addToggleImgInput("toggle-cache-layout", "toggle saving graph layout",
      this.state.cacheLayout, partial(this.toggleLayoutCachingAction, this));

    this.phaseName = data.name;
    this.createGraph(data, rememberedSelection);

    this.viewWholeGraph();
    if (this.state.cacheLayout && data.transform) {
      this.svg.call(this.panZoom.transform, d3.zoomIdentity
        .translate(data.transform.x, data.transform.y)
        .scale(data.transform.scale));
    }
  }

  public updateGraphVisibility(): void {
    const view = this;
    const graph = this.graph;
    const state = this.state;
    if (!graph) return;

    // select existing blocks
    const filteredBlocks = [...graph.blocks(b => this.graph.isRendered() && b.visible)];
    const allBlocks = view.visibleBlocks
      .selectAll<SVGGElement, TurboshaftGraphBlock>(".turboshaft-block");
    const selBlocks = allBlocks.data(filteredBlocks, b => b.toString());

    // remove old blocks
    selBlocks.exit().remove();

    // add new blocks
    const newBlocks = selBlocks
      .enter()
      .append("g")
      .classed("turboshaft-block", true)
      .classed("block", b => b.type == TurboshaftGraphBlockType.Block)
      .classed("merge", b => b.type == TurboshaftGraphBlockType.Merge)
      .classed("loop", b => b.type == TurboshaftGraphBlockType.Loop)
      .on("mouseenter", b => {
        console.log("block mouseenter", b);
      })
      .on("mouseleave", b => {
        console.log("block mouseleave", b);
      })
      .on("click", b => {
        console.log("block click", b);
      })
      .call(view.blockDrag);

    newBlocks
      .append("rect")
      .attr("width", b => b.getWidth())
      .attr("height", b => b.getHeight(state.showProperties));

    newBlocks.each(function (block: TurboshaftGraphBlock) {
      d3.select(this)
        .append("text")
        .classed("block-label", true)
        .attr("text-anchor", "right")
        .append("tspan")
        .text(block.displayLabel);
      view.appendInputAndOutputBubbles(d3.select(this), block);
      view.appendNodes(d3.select(this), block);
    });

    const newAndOldBlocks = newBlocks.merge(selBlocks);
    newAndOldBlocks
      .classed("selected",  block => state.selection.isSelected(block))
      .attr("transform", block => "translate(" + block.x + "," + block.y + ")")
      .select("rect")
      .attr("height", block =>  block.getHeight(view.state.showProperties));
  }

  public svgKeyDown(): void {
  }

  public searchInputAction(searchInput: HTMLInputElement, e: Event, onlyVisible: boolean): void {
  }

  public initializeSelectionHandler(): NodeSelectionHandler & ClearableHandler {
    return {
      clear: function () { },
      select: function () { },
      brokeredNodeSelect: function () { },
      brokeredClear: function () { }
    };
  }

  private appendInputAndOutputBubbles(
    svg: d3.Selection<SVGGElement, TurboshaftGraphBlock, any, any>,
    block: TurboshaftGraphBlock): void {
    const view = this;
    for (let i = 0; i < block.inputs.length; i++) {
      const x = block.getInputX(i);
      const y = -C.DEFAULT_NODE_BUBBLE_RADIUS;
      svg.append("circle")
        .classed("filledBubbleStyle", block.inputs[i].isVisible())
        .classed("bubbleStyle", !block.inputs[i].isVisible())
        .attr("id", `ib,${block.inputs[i].source.id}`)
        .attr("r", C.DEFAULT_NODE_BUBBLE_RADIUS)
        .attr("transform", `translate(${x},${y})`);
    }
    if (block.outputs.length > 0) {
      const x = block.getOutputX();
      const y = block.getHeight(view.state.showProperties) + C.DEFAULT_NODE_BUBBLE_RADIUS;
      svg.append("circle")
        .classed("filledBubbleStyle", block.areAnyOutputsVisible()
          == OutputVisibilityType.AllNodesVisible)
        .classed("halFilledBubbleStyle", block.areAnyOutputsVisible()
          == OutputVisibilityType.SomeNodesVisible)
        .classed("bubbleStyle",  block.areAnyOutputsVisible()
          == OutputVisibilityType.NoVisibleNodes)
        .attr("id", `ob,${block.id}`)
        .attr("r", C.DEFAULT_NODE_BUBBLE_RADIUS)
        .attr("transform", `translate(${x},${y})`);
    }
  }

  private appendNodes(svg: d3.Selection<SVGGElement, TurboshaftGraphBlock, any, any>,
                      block: TurboshaftGraphBlock): void {
    const state = this.state;
    const filteredNodes = [...block.nodes.filter(node => this.graph.isRendered() && node.visible)];
    const allNodes = svg.selectAll<SVGGElement, TurboshaftGraphNode>(".turboshaft-inline-node");
    const selNodes = allNodes.data(filteredNodes, n => n.toString());

    // remove old nodes
    selNodes.exit().remove();

    // add new nodes
    const newNodes = selNodes.enter().append("g");
    newNodes.classed("turboshaft-inline-node", true)
      .on("mouseenter", n => {
        console.log("node mouseenter", n);
      })
      .on("mouseleave", n => {
        console.log("node mouseleave", n);
      })
      .on("click", n => {
        console.log("node click", n);
      });

    let nodeY = block.labelBox.height;
    const blockWidth = block.getWidth();
    newNodes.each(function (node: TurboshaftGraphNode) {
      const nodeSvg = d3.select(this);
      nodeSvg
        .append("text")
        .classed("inline-node-label", true)
        .attr("text-anchor", "right")
        .attr("dy", nodeY)
        .append("tspan")
        .text(`${node.getInlineLabel()} ${node.getPropertiesTypeAbbreviation()}`);
      nodeY += node.labelBox.height;
      if (state.showProperties && node.properties) {
        nodeSvg.append("text")
          .classed("inline-node-properties", true)
          .attr("text-anchor", "right")
          .attr("dy", nodeY)
          .append("tspan")
          .text(node.getReadableProperties(blockWidth))
          .append("title")
          .text(node.properties);
        nodeY += node.labelBox.height;
      }
    });

    const newAndOldNodes = newNodes.merge(selNodes);

    newAndOldNodes.select<SVGTextElement>(".inline-node-properties").each(function () {
      this.setAttribute("visibility", state.showProperties ? "visible" : "hidden");
    });

    newAndOldNodes
      .classed("selected", node => state.selection.isSelected(node))
      .select("rect")
      .attr("height", node => node.getHeight(state.showProperties));
  }

  private createGraph(data: TurboshaftGraphPhase, selection) {
    this.graph = new TurboshaftGraph(data);
    this.graphLayout = new TurboshaftGraphLayout(this.graph);

    if (!this.state.cacheLayout ||
      this.graph.graphPhase.stateType == GraphStateType.NeedToFullRebuild) {
      this.updateGraphStateType(GraphStateType.NeedToFullRebuild);
      this.showAllBlocksAction(this);
    } else {
      this.showVisible();
    }

    this.layoutGraph();
    this.updateGraphVisibility();
  }

  private layoutGraph(): void {
    const layoutMessage = this.graph.graphPhase.stateType == GraphStateType.Cached
      ? "Layout graph from cache"
      : "Layout graph";

    console.time(layoutMessage);
    this.graphLayout.rebuild(this.state.showProperties);
    const extent = this.graph.redetermineGraphBoundingBox(this.state.showProperties);
    this.panZoom.translateExtent(extent);
    this.minScale(this.graph.width, this.graph.height);
    console.timeEnd(layoutMessage);
  }

  // Actions (handlers of toolbox menu and hotkeys events)
  private layoutAction(view: TurboshaftGraphView): void {
    view.updateGraphStateType(GraphStateType.NeedToFullRebuild);
    view.layoutGraph();
    view.updateGraphVisibility();
    view.viewWholeGraph();
    view.focusOnSvg();
  }

  private showAllBlocksAction(view: TurboshaftGraphView): void {
    for (const node of view.graph.blocks()) {
      node.visible = true;
    }
    for (const edge of view.graph.blocksEdges()) {
      edge.visible = true;
    }
    view.showVisible();
  }

  private togglePropertiesAction(view: TurboshaftGraphView): void {
    view.state.showProperties = !view.state.showProperties;
    const element = document.getElementById("toggle-properties");
    element.classList.toggle("button-input-toggled", view.state.showProperties);
    view.updateGraphVisibility();
    view.focusOnSvg();
  }

  private toggleLayoutCachingAction(view: TurboshaftGraphView): void {
    view.state.cacheLayout = !view.state.cacheLayout;
    const element = document.getElementById("toggle-cache-layout");
    element.classList.toggle("button-input-toggled", view.state.cacheLayout);
  }
}
