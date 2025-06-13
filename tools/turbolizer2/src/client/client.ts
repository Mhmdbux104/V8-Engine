import { exampleText } from './turbo-f1-0';
import { Block, BlockType, Graph, Opcode, Operation, Representation } from './graph';
import { parseGraphFromJson } from './parse-graph';
import { Rect } from '../rect';
import { GraphRenderer } from './graph-renderer';

export let ENABLE_VIEWPORT_CULLING: boolean = true;
export let ENABLE_BLOCK_CACHING: boolean = false;

const MOUSE_MAIN_BUTTON: number = 0;
const MOUSE_WHEEL_STEP: number = 120;

class Turbolizer {
  private canvas: HTMLCanvasElement;
  private context: CanvasRenderingContext2D;
  private renderer = new GraphRenderer();
  private viewport: Rect;

  private graph: Graph | undefined;

  private dirty: boolean = true;
  private isDragging: boolean = false;
  private dragX: number = 0;
  private dragY: number = 0;
  private offsetX: number = 0;
  private offsetY: number = 0;
  private scale: number = 1;

  private framesInLastSecond = 0;
  private lastTimestamp = 0;
  private maxRender = 0;
  private fps = 0;

  private pointerX = 0;
  private pointerY = 0;

  constructor(canvas: HTMLCanvasElement) {
    this.canvas = canvas;
    this.context = this.canvas.getContext("2d")!;
    this.viewport = new Rect(0, 0, canvas.width, canvas.height);

    // Install event handlers.
    canvas.addEventListener('mousedown', this.onMouseDown.bind(this));
    canvas.addEventListener('mouseup', this.onMouseUp.bind(this));
    canvas.addEventListener('mousemove', this.onMouseMove.bind(this));
    canvas.addEventListener('mouseleave', this.onMouseLeave.bind(this));
    canvas.addEventListener('wheel', this.onWheel.bind(this));
    window.addEventListener('keypress', this.onKeyPress.bind(this));
  }

  setGraph(graph: Graph | undefined) {
    this.graph = graph;
    if(this.graph) {
      this.graph.layout(this.renderer);
      this.dirty = true;

      this.update(this.lastTimestamp);
    }
  }

  onMouseDown(e: MouseEvent) {
    if(e.button === MOUSE_MAIN_BUTTON) {
      this.isDragging = true;
      this.dragX = e.clientX;
      this.dragY = e.clientY;
    }
  }

  onMouseUp(e: MouseEvent) {
    if(e.button === MOUSE_MAIN_BUTTON) {
      this.isDragging = false;
    }
  }

  onMouseMove(e: MouseEvent) {
    const mouseX = e.offsetX;
    const mouseY = e.offsetY;

    // Handle dragging.
    if(this.isDragging) {
      const diffX = this.dragX - mouseX;
      const diffY = this.dragY - mouseY;
      this.offsetX += (diffX / this.scale);
      this.offsetY += (diffY / this.scale);
      this.dragX = mouseX;
      this.dragY = mouseY;
      this.dirty = true;
      return;
    }

    // Handle hovering.
    const inverseScale = 1.0 / this.scale;
    this.pointerX = (mouseX * inverseScale) + this.offsetX;
    this.pointerY = (mouseY * inverseScale) + this.offsetY;
    this.dirty = true;
  }

  onMouseLeave(e: MouseEvent) {
    this.isDragging = false;
  }

  onWheel(e: WheelEvent) {
    if(this.isDragging) return;
    let globalMouseX = (e.clientX / this.scale) + this.offsetX;
    let globalMouseY = (e.clientY / this.scale) + this.offsetY;
    // console.log(`offsetX = ${offsetX}, scale = ${scale}, e.clientX = ${e.clientX}, globalMouseX = ${globalMouseX}`);
    const steps = (e.deltaY / MOUSE_WHEEL_STEP) / 10;
    this.scale = Math.max(0.1, Math.min(this.scale - steps, 10));
    this.offsetX = globalMouseX - (e.clientX / this.scale);
    this.offsetY = globalMouseY - (e.clientY / this.scale);
    // console.log(`offsetX = ${offsetX}, scale = ${scale}, e.clientX = ${e.clientX}, globalMouseX = ${globalMouseX}`);
    this.dirty = true;
  }

  onKeyPress(e: KeyboardEvent) {
    if(e.key === ' ') {
      this.scale = 1.0;
      this.offsetX = 0;
      this.offsetY = 0;
      this.dirty = true;
    }
  }

  update(timestamp: DOMHighResTimeStamp) {
    // Stop running as long as there is no graph.
    if(this.graph === undefined) return;

    ++this.framesInLastSecond;
    const elapsed = timestamp - this.lastTimestamp;
    let newFps = this.fps;
    if(elapsed >= 1000) {
      newFps = this.framesInLastSecond / (elapsed / 1000);
      this.lastTimestamp = timestamp;
      this.framesInLastSecond = 0;
      this.maxRender = 0;
    }
    if(this.dirty) {
      const startTime = Date.now();
      // TODO: Cache viewport.
      this.viewport = new Rect(
        this.offsetX,
        this.offsetY,
        this.offsetX + this.canvas.width / this.scale,
        this.offsetY + this.canvas.height / this.scale);
      this.render(timestamp, this.viewport);
      const endTime = Date.now();
      this.maxRender = Math.max(this.maxRender, endTime - startTime);
    }
    if(this.fps !== newFps || this.dirty) {
      this.fps = newFps;
      this.context.clearRect(0, 0, 100, 20);
      this.context.textBaseline = "top";
      this.context.strokeText(`FPS: ${this.fps.toFixed(1)} (max ${this.maxRender.toFixed(0)}ms)`, 0, 0);
    }
    this.dirty = false;

    requestAnimationFrame(this.update.bind(this));
  }

  render(timestamp: DOMHighResTimeStamp, viewport: Rect) {
    if(this.graph === undefined) return;

    this.context.save();
    this.context.clearRect(0, 0, this.canvas.width, this.canvas.height);
    this.context.scale(this.scale, this.scale);
    this.context.translate(-this.offsetX, -this.offsetY);
    this.renderer.draw(this.context, viewport, this.graph);

    this.context.strokeRect(viewport.left + 5, viewport.top + 5, viewport.width() - 10, viewport.height() - 10);

    this.context.fillStyle = "green";
    this.context.fillRect(this.pointerX - 10, this.pointerY - 10, 20, 20);

    this.context.restore();
  }
}

let theTurbolizer: Turbolizer | undefined;

window.onload = function() {
  const canvas = document.getElementById("main-canvas") as HTMLCanvasElement;
  canvas.width = 1600;
  canvas.height = 1200;

  const viewportCullingCheckbox = document.getElementById("viewport-culling") as HTMLInputElement;
  viewportCullingCheckbox.checked = ENABLE_VIEWPORT_CULLING;
  viewportCullingCheckbox!.addEventListener('change', (e) => {
    ENABLE_VIEWPORT_CULLING = viewportCullingCheckbox.checked;
  });

  const blockCachingCheckbox = document.getElementById("block-caching") as HTMLInputElement;
  blockCachingCheckbox.checked = ENABLE_BLOCK_CACHING;
  blockCachingCheckbox!.addEventListener('change', (e) => {
    ENABLE_BLOCK_CACHING = blockCachingCheckbox.checked;
  });

  // =============== SWITCH GRAPH ==================
  const json = JSON.parse(exampleText);
  console.log(json);
  const g = parseGraphFromJson(json, "V8.TFTurboshaftSpecialRPOScheduling")!;
  // ===============================================

  theTurbolizer = new Turbolizer(canvas);
  theTurbolizer.setGraph(g);
  theTurbolizer.update(0);
}

