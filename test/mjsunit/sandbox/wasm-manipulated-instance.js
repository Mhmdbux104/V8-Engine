// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax --sandbox-testing --expose-gc

d8.file.execute('test/mjsunit/wasm/wasm-module-builder.js');

// Helpers.
const kHeapObjectTag = 1;
const kStructField0Offset = 8;  // 0:map, 4:hash
const kWasmInternalFunctionOffset = 4;

const memory = new DataView(new Sandbox.MemoryView(0, 0x100000000));

function getPtr(obj) {
  return Sandbox.getAddressOf(obj) + kHeapObjectTag;
}
function getField(obj, offset) {
  return memory.getUint32(obj + offset - kHeapObjectTag, true);
}
function setField(obj, offset, value) {
  memory.setUint32(obj + offset - kHeapObjectTag, value, true);
}

// End of helpers.

function manipulate_instance() {
  // Update instance1->module to point to instance2->module.

  const inst1_addr = getPtr(instance1);
  const inst2_addr = getPtr(instance2);

  // Find module1 and module2.
  const module1_addr = getField(inst1_addr, 16);
  const module2_addr = getField(inst2_addr, 16);

  // Manipulate module1->managed_native_module to point to
  // module2->managed_native_module.
  const managed_native_module_2 = getField(module2_addr, 12);
  setField(module1_addr, 12, managed_native_module_2);

  // Find both Scripts.
  const script1_addr = getField(module1_addr, 16);
  const script2_addr = getField(module2_addr, 16);

  // Manipulate script1->managed_native_module to point to
  // script2->managed_native_module.
  assertEquals(managed_native_module_2, getField(script2_addr, 40));
  setField(script1_addr, 40, managed_native_module_2);

  // Trigger GCs such that module1 is garbage-collected.
  print("Triggering GCs....");
  gc();
  print("Manipulation done.");
  // If nothing else held the NativeModule alive we are now returning to
  // deallocated code pages.
}

const [instance1, instance2] = (function() {
  const builder = new WasmModuleBuilder();
  const imp_idx = builder.addImport('imp', 'f', kSig_v_v);
  builder.addFunction('call_import', kSig_v_v).exportFunc().addBody([
    kExprCallFunction, imp_idx
  ]);

  const instance1 = builder.instantiate({imp: {f: manipulate_instance}});
  builder.addGlobal(kWasmI32, true, false);  // unused.
  const instance2 = builder.instantiate({imp: {f: manipulate_instance}});
  return [instance1, instance2];
})();

instance1.exports.call_import();
