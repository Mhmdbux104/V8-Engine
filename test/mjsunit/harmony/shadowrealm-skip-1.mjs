export const foo = 'bar';
export const obj = {};
export const func = function () {};
// Generates side-effects to the globalThis.
globalThis.foobar = 'foobar';
