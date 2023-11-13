// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --experimental-wasm-gc --allow-natives-syntax

d8.file.execute('test/message/wasm-dataview-imports.js');

function CheckStackTrace(thrower, reference, topmost_wasm_func) {
  let reference_exception;
  let actual_exception;
  try {
    thrower();
    assertUnreachable();
  } catch (e) {
    actual_exception = e;
  }
  try {
    reference();
    assertUnreachable();
  } catch (e) {
    reference_exception = e;
  }
  assertInstanceof(actual_exception, reference_exception.constructor);
  let actual_stack = actual_exception.stack.split('\n');
  let reference_stack = reference_exception.stack.split('\n');
  assertEquals(reference_stack[0], actual_stack[0]);
  assertEquals(reference_stack[1], actual_stack[1]);

  let str_stack_msg = `    at ${topmost_wasm_func} (wasm://wasm/`;
  if (!actual_stack[2].startsWith(str_stack_msg)) {
    console.log(
        `expected starts with:\n${str_stack_msg}\nfound:\n${actual_stack[2]}`);
    assertUnreachable();
  }
}

function CheckDataViewErrorMessages(
    dataview_op, array, detach_check, set_to_value) {
  let dataview = new DataView(array.buffer);

  // Incompatible receiver (number).
  let params = [123, 0];
  if (set_to_value !== undefined) params.push(set_to_value);
  CheckStackTrace(
      () => instance.exports[dataview_op](...params),
      () => DataView.prototype[dataview_op].call(...params), dataview_op);

  // Incompatible receiver (string).
  params = ['test_string', 0];
  if (set_to_value !== undefined) params.push(set_to_value);
  CheckStackTrace(
      () => instance.exports[dataview_op](...params),
      () => DataView.prototype[dataview_op].call(...params), dataview_op);

  // Offset bounds check.
  params = [dataview, -1];
  if (set_to_value !== undefined) params.push(set_to_value);
  CheckStackTrace(
      () => instance.exports[dataview_op](...params),
      () => DataView.prototype[dataview_op].call(...params), dataview_op);

  // Dataview bounds check (expect the buffer index 100 is out of bounds).
  params = [dataview, 100];
  if (set_to_value !== undefined) params.push(set_to_value);
  CheckStackTrace(
      () => instance.exports[dataview_op](...params),
      () => DataView.prototype[dataview_op].call(...params), dataview_op);

  // Detached buffer.
  if (!detach_check) return;
  params = [dataview, 0];
  if (set_to_value !== undefined) params.push(set_to_value);
  %ArrayBufferDetach(array.buffer);
  CheckStackTrace(
      () => instance.exports[dataview_op](...params),
      () => DataView.prototype[dataview_op].call(...params), dataview_op);
}

(function TestDataViewOutOfBounds() {
  print(arguments.callee.name);
  let array = new BigInt64Array(2);
  array[0] = 0x7FFFFFFFFFFFFFFFn;
  array[1] = 0x12345678n;
  let dataview = new DataView(array.buffer);

  // Dataview bounds check:
  CheckStackTrace(
      () => instance.exports.getBigInt64(dataview, 15, 1),
      () => DataView.prototype.getBigInt64.call(dataview, 15, 1),
      'getBigInt64');
  // Offset with element size exactly out of bounds.
  CheckStackTrace(
      () => instance.exports.getBigInt64(dataview, 16, 1),
      () => DataView.prototype.getBigInt64.call(dataview, 16, 1),
      'getBigInt64');
  // Offset without element size already out of bounds.
  CheckStackTrace(
      () => instance.exports.getBigInt64(dataview, 17, 1),
      () => DataView.prototype.getBigInt64.call(dataview, 17, 1),
      'getBigInt64');
})();

(function TestDataViewSharedArrayBuffer() {
  print(arguments.callee.name);
  let buffer = new SharedArrayBuffer(16);
  let array = new Int32Array(buffer);
  let dataview = new DataView(buffer);

  instance.exports.setInt32(dataview, 0, 100, 1);
  assertEquals(100, array[0]);
  assertEquals(100, instance.exports.getInt32(dataview, 0, 1));

  CheckDataViewErrorMessages('setInt32', array, false, 42);
})();

(function TestGetBigInt64() {
  print(arguments.callee.name);
  let array = new BigInt64Array(2);
  array[0] = 0x7FFFFFFFFFFFFFFFn;
  array[1] = 0x12345678n;
  let dataview = new DataView(array.buffer);

  assertEquals(
      0x7FFFFFFFFFFFFFFFn, instance.exports.getBigInt64(dataview, 0, 1));
  assertEquals(0x12345678n, instance.exports.getBigInt64(dataview, 8, 1));
  assertEquals(
      0x7856341200000000n, instance.exports.getBigInt64(dataview, 8, 0));

  CheckDataViewErrorMessages('getBigInt64', array, true);
})();

(function TestGetBigUint64() {
  print(arguments.callee.name);
  let array = new BigUint64Array(2);
  array[0] = 0x7FFFFFFFFFFFFFFFn;
  array[1] = 0x12345678n;
  let dataview = new DataView(array.buffer);

  assertEquals(
      0x7FFFFFFFFFFFFFFFn, instance.exports.getBigUint64(dataview, 0, 1));
  assertEquals(
      0x7856341200000000n, instance.exports.getBigUint64(dataview, 8, 0));

  CheckDataViewErrorMessages('getBigUint64', array, true);
})();

(function TestGetFloat32() {
  print(arguments.callee.name);
  let array = new Float32Array(2);
  array[0] = 140.125;
  array[1] = -2048.015625;
  let dataview = new DataView(array.buffer);

  assertEquals(140.125, instance.exports.getFloat32(dataview, 0, 1));
  assertEquals(
      dataview.getFloat32(4, 0), instance.exports.getFloat32(dataview, 4, 0));

  CheckDataViewErrorMessages('getFloat32', array, true);
})();

(function TestGetFloat64() {
  print(arguments.callee.name);
  let array = new Float64Array(2);
  array[0] = 140.125;
  array[1] = -20480000.001953125;
  let dataview = new DataView(array.buffer);

  assertEquals(140.125, instance.exports.getFloat64(dataview, 0, 1));
  assertEquals(
      dataview.getFloat64(8, 0), instance.exports.getFloat64(dataview, 8, 0));

  CheckDataViewErrorMessages('getFloat64', array, true);
})();

(function TestGetInt8() {
  print(arguments.callee.name);
  let array = new Int8Array(2);
  array[0] = 127;
  array[1] = -64;
  let dataview = new DataView(array.buffer);

  assertEquals(127, instance.exports.getInt8(dataview, 0));
  assertEquals(-64, instance.exports.getInt8(dataview, 1));

  CheckDataViewErrorMessages('getInt8', array, true);
})();

(function TestGetInt16() {
  print(arguments.callee.name);
  let array = new Int16Array(2);
  array[0] = 32767;
  array[1] = 0x1234;
  let dataview = new DataView(array.buffer);

  assertEquals(32767, instance.exports.getInt16(dataview, 0, 1));
  assertEquals(0x3412, instance.exports.getInt16(dataview, 2, 0));

  CheckDataViewErrorMessages('getInt16', array, true);
})();

(function TestGetInt32() {
  print(arguments.callee.name);
  let array = new Int32Array(2);
  array[0] = 42;
  array[1] = 0x12345678;
  let dataview = new DataView(array.buffer);

  assertEquals(42, instance.exports.getInt32(dataview, 0, 1));
  assertEquals(0x12345678, instance.exports.getInt32(dataview, 4, 1));
  assertEquals(0x78563412, instance.exports.getInt32(dataview, 4, 0));

  CheckDataViewErrorMessages('getInt32', array, true);
})();

(function TestGetUint8() {
  print(arguments.callee.name);
  let array = new Uint8Array(1);
  array[0] = 255;
  let dataview = new DataView(array.buffer);

  assertEquals(255, instance.exports.getUint8(dataview, 0));

  CheckDataViewErrorMessages('getUint8', array, true);
})();

(function TestGetUint16() {
  print(arguments.callee.name);
  let array = new Uint16Array(2);
  array[0] = 0xFFFF;
  array[1] = 0x1234;
  let dataview = new DataView(array.buffer);

  assertEquals(0xFFFF, instance.exports.getUint16(dataview, 0, 1));
  assertEquals(0x3412, instance.exports.getUint16(dataview, 2, 0));

  CheckDataViewErrorMessages('getUint16', array, true);
})();

(function TestGetUint32() {
  print(arguments.callee.name);
  let array = new Uint32Array(2);
  array[0] = 0x7FFFFFFF;
  array[1] = 0x12345678;
  let dataview = new DataView(array.buffer);

  assertEquals(0x7FFFFFFF, instance.exports.getUint32(dataview, 0, 1));
  assertEquals(0x78563412, instance.exports.getUint32(dataview, 4, 0));

  CheckDataViewErrorMessages('getUint32', array, true);
})();

(function TestSetBigInt64() {
  print(arguments.callee.name);
  let array = new BigInt64Array(2);
  let dataview = new DataView(array.buffer);

  instance.exports.setBigInt64(dataview, 0, 0x7FFFFFFFFFFFFFFFn, 1);
  assertEquals(0x7FFFFFFFFFFFFFFFn, array[0]);
  instance.exports.setBigInt64(dataview, 0, -0x7FFFFFFFFFFFFFFFn, 1);
  assertEquals(-0x7FFFFFFFFFFFFFFFn, array[0]);
  instance.exports.setBigInt64(dataview, 8, 0x12345678n, 0);
  assertEquals(0x7856341200000000n, array[1]);

  CheckDataViewErrorMessages('setBigInt64', array, true, 50n);
})();

(function TestSetBigUint64() {
  print(arguments.callee.name);
  let array = new BigUint64Array(1);
  let dataview = new DataView(array.buffer);

  instance.exports.setBigUint64(dataview, 0, 0xFFFFFFFFFFFFFFFFn, 1);
  assertEquals(0xFFFFFFFFFFFFFFFFn, array[0]);
  instance.exports.setBigUint64(dataview, 0, 0x12345678n, 0);
  assertEquals(0x7856341200000000n, array[0]);

  CheckDataViewErrorMessages('setBigUint64', array, true, 50n);
})();

(function TestSetFloat32() {
  print(arguments.callee.name);
  let array = new Float32Array(2);
  let dataview = new DataView(array.buffer);

  instance.exports.setFloat32(dataview, 0, 50.5, 1);
  assertEquals(50.5, array[0]);
  instance.exports.setFloat32(dataview, 0, 0x1234, 0);
  dataview.setFloat32(4, 0x1234, 0);
  assertEquals(array[1], array[0]);

  CheckDataViewErrorMessages('setFloat32', array, true, 50.5);
})();

(function TestSetFloat64() {
  print(arguments.callee.name);
  let array = new Float64Array(2);
  let dataview = new DataView(array.buffer);

  instance.exports.setFloat64(dataview, 0, 42.5, 1);
  assertEquals(42.5, array[0]);
  instance.exports.setFloat64(dataview, 0, 0x1234, 0);
  dataview.setFloat64(8, 0x1234, 0);
  assertEquals(array[1], array[0]);

  CheckDataViewErrorMessages('setFloat64', array, true, 50.5);
})();

(function TestSetInt8() {
  print(arguments.callee.name);
  let array = new Int8Array(1);
  let dataview = new DataView(array.buffer);

  instance.exports.setInt8(dataview, 0, 127);
  assertEquals(127, array[0]);

  CheckDataViewErrorMessages('setInt8', array, true, 120);
})();

(function TestSetInt16() {
  print(arguments.callee.name);
  let array = new Int16Array(2);
  let dataview = new DataView(array.buffer);

  instance.exports.setInt16(dataview, 0, 0x1234, 1);
  assertEquals(0x1234, array[0]);
  instance.exports.setInt16(dataview, 2, 0x1234, 0);
  assertEquals(0x3412, array[1]);

  CheckDataViewErrorMessages('setInt16', array, true, 120);
})();

(function TestSetInt32() {
  print(arguments.callee.name);
  let array = new Int32Array(2);
  let dataview = new DataView(array.buffer);

  instance.exports.setInt32(dataview, 0, 50, 1);
  assertEquals(50, array[0]);
  instance.exports.setInt32(dataview, 4, 100, 1);
  assertEquals(100, array[1]);
  instance.exports.setInt32(dataview, 0, 0x12345678, 0);
  assertEquals(0x78563412, array[0]);

  CheckDataViewErrorMessages('setInt32', array, true, 100);
})();

(function TestSetUint8() {
  print(arguments.callee.name);
  let array = new Uint8Array(1);
  let dataview = new DataView(array.buffer);

  instance.exports.setUint8(dataview, 0, 255);
  assertEquals(255, array[0]);

  CheckDataViewErrorMessages('setUint8', array, true, 100);
})();

(function TestSetUint16() {
  print(arguments.callee.name);
  let array = new Uint16Array(2);
  let dataview = new DataView(array.buffer);

  instance.exports.setUint16(dataview, 0, 0x1234, 1);
  assertEquals(0x1234, array[0]);
  instance.exports.setUint16(dataview, 2, 0x1234, 0);
  assertEquals(0x3412, array[1]);

  CheckDataViewErrorMessages('setUint16', array, true, 100);
})();

(function TestSetUint32() {
  print(arguments.callee.name);
  let array = new Uint32Array(2);
  let dataview = new DataView(array.buffer);

  instance.exports.setUint32(dataview, 0, 50, 1);
  assertEquals(50, array[0]);
  instance.exports.setUint32(dataview, 4, 0x12345678, 0);
  assertEquals(0x78563412, array[1]);

  CheckDataViewErrorMessages('setUint32', array, true, 100);
})();

(function TestByteLength() {
  print(arguments.callee.name);
  let array = new Int32Array(2);
  let dataview = new DataView(array.buffer);

  assertEquals(8, instance.exports.byteLength(dataview));
  let dataview2 = new DataView(array.buffer, 4, 4);
  assertEquals(4, dataview2.byteLength);

  CheckStackTrace(
      () => instance.exports.byteLength('test_string'),
      () => Object.getOwnPropertyDescriptor(DataView.prototype, 'byteLength')
                .get.call('test_string'),
      'byteLength');

  CheckStackTrace(
      () => instance.exports.byteLength(1),
      () => Object.getOwnPropertyDescriptor(DataView.prototype, 'byteLength')
                .get.call(1),
      'byteLength');

  %ArrayBufferDetach(array.buffer);
  CheckStackTrace(
      () => instance.exports.byteLength(dataview),
      () => Object.getOwnPropertyDescriptor(DataView.prototype, 'byteLength')
                .get.call(dataview),
      'byteLength');
})();

// Abbreviations:
//  - LT: length-tracking;
//  - RAB: resizable ArrayBuffer;
//  - GSAB: growable SharedArrayBuffer.
(function TestLTDataViewRABNoByteOffset() {
  print(arguments.callee.name);
  let buffer = new ArrayBuffer(8, {maxByteLength: 128});
  let array = new Int32Array(buffer);
  let dataview = new DataView(buffer);

  array[0] = 123;
  assertEquals(123, instance.exports.getInt32(dataview, 0, 1));
  instance.exports.setInt32(dataview, 4, 100, 1);
  assertEquals(100, array[1]);
  assertEquals(8, instance.exports.byteLength(dataview));

  buffer.resize(24);
  assertEquals(24, instance.exports.byteLength(dataview));

  buffer.resize(0);
  assertEquals(0, instance.exports.byteLength(dataview));

  CheckDataViewErrorMessages('getInt32', array, true);
})();

(function TestLTDataViewRABWithByteOffset() {
  print(arguments.callee.name);
  let buffer = new ArrayBuffer(12, {maxByteLength: 80});
  let array = new Uint32Array(buffer);
  let dataview = new DataView(buffer, 8);

  array[2] = 123;
  assertEquals(123, instance.exports.getUint32(dataview, 0, 1));
  instance.exports.setUint32(dataview, 0, 100, 1);
  assertEquals(100, array[2]);
  assertEquals(4, instance.exports.byteLength(dataview));

  buffer.resize(24);
  assertEquals(16, instance.exports.byteLength(dataview));

  buffer.resize(8);
  assertEquals(0, instance.exports.byteLength(dataview));

  buffer.resize(7);
  CheckStackTrace(
      () => instance.exports.byteLength(dataview),
      () => Object.getOwnPropertyDescriptor(DataView.prototype, 'byteLength')
                .get.call(dataview),
      'byteLength');

  buffer.resize(0);
  CheckStackTrace(
      () => instance.exports.byteLength(dataview),
      () => Object.getOwnPropertyDescriptor(DataView.prototype, 'byteLength')
                .get.call(dataview),
      'byteLength');

  buffer.resize(80);
  assertEquals(72, instance.exports.byteLength(dataview));
  CheckDataViewErrorMessages('setUint32', array, true, 100);
})();

(function TestNonLTDataViewRAB() {
  print(arguments.callee.name);
  let buffer = new ArrayBuffer(56, {maxByteLength: 72});
  let array = new BigInt64Array(buffer);
  let dataview = new DataView(buffer, 24, 16);

  array[3] = 123n;
  assertEquals(123n, instance.exports.getBigInt64(dataview, 0, 1));
  instance.exports.setBigInt64(dataview, 8, 100n, 1);
  assertEquals(100n, array[4]);
  assertEquals(16, instance.exports.byteLength(dataview));

  buffer.resize(40);
  assertEquals(16, instance.exports.byteLength(dataview));

  buffer.resize(39);
  CheckStackTrace(
      () => instance.exports.byteLength(dataview),
      () => Object.getOwnPropertyDescriptor(DataView.prototype, 'byteLength')
                .get.call(dataview),
      'byteLength');

  buffer.resize(8);
  CheckStackTrace(
      () => instance.exports.byteLength(dataview),
      () => Object.getOwnPropertyDescriptor(DataView.prototype, 'byteLength')
                .get.call(dataview),
      'byteLength');

  buffer.resize(0);
  CheckStackTrace(
      () => instance.exports.byteLength(dataview),
      () => Object.getOwnPropertyDescriptor(DataView.prototype, 'byteLength')
                .get.call(dataview),
      'byteLength');

  buffer.resize(64);
  assertEquals(16, instance.exports.byteLength(dataview));
  CheckDataViewErrorMessages('setBigInt64', array, true, 200n);
})();

(function TestNonLTEmptyDataViewRAB() {
  print(arguments.callee.name);
  let buffer = new ArrayBuffer(24, {maxByteLength: 40});
  let empty_dataview = new DataView(buffer, 24, 0);

  assertEquals(0, instance.exports.byteLength(empty_dataview));

  buffer.resize(20);
  CheckStackTrace(
      () => instance.exports.byteLength(empty_dataview),
      () => Object.getOwnPropertyDescriptor(DataView.prototype, 'byteLength')
                .get.call(empty_dataview),
      'byteLength');
})();

(function TestLTDataViewGSABNoByteOffset() {
  print(arguments.callee.name);
  let buffer = new SharedArrayBuffer(24, {maxByteLength: 40});
  let array = new Float32Array(buffer);
  let dataview = new DataView(buffer);

  array[0] = 23.5;
  assertEquals(23.5, instance.exports.getFloat32(dataview, 0, 1));
  instance.exports.setFloat32(dataview, 4, 12.25, 1);
  assertEquals(12.25, array[1]);
  assertEquals(24, instance.exports.byteLength(dataview));

  buffer.grow(25);
  assertEquals(25, instance.exports.byteLength(dataview));

  CheckDataViewErrorMessages('getFloat32', array, false);
})();

(function TestLTDataViewGSABWithByteOffset() {
  print(arguments.callee.name);
  let buffer = new SharedArrayBuffer(24, {maxByteLength: 40});
  let array = new Int16Array(buffer);
  let dataview = new DataView(buffer, 24);

  assertEquals(0, instance.exports.byteLength(dataview));

  buffer.grow(36);
  array[12] = 123;
  assertEquals(123, instance.exports.getInt16(dataview, 0, 1));
  instance.exports.setInt16(dataview, 2, 100, 1);
  assertEquals(100, array[13]);
  assertEquals(12, instance.exports.byteLength(dataview));

  CheckDataViewErrorMessages('setInt16', array, false, 57);
})();

(function TestNonLTDataViewGSAB() {
  print(arguments.callee.name);
  let buffer = new SharedArrayBuffer(10, {maxByteLength: 23});
  let array = new Int8Array(buffer);
  let dataview = new DataView(buffer, 4, 3);

  array[4] = 123;
  assertEquals(123, instance.exports.getInt8(dataview, 0));
  instance.exports.setInt8(dataview, 1, 100);
  assertEquals(100, array[5]);
  assertEquals(3, instance.exports.byteLength(dataview));

  buffer.grow(23);
  assertEquals(3, instance.exports.byteLength(dataview));

  CheckDataViewErrorMessages('getInt8', array, false);
})();

(function TestNonLTEmptyDataViewGSAB() {
  print(arguments.callee.name);
  let buffer = new SharedArrayBuffer(12, {maxByteLength: 44});
  let array = new Int32Array(buffer);
  let dataview = new DataView(buffer, 12, 0);

  assertEquals(0, instance.exports.byteLength(dataview));

  buffer.grow(24);
  assertEquals(0, instance.exports.byteLength(dataview));
})();
