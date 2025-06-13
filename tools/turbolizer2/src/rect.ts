export class Rect {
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

