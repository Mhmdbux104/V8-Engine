'use strict';

const buf = readbuffer('./test.wasm');
const mod = new WebAssembly.Module(buf);

const inst = new WebAssembly.Instance(mod, {
  env: {
    add: addFastCall,
  },
});

print(inst.exports.do_add());
