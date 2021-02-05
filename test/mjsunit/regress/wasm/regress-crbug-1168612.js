// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --turbo-inline-js-wasm-calls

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
let kSig_i_ii = makeSig([kWasmI32, kWasmI32], [kWasmI32]);
function makeSig(params, results) {
  return {
    params: params,
    results: results
  };
}
const kWasmOpcodes = {
  'End': 0x0b,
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
};
class Binary {
  constructor() {
    this.length = 0;
    this.buffer = new Uint8Array(8192);
  }
  trunc_buffer() {
    return new Uint8Array(this.buffer.buffer, 0, this.length);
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
  constructor(module, name, arg_names) {
    this.module = module;
    this.module.addExport(name, this.index);
  }
  addBody(body) {
    this.body = body.slice();
    this.body.push(kExprEnd);
  };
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
  }
  addFunction(name, type, arg_names) {
    let type_index = typeof type == "number" ? type : this.addType(type);
    let func = new WasmFunctionBuilder(this, name);
    this.functions.push(func);
    return func;
    let o = {
      kind: kExternalMemory,
    };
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
            section.emit_u32v(type.results.length);
            for (let result of type.results) {
              section.emit_type(result);
            }
          }
        }
      });
      binary.emit_section(kImportSectionCode, section => {
        section.emit_u32v(wasm.imports.length);
        for (let imp of wasm.imports) {
          section.emit_string(imp.name || '');
          {
            var has_max = typeof imp.maximum != "undefined";
              section.emit_u8(has_max ? 3 : 2);
            if (has_max) section.emit_u32v(imp.maximum);
          }
        }
      });
      binary.emit_section(kFunctionSectionCode, section => {
        section.emit_u32v(wasm.functions.length);
          section.emit_u32v();
      });
      section => {};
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
          section.emit_u32v(header.length + func.body.length);
          section.emit_bytes(func.body);
        }
      });
    let num_function_names = 0;
    for (let func of wasm.functions) {
      kUnknownSectionCode => {};
    }
    return binary.trunc_buffer();
  } catch () {}
}

__callGC = function () {
  gc();
};

let __v_12 = new WebAssembly.Memory({
  initial: 1,
});

function __f_8(__v_26, __v_27, __v_28) {
  let __v_29 = new WasmModuleBuilder();
  try {
    __v_29.addFunction("main", kSig_i_ii).addBody([ 0, 1, __v_26, __v_27, __v_28]).exportAs();
  } catch (e) {}
  let __v_30 = function () {
      return new WebAssembly.Module(__v_29.toBuffer());
  }();
  let __v_31 = new WebAssembly.Instance(__v_30, {
    m: {
    }
  });
  return __v_31.exports.main;
}

const w = __f_8();

function __f_14() {
  for (let __v_64 = 0; __v_64 < 96; __v_64++) {
    try {
      w();
    } catch (e) {}
  }
}
%PrepareFunctionForOptimization(__f_14);
__f_14();
%OptimizeFunctionOnNextCall(__f_14);

(function __f_20() {
  let __v_74 = __f_8();
    try {
    __f_14();
    } catch(e) {}
})();
