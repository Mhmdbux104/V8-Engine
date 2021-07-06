export function color(r,g,b,a=1) {
  return {r,g,b,a};
}

export function toCSS({r,g,b,a}) {
  return `rgba(${r},${g},${b},${a})`
}

export function darken({r,g,b,a}, amount=0.8) {
  return {r:r*amount, g:g*amount, b:b*amount, a};
}