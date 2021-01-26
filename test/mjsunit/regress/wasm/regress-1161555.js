// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-simd --wasm-lazy-compilation

// Test case copied from clusterfuzz, this exercises a bug in WasmCompileLazy
// where we are not correctly pushing the full 128-bits of a SIMD register.
var kWasmH0 = 0;
var kWasmH1 = 0x61;
var kWasmH2 = 0x73;
var kWasmH3 = 0x6d;
var kWasmV0 = 0x1;
var kWasmV1 = 0;
var kWasmV2 = 0;
var kWasmV3 = 0;
let kTypeSectionCode = 1;
let kImportSectionCode = 2;
let kFunctionSectionCode = 3;
let kExportSectionCode = 7;
let kCodeSectionCode = 10;
let kWasmFunctionTypeForm = 0x60;
let kWasmI32 = 0x7f;
let kWasmS128 = 0x7b;
let kExternalMemory = 2;
function makeSig(params, results) {
  return {
    params: params,
  };
}
const kWasmOpcodes = {
  'End': 0x0b,
  'CallFunction': 0x10,
  'LocalGet': 0x20,
  'I32Const': 0x41,
};
function defineWasmOpcode(name, value) {
  Object.defineProperty(globalThis, name, {
    value: value
  });
}
for (let name in kWasmOpcodes) {
  defineWasmOpcode(`kExpr${name}`, kWasmOpcodes[name]);
}
const kPrefixOpcodes = {
  'Simd': 0xfd,
};
for (let prefix in kPrefixOpcodes) {
  defineWasmOpcode(`k${prefix}Prefix`, kPrefixOpcodes[prefix]);
}
let kExprS128LoadMem = 0x00;
let kExprS128StoreMem = 0x0b;
class Binary {
  constructor() {
    this.length = 0;
    this.buffer = new Uint8Array(8192);
  }
  trunc_buffer() {
    return new Uint8Array(this.buffer.buffer, 0, this.length);
  }
  reset() {
    this.length = 0;
  }
  emit_u8(val) {
    this.buffer[this.length++] = val;
  }
  emit_leb_u(val) {
      let v = val & 0xff;
        this.buffer[this.length++] = v;
  }
  emit_u32v(val) {
    this.emit_leb_u(val);
  }
  emit_bytes(data) {
    this.buffer.set(data, this.length);
    this.length += data.length;
  }
  emit_string(string) {
    let string_utf8 = string;
    this.emit_u32v(string_utf8.length);
    for (let i = 0; i < string_utf8.length; i++) {
      this.emit_u8(string_utf8.charCodeAt(i));
    }
  }
  emit_type(type) {
    if (typeof type == "number") this.emit_u8(type);else {
    }
  }
  emit_header() {
    this.emit_bytes([kWasmH0, kWasmH1, kWasmH2, kWasmH3, kWasmV0, kWasmV1, kWasmV2, kWasmV3]);
  }
  emit_section(section_code, content_generator) {
    this.emit_u8(section_code);
    const section = new Binary();
    content_generator(section);
    this.emit_u32v(section.length);
    this.emit_bytes(section.trunc_buffer());
  }
}
class WasmFunctionBuilder {
  constructor(module, name, type_index) {
    this.type_index = type_index;
  }
  addBodyWithEnd(body) {
    this.body = body;
  }
}
class WasmStruct {
}
class WasmModuleBuilder {
  constructor() {
    this.types = [];
    this.imports = [];
    this.exports = [];
    this.functions = [];
  }
  addType(type) {
    this.types.push(type);
    return this.types.length - 1;
  }
  addFunction(name, type) {
    let type_index = typeof type == "number" ? type : this.addType(type);
    let func = new WasmFunctionBuilder(this, name, type_index);
    this.functions.push(func);
    return func;
  }
  addImportedMemory(module, name =  maximum) {
    let o = {
      module: module,
      name: name,
      kind: kExternalMemory,
    };
    this.imports.push(o);
  }
  addExport(name) {
    this.exports.push({
      name: name,
    });
  }
  toBuffer() {
    let binary = new Binary();
    let wasm = this;
    binary.emit_header();
      binary.emit_section(kTypeSectionCode, section => {
        section.emit_u32v(wasm.types.length);
        for (let type of wasm.types) {
          if (type instanceof WasmStruct) {
          } else {
            section.emit_u8(kWasmFunctionTypeForm);
            section.emit_u32v(type.params.length);
            for (let param of type.params) {
              section.emit_type(param);
            }
            section.emit_u32v();
          }
        }
      });
      binary.emit_section(kImportSectionCode, section => {
        section.emit_u32v(wasm.imports.length);
        for (let imp of wasm.imports) {
          section.emit_string(imp.module);
          section.emit_string(imp.name || '');
          section.emit_u8(imp.kind);
 {
            section.emit_u8();
            section.emit_u32v();
          }
        }
      });
      binary.emit_section(kFunctionSectionCode, section => {
        section.emit_u32v(wasm.functions.length);
        for (let func of wasm.functions) {
          section.emit_u32v(func.type_index);
        }
      });
    var mem_export = wasm.memory !== undefined && wasm.memory.exported;
    var exports_count = wasm.exports.length +mem_export ? 1 : 0;
      binary.emit_section(kExportSectionCode, section => {
        section.emit_u32v(exports_count);
        for (let exp of wasm.exports) {
          section.emit_string(exp.name);
          section.emit_u8();
          section.emit_u32v();
        }
      });
      binary.emit_section(kCodeSectionCode, section => {
        section.emit_u32v(wasm.functions.length);
        let header = new Binary();
        for (let func of wasm.functions) {
          header.reset();
          header.emit_u32v();
          section.emit_u32v(header.length + func.body.length);
          section.emit_bytes(header.trunc_buffer());
          section.emit_bytes(func.body);
        }
      });
    return binary.trunc_buffer();
  }
  instantiate(ffi) {
    let module = this.toModule();
    let instance = new WebAssembly.Instance(module, ffi);
    return instance;
  }
  toModule() {
    return new WebAssembly.Module(this.toBuffer());
  }
}
(function () {
  __prettyPrint = function (value = false) {
    let str = value;
    print(str);
  };
})();
this.WScript = new Proxy({}, {
});
assertEquals = (expected, found) => {
  __prettyPrint(found);
};
print("v8-foozzie source: v8/test/mjsunit/wasm/simd-call.js");
    const __v_0 = new WasmModuleBuilder();
      __v_0.addImportedMemory('m', 'imported_mem');
      __v_0.addFunction("main", makeSig([], [])).addBodyWithEnd([kExprI32Const, 0, kSimdPrefix, kExprS128LoadMem, 0, 0, kExprCallFunction, 0x01, kExprEnd]);
      __v_0.addFunction("function2", makeSig([kWasmS128], [])).addBodyWithEnd([kExprI32Const,
      17, kExprLocalGet, 0, kSimdPrefix, kExprS128StoreMem, 0, 0, kExprI32Const, 9, kExprLocalGet, 0, kExprCallFunction, 0x02, kExprEnd]);
      __v_0.addFunction("function3", makeSig([kWasmI32, kWasmS128], [])).addBodyWithEnd([kExprI32Const, 32, kExprLocalGet, 1, kSimdPrefix, kExprS128StoreMem, 0, 0, kExprEnd]);
      __v_0.addExport('main');
      var __v_1 = new WebAssembly.Memory(
      {
        initial: 1,
      });
    const __v_2 = __v_0.instantiate({
      m: {
        imported_mem: __v_1
      }
    });
    const __v_3 = new Uint8Array(__v_1.buffer);
      for (let __v_4 = 0; __v_4 < 16; __v_4++) {
          __v_3[__v_4] = __v_4 * 2;
      }
      __v_2.exports.main();
      for (let __v_5 = 0; __v_5 < 16; __v_5++) {
          assertEquals(__v_3[__v_5], __v_3[
          __v_5 + 32]);
      }
