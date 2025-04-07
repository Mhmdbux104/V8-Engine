import { io } from 'socket.io-client'

const socket = io()

socket.on('connect', () => {
  //document.body.innerText = 'connected : ' + socket.id
})

let ENABLE_VIEWPORT_CULLING: boolean = true;

class Rect {
  left: number;
  top: number;
  right: number;
  bottom: number;

  constructor(left: number, top: number, right: number, bottom: number) {
    this.left = left;
    this.top = top;
    this.right = right;
    this.bottom = bottom;
  }

  width(): number {
    return this.right - this.left;
  }

  height(): number {
    return this.bottom - this.top;
  }

  overlapsWith(x: number, y: number, w: number, h: number): boolean {
    const l = Math.max(this.left, x);
    const r = Math.min(this.right, x + w);
    if(l > r) return false;
    const t = Math.max(this.top, y);
    const b = Math.min(this.bottom, y + h);
    return t <= b;
  }
}

class Operation {
  text: string;

  constructor(text: string) {
    this.text = text;
  }

  draw(context: CanvasRenderingContext2D, x: number, y: number) {
    context.strokeText(this.text, x, y, 160);
  }
}

class Block {
  index: number;
  x: number;
  y: number;
  w: number = 160;
  h: number = 380;
  private _operations = new Array<Operation>();
  private _predecessors = new Array<Block>();
  private _successors = new Array<Block>();

  constructor(index: number, x: number, y: number) {
    this.index = index;
    this.x = x;
    this.y = y;
  }

  draw(context: CanvasRenderingContext2D) {
    context.fillStyle = "lightblue";
    context.fillRect(this.x, this.y, this.w, this.h);
    context.textBaseline = "top";
    for(let i = 0; i < this._operations.length; ++i) {
      // context.moveTo(this.x, this.y + i * 20);
      // context.lineTo(this.x + this.w, this.y + i * 20);
      this._operations[i].draw(context, this.x, this.y + i * 20);
    }
    for(const s of this._successors) {
      context.beginPath();
      context.moveTo(this.x + this.w / 2, this.y + this.h);
      context.lineTo(s.x + s.w / 2, s.y);
      context.stroke();
    }
  }

  addOperation(operation: Operation, recomputeLayout: boolean = true) {
    this._operations.push(operation);
    if(recomputeLayout) this.layout();
  }

  layout() {
    this.h = this._operations.length * 20;
  }

  static addEdge(from: Block, to: Block) {
    from._successors.push(to);
    to._predecessors.push(from);
  }
}

class Graph {
  blocks = new Array<Block>();

  constructor() {}

  draw(context: CanvasRenderingContext2D, viewport: Rect) {
    this.blocks.forEach((b) => {
      if(!ENABLE_VIEWPORT_CULLING || viewport.overlapsWith(b.x, b.y, b.w, b.h)) {
        b.draw(context);
      }
    });
  }
}

const BLOCK_COUNT = 8000;
const BLOCKS_PER_ROW = 16;
const OPERATION_MAX = 20;

function generateGraph(): Graph {
  const g = new Graph();
  let i = 0;
  let y = 50;
  let opIndex = 0;
  while(i < BLOCK_COUNT) {
    for(let j = 0; j < BLOCKS_PER_ROW; ++j, ++i) {
      const b = new Block(i, j * 200 + 50, y);
      if(i >= BLOCKS_PER_ROW) {
        const predCount = 1 + Math.floor(Math.min(Math.random() * 3, Math.random() * 3));
        const base = Math.max(0, i - BLOCKS_PER_ROW - BLOCKS_PER_ROW);
        for(let p = 0; p < predCount; ++p) {
          const predIndex = base + Math.floor(Math.random() * (i - base));
          const pred = g.blocks[predIndex];
          Block.addEdge(pred, b);
        }
      }

      const n = Math.floor(Math.random() * OPERATION_MAX);
      for(let k = 0; k < n; ++k) {
        const op = new Operation(`${opIndex}: v1 = v2 + v3`);
        b.addOperation(op);
        ++opIndex;
      }
      g.blocks.push(b);
    }
    y += 400;
  }
  return g;
}

const MOUSE_MAIN_BUTTON: number = 0;
const MOUSE_WHEEL_STEP: number = 120;

window.onload = function() {
  const canvas = document.getElementById("main-canvas") as HTMLCanvasElement;
  canvas.width = 1600;
  canvas.height = 1200;

  let dirty: boolean = true;
  let isDragging: boolean = false;
  let dragX: number = 0;
  let dragY: number = 0;

  let offsetX: number = 0;
  let offsetY: number = 0;
  let scale: number = 1;

  let viewport: Rect = new Rect(offsetX, offsetY, offsetX + canvas.width * scale,
    offsetY + canvas.height * scale);

  canvas.addEventListener('mousedown', (e) => {
    if(e.button === MOUSE_MAIN_BUTTON) {
      isDragging = true;
      dragX = e.clientX;
      dragY = e.clientY;
    }
  });
  canvas.addEventListener('mouseup', (e) => {
    if(e.button === MOUSE_MAIN_BUTTON) {
      isDragging = false;
    }
  });
  canvas.addEventListener('mousemove', (e) => {
    if(isDragging) {
      const diffX = dragX - e.clientX;
      const diffY = dragY - e.clientY;
      offsetX += (diffX * scale);
      offsetY += (diffY * scale);
      dragX = e.clientX;
      dragY = e.clientY;
      dirty = true;
    }
  });
  canvas.addEventListener('mouseleave', (e) => {
    isDragging = false;
  })
  canvas.addEventListener('wheel', (e) => {
    if(isDragging) return;
    offsetX /= scale;
    offsetY /= scale;
    const steps = (e.deltaY / MOUSE_WHEEL_STEP) / 10;
    scale = Math.max(0.1, Math.min(scale + steps, 10));
    offsetX *= scale;
    offsetY *= scale;
    dirty = true;
  });
  window.addEventListener('keypress', (e) => {
    if(e.key === ' ') {
      scale = 1.0;
      offsetX = 0;
      offsetY = 0;
      dirty = true;
    }
  });
  const viewportCullingCheckbox = document.getElementById("viewport-culling") as HTMLInputElement;
  viewportCullingCheckbox.checked = ENABLE_VIEWPORT_CULLING;
  viewportCullingCheckbox!.addEventListener('change', (e) => {
    ENABLE_VIEWPORT_CULLING = viewportCullingCheckbox.checked;
  });

  const g = generateGraph();
  const context = canvas.getContext("2d")!;

  function render(timestamp: DOMHighResTimeStamp, viewport: Rect) {

    context.save();
    context.clearRect(0, 0, canvas.width, canvas.height);
    context.scale(1 / scale, 1 / scale);
    context.translate(-offsetX, -offsetY);
    g.draw(context, viewport);

    context.strokeRect(viewport.left + 5, viewport.top + 5, viewport.width() - 10, viewport.height() - 10);

    context.restore();
  }

  let framesInLastSecond = 0;
  let lastTimestamp = 0;
  let maxRender = 0;
  let fps = 0;

  function update(timestamp: DOMHighResTimeStamp) {
    ++framesInLastSecond;
    const elapsed = timestamp - lastTimestamp;
    let newFps = fps;
    if(elapsed >= 1000) {
      newFps = framesInLastSecond / (elapsed / 1000);
      lastTimestamp = timestamp;
      framesInLastSecond = 0;
      maxRender = 0;
    }
    if(dirty) {
      const startTime = Date.now();
      viewport = new Rect(
        offsetX,
        offsetY,
        offsetX + canvas.width * scale,
        offsetY + canvas.height * scale);
      render(timestamp, viewport);
      const endTime = Date.now();
      maxRender = Math.max(maxRender, endTime - startTime);
    }
    if(fps !== newFps || dirty) {
      fps = newFps;
      context.clearRect(0, 0, 100, 20);
      context.textBaseline = "top";
      context.strokeText(`FPS: ${fps.toFixed(1)} (max ${maxRender.toFixed(0)}ms)`, 0, 0);
    }
    dirty = false;

    requestAnimationFrame(update);
  }

  requestAnimationFrame(update);
}

