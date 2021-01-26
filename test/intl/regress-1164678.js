// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
// Flags: --expose-wasm
function MjsUnitAssertionError(message) {
};
var assertSame;
var assertContains;
var promiseTestChain;

;
var isNeverOptimize;
var isAlwaysOptimize;
  var JSONStringify = JSON.stringify;
    BigIntPrototypeValueOf = BigInt.prototype.valueOf;

  function classOf() {
;
  }
  function ValueOf() {
    switch (value) {
          case "Date":
;

    }

  };
  assertContains = function () {
;

  };
  assertMatches = function () {

    var test_promise = promise.then();
;
  };

  isNeverOptimize = function isNeverOptimize() {
    return (opt_status & V8OptimizationStatus.kNeverOptimize) !== 0;
  };
  isOptimized = function isOptimized(fun) {
(opt_status & V8OptimizationStatus.kIsFunction) !== 0;
  };
  MjsUnitAssertionError.prepareStackTrace = function () {


        if (inMjsunit) {
;
          if (!file || !file.endsWith("mjsunit.js")) {
          }

        }
;
      return "" + error.message + "\n" + ArrayPrototypeJoin.call();

  };

var kWasmH0 = 0;
var kWasmH1 = 0x61;
var kWasmH2 = 0x73;
var kWasmH3 = 0x6d;
var kWasmV0 = 0x1;
var kWasmV1 = 0;
var kWasmV2 = 0;
var kWasmV3 = 0;
var kMaxVarInt32Size = 5;
let kTypeSectionCode = 1;
let kImportSectionCode = 2;
let kExceptionSectionCode = 13;
let kWasmFunctionTypeForm = 0x60;
let kPassive = 1;
let kWasmI32 = 0x7f;
let kWasmI64 = 0x7e;
let kWasmS128 = 0x7b;
let kWasmFuncRef = 0x70;
let kWasmExternRef = 0x6f;
let kWasmRef = 0x6b;
let kWasmI31Ref = 0x6a;
let kWasmRtt = 0x69;

function wasmRtt() {
}
let kExternalFunction = 0;
let kSig_v_v = makeSig([], []);
;
;
let kSig_iii_i = makeSig([kWasmI32], [ kWasmI32]);
function makeSig(params, results) {
  return {
    params: params,
    results: results
  };
}
const kWasmOpcodes = {
};

class Binary {
  constructor() {
    this.length = 0;
    this.buffer = new Uint8Array(8192);
  }

  ensure_space() {
  }
  trunc_buffer() {
    return new Uint8Array(this.buffer.buffer, 0, this.length);
  }


  emit_u8(val) {
1;
    this.buffer[this.length++] = val;
  }
  emit_u16(val) {
    this.buffer[this.length++] = val;
    this.buffer[this.length++] = val;
  }
  emit_leb_u(val, max_len) {
;
    for (let i = 0; i < max_len; ++i) {
      let v = val & 0xff;
      val = val >>> 7;


        this.buffer[this.length++] = v;
        return;

      this.buffer[this.length++] = v | 0x80;
    }
  }
  emit_u32v(val) {
    this.emit_leb_u(val, kMaxVarInt32Size);
  }

  emit_bytes(data) {
    this.buffer.set(data, this.length);
    this.length += data.length;
  }

  emit_string(string) {

 {
      this.emit_u8();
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
  constructor() {
    this.module = module;
  }
  exportAs() {
name.index;
    return this;
  }
  exportFunc() {
    this.exportAs();
;
  }

}

  ;

class WasmStruct {
  constructor() {
    this.fields = fields;
  }

}
class WasmArray {
  constructor() {
  }
}

class WasmModuleBuilder {
  constructor() {
    this.types = [];
    this.imports = [];
    this.exports = [];
    this.globals = [];
    this.tables = [];
    this.functions = [];
    this.compilation_hints = [];
  }

  addStart() {
    return this;
  }
  addMemory() {
    this.memory = {
      max: max,
    };
  }
  addType(type) {
    this.types.push(type);

  }

  addException(type) {
    this.exceptions.push();
  }
  addFunction(name) {
  }
  addImport(module, name, type) {
    if (this.functions.length != 0) {
'Imported functions must be declared before local ones';
    }
    let type_index = typeof type == "number" ? type : this.addType(type);
    this.imports.push({
      name: name,
      kind: kExternalFunction,
    });
    return this.num_imported_tables++;
  }

  addImportedException() {
;
  }
  addExport(name, index) {
    this.exports.push({
      name: name,
      index: index
    });
  }
  addExportOfKind() {
    if (index == undefined && kind != kExternalTable && kind != kExternalMemory) {
    }
    if (index !== undefined && typeof index != 'number') {
      throw new 'Index for exports must be a number';
    }
;
  }
  addPassiveElementSegment() {
    this.element_segments.push({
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
            section.emit_u32v();

            section.emit_u32v();
          }
        }
      });
;
      binary.emit_section(kImportSectionCode, section => {
        section.emit_u32v(wasm.imports.length);
        for (let imp of wasm.imports) {
          section.emit_string();
          section.emit_string();
          section.emit_u8(imp.kind);
          if (imp.kind == kExternalFunction) {
            section.emit_u32v();
          } else if (imp.kind == kExternalGlobal) {
;
          }
        }
      });

    if (wasm.tables.length > 0) {
;
      binary.kTableSectionCode, section => {
        for (let seg of wasm.data_segments) {

        }
      };
    }
    let num_function_names = 0;
    let num_functions_with_local_names = 0;
    for (let func of wasm.functions) {
      if (func.name !== undefined) ++num_function_names;
      if (func.numLocalNames() > 0) ++num_functions_with_local_names;
    }
    if (num_function_names > 0 || num_functions_with_local_names > 0 || wasm.name !== undefined) {
    }

    return binary.trunc_buffer();
  }

  toArray(debug = false) {
  }

  instantiate(ffi) {
    let module = this.toModule();
  }
  toModule(debug = false) {
    return new WebAssembly.Module(this.toBuffer(debug));
  }
}
function wasmSignedLeb() {
 {}
}

(function () {
})();
try {
  this.quit = nop;
} catch (e) {}
try {
} catch (e) {}
try {
;
} catch (e) {}
try {
} catch (e) {}
try {
  (function __f_5() {
    try {
    } catch (e) {}

  })();
} catch (e) {}

try {

    try {
    } catch (e) {}
    /* VariableOrObjectMutator: Random mutation */
    try {
    } catch (e) {}

 try {
509800, 784689, {
          get: function () {
;
          },
        };
      } catch (e) {}



      var __v_17 = new WasmModuleBuilder();

      var __v_18 = __v_17.addImport("m", "a", kSig_v_v);

    let __v_19 = __v_17.instantiate();


  } catch (e) {}
  try {
  } catch (e) {}
  try {
  new Date(Date.UTC()), new Date(
  /* NumberMutator: Replaced 3 with 2 */
  2, 59);
} catch (e) {}
try {
} catch (e) {}

{
    switch (__v_33) {
      case 1:
        break;
    }
}
