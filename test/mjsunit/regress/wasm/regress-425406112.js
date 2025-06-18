// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --fuzzing --allow-natives-syntax --no-wasm-tier-up --no-wasm-dynamic-tiering --experimental-wasm-revectorize --no-liftoff

var binary = new Uint8Array([0,97,115,109,1,0,0,0,1,201,2,34,80,0,94,126,1,78,2,80,0,94,125,1,95,0,78,8,80,0,96,0,6,127,124,124,100,9,125,126,95,6,126,0,99,5,0,123,0,126,1,100,6,1,100,1,1,95,4,123,0,107,0,100,7,1,127,0,95,5,123,0,100,9,1,123,0,106,0,127,1,80,0,96,0,1,123,96,4,100,10,127,125,100,5,1,126,80,0,96,0,1,123,80,0,96,0,2,127,125,78,2,80,0,94,119,1,95,2,126,0,119,0,95,0,95,1,120,1,96,0,4,114,100,5,124,116,96,0,4,100,111,100,107,124,105,94,120,0,96,1,127,0,96,0,0,78,2,96,2,127,123,3,126,127,107,80,0,96,0,1,99,1,78,3,94,126,1,94,125,0,80,1,21,96,0,1,100,1,78,4,80,0,96,5,126,127,113,100,8,126,0,79,1,1,94,125,1,80,0,94,119,0,94,99,22,0,96,2,127,127,0,96,1,112,1,127,96,0,4,111,107,124,105,96,1,111,0,96,1,127,1,112,96,2,127,112,0,96,1,125,0,96,1,124,0,96,1,123,0,96,0,1,99,0,96,1,99,5,1,100,107,96,4,127,126,100,107,126,4,111,107,124,105,96,0,1,100,28,96,5,99,4,123,127,125,99,23,1,106,96,1,106,5,126,123,127,99,9,125,96,1,108,1,112,96,3,123,107,126,1,100,106,96,0,1,127,96,4,123,107,127,127,1,100,106,96,1,126,0,2,172,2,11,15,102,117,122,122,105,110,103,45,115,117,112,112,111,114,116,5,116,104,114,111,119,0,18,15,102,117,122,122,105,110,103,45,115,117,112,112,111,114,116,9,116,97,98,108,101,45,103,101,116,0,33,15,102,117,122,122,105,110,103,45,115,117,112,112,111,114,116,9,116,97,98,108,101,45,115,101,116,0,34,15,102,117,122,122,105,110,103,45,115,117,112,112,111,114,116,7,108,111,103,45,105,51,50,0,18,15,102,117,122,122,105,110,103,45,115,117,112,112,111,114,116,7,108,111,103,45,102,51,50,0,35,15,102,117,122,122,105,110,103,45,115,117,112,112,111,114,116,7,108,111,103,45,102,54,52,0,36,15,102,117,122,122,105,110,103,45,115,117,112,112,111,114,116,11,99,97,108,108,45,101,120,112,111,114,116,0,29,15,102,117,122,122,105,110,103,45,115,117,112,112,111,114,116,14,99,97,108,108,45,114,101,102,45,99,97,116,99,104,0,30,15,102,117,122,122,105,110,103,45,115,117,112,112,111,114,116,7,108,111,103,45,105,54,52,0,29,15,102,117,122,122,105,110,103,45,115,117,112,112,111,114,116,7,119,97,115,109,116,97,103,4,0,18,15,102,117,122,122,105,110,103,45,115,117,112,112,111,114,116,5,106,115,116,97,103,4,0,32,3,21,20,3,37,38,39,9,7,19,40,19,41,42,43,19,44,45,24,20,46,47,48,4,8,2,112,1,6,6,105,0,6,5,4,1,7,16,17,13,5,2,0,18,0,19,6,57,8,126,0,66,185,255,3,11,100,26,0,65,205,0,251,7,26,11,109,1,251,1,13,11,100,3,1,210,9,11,125,1,67,205,204,76,191,11,107,0,251,1,13,11,106,0,251,8,17,0,11,127,1,65,228,0,11,7,102,8,5,116,97,98,108,101,1,0,4,102,117,110,99,0,11,15,102,117,110,99,95,49,50,95,105,110,118,111,107,101,114,0,15,15,102,117,110,99,95,49,54,95,105,110,118,111,107,101,114,0,17,7,102,117,110,99,95,49,56,0,18,15,102,117,110,99,95,50,48,95,105,110,118,111,107,101,114,0,21,10,104,97,115,104,77,101,109,111,114,121,0,26,6,109,101,109,111,114,121,2,0,9,21,2,0,65,0,11,6,11,11,12,19,19,22,3,0,6,7,15,16,13,14,1,12,1,1,10,130,15,20,22,0,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,0,11,3,0,1,11,38,1,1,124,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,2,64,65,224,0,65,255,7,113,251,7,0,15,11,0,11,32,2,1,126,1,125,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,2,100,13,251,1,13,11,11,22,0,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,0,11,22,0,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,0,11,147,5,9,1,123,1,126,3,127,1,100,112,1,100,106,1,100,7,2,100,6,2,100,0,1,100,9,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,208,113,16,12,26,31,123,0,31,123,0,253,12,109,231,251,169,241,250,111,192,0,0,96,65,243,255,239,65,11,11,34,0,253,12,172,212,129,156,171,1,235,255,1,0,184,192,0,96,224,121,210,13,253,12,33,0,0,0,0,254,255,255,0,0,0,0,1,0,0,0,3,100,106,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,2,64,254,3,0,1,11,32,0,253,164,1,13,0,2,100,106,66,110,208,113,253,12,192,0,0,0,0,0,0,0,129,255,255,255,255,255,255,255,253,12,248,255,255,255,255,255,255,255,0,0,0,0,0,128,74,192,34,0,253,121,253,12,57,0,8,0,231,255,128,0,128,255,1,255,188,255,255,255,65,101,27,32,1,3,100,6,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,2,64,254,3,0,31,64,1,2,3,1,11,11,65,128,128,192,0,69,13,0,2,123,1,31,123,1,2,3,253,12,106,84,255,255,2,0,127,255,178,0,119,158,255,255,255,255,11,11,208,115,212,32,0,208,113,32,1,65,129,128,128,128,120,254,0,2,4,65,129,128,126,116,251,0,6,11,35,1,251,0,4,208,115,209,69,4,100,112,2,100,8,65,140,127,32,0,253,22,3,16,6,208,115,212,65,255,255,255,255,7,13,0,251,22,115,253,12,0,0,0,0,0,0,64,66,0,0,0,0,0,0,0,0,253,24,5,13,0,251,22,115,11,5,6,100,115,208,115,212,7,2,33,2,208,115,212,25,208,115,212,11,34,5,11,213,1,26,35,1,251,5,4,5,2,100,106,65,0,210,15,38,0,251,8,17,0,34,6,11,214,0,65,0,65,255,7,113,251,7,0,34,6,11,11,31,127,0,65,126,11,251,0,6,210,14,32,1,66,15,131,41,3,3,66,15,131,47,0,3,251,0,5,16,12,26,253,12,0,0,0,0,0,0,59,64,238,124,7,0,0,0,224,65,32,1,65,191,1,251,0,12,210,14,35,0,46,0,22,34,3,251,0,5,16,12,26,65,195,255,3,210,1,210,7,20,30,208,115,209,27,69,4,123,15,5,253,12,158,255,184,255,255,255,76,118,0,0,85,239,176,255,18,154,11,35,5,31,100,7,0,210,14,11,210,14,31,100,6,0,65,129,128,128,128,1,34,4,208,113,212,34,10,34,11,251,15,73,4,126,32,11,32,4,251,11,0,5,35,0,11,66,15,131,253,5,0,3,208,115,212,34,12,32,0,65,8,65,255,7,113,251,7,1,65,128,128,126,34,3,34,3,251,0,6,34,9,34,8,11,209,28,1,100,7,34,7,65,119,251,0,5,16,12,26,11,219,1,31,1,100,21,1,99,14,3,100,11,1,99,27,1,99,0,1,99,5,3,100,22,2,99,22,1,100,112,1,100,106,1,100,26,1,100,3,3,100,27,1,99,26,3,100,4,1,100,113,1,100,8,1,111,1,108,1,100,108,1,107,1,100,5,3,100,0,1,100,111,1,100,107,1,105,4,124,5,126,29,127,1,125,1,123,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,208,114,212,251,1,13,68,162,69,238,255,255,255,239,65,208,116,33,40,33,44,33,39,33,38,32,63,32,49,32,24,212,33,24,33,49,33,63,65,77,65,212,0,65,255,7,113,251,6,27,33,21,210,16,33,17,65,46,65,255,7,113,251,7,11,33,6,208,114,32,80,32,80,208,113,210,14,32,61,251,0,5,210,14,65,212,224,126,251,0,5,68,0,0,0,0,0,128,72,192,208,116,26,26,26,26,32,38,32,39,32,44,32,40,11,48,0,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,65,146,134,126,66,128,128,128,128,128,128,128,128,128,127,251,1,13,66,150,127,16,16,26,26,26,26,11,43,1,1,125,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,35,0,65,0,65,255,7,113,251,6,22,65,32,65,255,7,113,251,6,28,11,79,5,2,124,1,123,1,105,1,110,1,100,12,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,2,100,22,66,214,0,66,15,131,2,124,1,32,3,187,34,5,66,165,255,3,66,15,131,40,2,22,184,162,32,5,166,11,57,3,4,65,220,0,65,255,7,113,251,7,22,11,11,158,1,7,2,125,2,123,1,126,3,124,1,112,1,99,4,1,105,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,2,64,31,64,0,67,0,0,0,79,16,4,11,67,196,255,255,255,253,12,0,0,0,252,107,253,255,255,1,240,255,255,40,222,255,255,33,4,26,32,4,253,12,0,0,0,210,95,243,255,255,0,0,232,65,95,117,223,255,253,144,1,253,12,242,255,255,255,179,255,255,255,0,0,0,0,128,255,255,255,253,35,16,10,66,129,128,128,128,128,4,253,12,197,255,0,0,0,0,0,0,4,242,255,255,255,255,255,255,65,163,127,210,13,67,213,255,255,255,15,11,0,11,43,0,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,251,8,17,0,16,20,26,26,26,26,26,251,8,17,0,16,20,26,26,26,26,26,11,31,2,1,123,1,112,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,2,112,1,32,2,11,11,135,1,32,1,106,1,99,21,2,99,12,2,100,26,3,99,0,1,99,28,2,100,12,1,100,108,1,100,106,4,111,3,99,14,4,100,113,1,108,1,100,5,1,100,7,1,112,5,100,0,2,100,14,1,113,1,100,112,4,100,27,1,99,11,5,100,11,1,100,22,1,115,1,100,24,1,100,23,5,124,2,126,33,127,2,125,4,123,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,32,11,212,33,11,2,64,2,64,65,128,127,251,28,34,15,251,29,16,3,251,8,17,0,15,11,0,11,0,11,22,0,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,0,11,22,0,35,7,69,4,64,65,228,0,36,7,0,11,35,7,65,1,107,36,7,0,11,139,2,1,1,127,65,133,42,33,0,32,0,65,5,116,32,0,106,66,0,45,0,0,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,1,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,2,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,3,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,4,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,5,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,6,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,7,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,8,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,9,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,10,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,11,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,12,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,13,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,14,115,33,0,32,0,65,5,116,32,0,106,66,0,45,0,15,115,33,0,32,0,11,18,0,32,0,32,1,32,2,173,32,3,173,66,32,134,132,16,23,11,13,0,32,0,167,32,0,66,32,136,167,16,8,11,11,17,1,1,14,169,73,136,185,208,5,156,237,160,71,106,206,57,53]);

// This script can be customized by setting the following variables in code that
// runs before this script.
//
// The binary to be run. (If not set, we get the filename from argv and read
// from it.)
var binary;
// A second binary to be linked in and run as well. (Can also be read from
// argv.)
var secondBinary;
// Whether we are fuzzing JSPI. In addition to this being set, the "async" and
// "await" keywords must be taken out of the /* KEYWORD */ comments (which they
// are normally in, so as not to affect normal fuzzing).
var JSPI;

// Shell integration: find argv and set up readBinary().
var argv;
var readBinary;
if (typeof process === 'object' && typeof require === 'function') {
  // Node.js.
  argv = process.argv.slice(2);
  readBinary = function(name) {
    var data = require('fs').readFileSync(name);
    if (!data.buffer) data = new Uint8Array(data);
    return data;
  };
} else {
  // A shell like D8.
  if (typeof scriptArgs != 'undefined') {
    argv = scriptArgs;
  } else if (typeof arguments != 'undefined') {
    argv = arguments;
  }
  readBinary = function(name) {
    if (typeof readbuffer === 'function') {
      return new Uint8Array(readbuffer(name));
    } else {
      return read(name, 'binary');
    }
  };
}

if (!binary) {
  binary = readBinary(argv[0]);
}

// Normally we call all the exports of the given wasm file. But, if we are
// passed a final parameter in the form of "exports:X,Y,Z" then we call
// specifically the exports X, Y, and Z.
var exportsToCall;
if (argv.length > 0 && argv[argv.length - 1].startsWith('exports:')) {
  exportsToCall = argv[argv.length - 1].substr('exports:'.length).split(',');
  argv.pop();
}

// If a second parameter is given, it is a second binary that we will link in
// with it.
if (argv[1]) {
  secondBinary = readBinary(argv[1]);
}

// Utilities.
function assert(x, y) {
  if (!x) throw (y || 'assertion failed');// + new Error().stack;
}

// Print out a value in a way that works well for fuzzing.
function printed(x, y) {
  if (typeof y !== 'undefined') {
    // A pair of i32s which are a legalized i64.
    return x + ' ' + y;
  } else if (x === null) {
    // JS has just one null. Print that out rather than typeof null which is
    // 'object', below.
    return 'null';
  } else if (typeof x === 'string') {
    // Emit a string in the same format as the binaryen interpreter. This
    // escaping routine must be kept in sync with String::printEscapedJSON.
    var escaped = '';
    for (u of x) {
      switch (u) {
        case '"':
          escaped += '\\"';
          continue;
        case '\\':
          escaped += '\\\\';
          continue;
        case '\b':
          escaped += '\\b';
          continue;
        case '\f':
          escaped += '\\f';
          continue;
        case '\n':
          escaped += '\\n';
          continue;
        case '\r':
          escaped += '\\r';
          continue;
        case '\t':
          escaped += '\\t';
          continue;
        default:
          break;
      }

      var codePoint = u.codePointAt(0);
      if (32 <= codePoint && codePoint < 127) {
        escaped += u;
        continue
      }

      var printEscape = (codePoint) => {
        escaped += '\\u'
        escaped += ((codePoint & 0xF000) >> 12).toString(16);
        escaped += ((codePoint & 0x0F00) >> 8).toString(16);
        escaped += ((codePoint & 0x00F0) >> 4).toString(16);
        escaped += (codePoint & 0x000F).toString(16);
      };

      if (codePoint < 0x10000) {
        printEscape(codePoint);
      } else {
        printEscape(0xD800 + ((codePoint - 0x10000) >> 10));
        printEscape(0xDC00 + ((codePoint - 0x10000) & 0x3FF));
      }
    }
    return 'string("' + escaped + '")';
  } else if (typeof x === 'bigint') {
    // Print bigints in legalized form, which is two 32-bit numbers of the low
    // and high bits.
    return (Number(x) | 0) + ' ' + (Number(x >> 32n) | 0)
  } else if (typeof x !== 'number') {
    // Something that is not a number or string, like a reference. We can't
    // print a reference because it could look different after opts - imagine
    // that a function gets renamed internally (that is, the problem is that
    // JS printing will emit some info about the reference and not a stable
    // external representation of it). In those cases just print the type,
    // which will be 'object' or 'function'.
    return typeof x;
  } else {
    // A number. Print the whole thing.
    return '' + x;
  }
}

// Fuzzer integration.
function logValue(x, y) {
  console.log('[LoggingExternalInterface logging ' + printed(x, y) + ']');
}

// Track the exports in a map (similar to the Exports object from wasm, i.e.,
// whose keys are strings and whose values are the corresponding exports).
var exports = {};

// Also track exports in a list, to allow access by index. Each entry here will
// be in the form of { name: .., value: .. }. That allows us to log the name of
// the function and also to call it. This is important because different
// functions may have the same name, if they were exported by different
// Instances under the same export names.
var exportList = [];

// Given a wasm function, call it as best we can from JS, and return the result.
function callFunc(func) {
  // Send the function a null for each parameter. Null can be converted without
  // error to both a number and a reference.
  var args = [];
  for (var i = 0; i < func.length; i++) {
    args.push(null);
  }
  return func.apply(null, args);
}

// Calls a given function in a try-catch. Return 1 if an exception was thrown.
// If |rethrow| is set, and an exception is thrown, it is caught and rethrown.
// Wasm traps are not swallowed (see details below).
/* async */ function tryCall(func, rethrow) {
  try {
    /* await */ func();
    return 0;
  } catch (e) {
    // The exception might be a JS null, but otherwise it must be valid to check
    // if a property exists on it (VM bugs could cause errors here, specifically
    // if a wasm exception is caught here, and it is not represented properly).
    if (e !== null) e.a;

    // We only want to catch exceptions, not wasm traps: traps should still
    // halt execution. Handling this requires different code in wasm2js, so
    // check for that first (wasm2js does not define RuntimeError, so use
    // that for the check - when wasm2js is run, we override the entire
    // WebAssembly object with a polyfill, so we know exactly what it
    // contains).
    var wasm2js = !WebAssembly.RuntimeError;
    if (!wasm2js) {
      // When running native wasm, we can detect wasm traps.
      if (e instanceof WebAssembly.RuntimeError) {
        throw e;
      }
    }
    var text = e + '';
    // We must not swallow host limitations here: a host limitation is a
    // problem that means we must not compare the outcome here to any other
    // VM.
    var hostIssues = ['requested new array is too large',
                      'out of memory',
                      'Maximum call stack size exceeded'];
    if (wasm2js) {
      // When wasm2js does trap, it just throws an "abort" error.
      hostIssues.push('abort');
    }
    for (var hostIssue of hostIssues) {
      if (text.includes(hostIssue)) {
        throw e;
      }
    }
    // Otherwise, this is a normal exception we want to catch (a wasm
    // exception, or a conversion error on the wasm/JS boundary, etc.). Rethrow
    // if we were asked to.
    if (rethrow) {
      throw e;
    }
    return 1;
  }
}

// Table get/set operations need a BigInt if the table has 64-bit indexes. This
// adds a proper cast as needed.
function toAddressType(table, index) {
  // First, cast to unsigned. We do not support larger indexes anyhow.
  index = index >>> 0;
  if (typeof table.length == 'bigint') {
    return BigInt(index);
  }
  return index;
}

// Simple deterministic hashing, on an unsigned 32-bit seed. See e.g.
// https://www.boost.org/doc/libs/1_55_0/doc/html/hash/reference.html#boost.hash_combine
var hashSeed;

function hasHashSeed() {
  return hashSeed !== undefined;
}

function hashCombine(value) {
  // hashSeed must be set before we do anything.
  assert(hasHashSeed());

  hashSeed ^= value + 0x9e3779b9 + (hashSeed << 6) + (hashSeed >>> 2);
  return hashSeed >>> 0;
}

// Get a random 32-bit number. This is like hashCombine but does not take a
// parameter.
function randomBits() {
  return hashCombine(-1);
}

// Return true with probability 1 in n. E.g. oneIn(3) returns false 2/3 of the
// time, and true 1/3 of the time.
function oneIn(n) {
  return (randomBits() % n) == 0;
}

// Set up the imports.
var tempRet0;
var imports = {
  'fuzzing-support': {
    // Logging.
    'log-i32': logValue,
    'log-i64': logValue,
    'log-f32': logValue,
    'log-f64': logValue,
    // JS cannot log v128 values (we trap on the boundary), but we must still
    // provide an import so that we do not trap during linking. (Alternatively,
    // we could avoid running JS on code with SIMD in it, but it is useful to
    // fuzz such code as much as we can.)
    'log-v128': logValue,

    // Throw an exception from JS.
    'throw': (which) => {
      if (!which) {
        // Throw a JS exception.
        throw new Error('js exception');
      } else {
        // Throw a wasm exception.
        throw new WebAssembly.Exception(wasmTag, [which]);
      }
    },

    // Table operations.
    'table-get': (index) => {
      return exports.table.get(toAddressType(exports.table, index));
    },
    'table-set': (index, value) => {
      exports.table.set(toAddressType(exports.table, index), value);
    },

    // Export operations.
    'call-export': /* async */ (index, flags) => {
      var rethrow = flags & 1;
      if (JSPI) {
        // TODO: Figure out why JSPI fails here.
        rethrow = 0;
      }
      if (!rethrow) {
        /* await */ callFunc(exportList[index].value);
      } else {
        tryCall(/* async */ () => /* await */ callFunc(exportList[index].value),
                rethrow);
      }
    },
    'call-export-catch': /* async */ (index) => {
      return tryCall(/* async */ () => /* await */ callFunc(exportList[index].value));
    },

    // Funcref operations.
    'call-ref': /* async */ (ref, flags) => {
      // This is a direct function reference, and just like an export, it must
      // be wrapped for JSPI.
      ref = wrapExportForJSPI(ref);
      var rethrow = flags & 1;
      if (JSPI) {
        // TODO: Figure out why JSPI fails here.
        rethrow = 0;
      }
      if (!rethrow) {
        /* await */ callFunc(ref);
      } else {
        tryCall(/* async */ () => /* await */ callFunc(ref),
                rethrow);
      }
    },
    'call-ref-catch': /* async */ (ref) => {
      ref = wrapExportForJSPI(ref);
      return tryCall(/* async */ () => /* await */ callFunc(ref));
    },

    // Sleep a given amount of ms (when JSPI) and return a given id after that.
    'sleep': (ms, id) => {
      // Also avoid sleeping even in JSPI mode, rarely, just to add variety
      // here. Only do this when we have a hash seed, that is, when we are
      // allowing randomness.
      if (!JSPI || (hasHashSeed() && oneIn(10))) {
        return id;
      }
      return new Promise((resolve, reject) => {
        setTimeout(() => {
          resolve(id);
        }, 0); // TODO: Use the ms in some reasonable, deterministic manner.
               //       Rather than actually setTimeout on them we could manage
               //       a queue of pending sleeps manually, and order them based
               //       on the "ms" (which would not be literal ms, but just
               //       how many time units to wait).
      });
    },
  },
  // Emscripten support.
  'env': {
    'setTempRet0': function(x) { tempRet0 = x },
    'getTempRet0': function() { return tempRet0 },
  },
};

// If Tags are available, add some.
if (typeof WebAssembly.Tag !== 'undefined') {
  // A tag for general use in the fuzzer.
  var wasmTag = imports['fuzzing-support']['wasmtag'] = new WebAssembly.Tag({
    'parameters': ['i32']
  });

  // The JSTag that represents a JS tag.
  imports['fuzzing-support']['jstag'] = WebAssembly.JSTag;

  // This allows j2wasm content to run in the fuzzer.
  imports['imports'] = {
    'j2wasm.ExceptionUtils.tag': new WebAssembly.Tag({
      'parameters': ['externref']
    }),
  };
}

// If JSPI is available, wrap the imports and exports.
if (JSPI) {
  for (var name of ['sleep', 'call-export', 'call-export-catch', 'call-ref',
                    'call-ref-catch']) {
    imports['fuzzing-support'][name] =
      new WebAssembly.Suspending(imports['fuzzing-support'][name]);
  }
}

function wrapExportForJSPI(value) {
  if (JSPI && typeof value === 'function') {
    value = WebAssembly.promising(value);
  }
  return value;
}

// If a second binary will be linked in then set up the imports for
// placeholders. Any import like  (import "placeholder" "0" (func ..  will be
// provided by the secondary module, and must be called using an indirection.
if (secondBinary) {
  imports['placeholder'] = new Proxy({}, {
    get(target, prop, receiver) {
      // Return a function that throws. We could do an indirect call using the
      // exported table, but as we immediately link in the secondary module,
      // these stubs will not be called (they are written to the table, and the
      // secondary module overwrites them). We do need to return something so
      // the primary module links without erroring, though.
      return () => {
        throw 'proxy stub should not be called';
      }
    }
  });
}

// Compile and instantiate a wasm file.
function build(binary) {
  var module = new WebAssembly.Module(binary);

  var instance;
  try {
    instance = new WebAssembly.Instance(module, imports);
  } catch (e) {
    console.log('exception thrown: failed to instantiate module: ' + e);
    quit();
  }

  // Update the exports. Note that this adds onto |exports| and |exportList|,
  // which is intentional: if we build another wasm, or build this one more
  // than once, we want to be able to call them all, so we unify all their
  // exports. (We do trample in |exports| when keys are equal - basically this
  // is a single global namespace - but |exportList| is appended to, so we do
  // keep the ability to call anything that was ever exported.)
  //
  // Note we do not iterate on instance.exports: the order there is not
  // necessarily the order in the wasm (which is what wasm-opt --fuzz-exec uses,
  // for example), because of JS object iteration rules (numbers are considered
  // "array indexes" and appear first,
  // https://tc39.es/ecma262/#sec-ordinaryownpropertykeys).
  for (var e of WebAssembly.Module.exports(module)) {
    var key = e.name;
    var value = instance.exports[key];
    value = wrapExportForJSPI(value);
    exports[key] = value;
    exportList.push({ name: key, value: value });
  }
}

// Run the code by calling exports. The optional |ordering| parameter indicates
// howe we should order the calls to the exports: if it is not provided, we call
// them in the natural order, which allows our output to be compared to other
// executions of the wasm (e.g. from wasm-opt --fuzz-exec). If |ordering| is
// provided, it is a random seed we use to make deterministic choices on
// the order of calls.
/* async */ function callExports(ordering) {
  hashSeed = ordering;

  // Call the exports we were told, or if we were not given an explicit list,
  // call them all.
  let relevantExports = exportsToCall || exportList;

  // Build the list of call tasks to run, one for each relevant export.
  let tasks = [];
  for (let e of relevantExports) {
    let name, value;
    if (typeof e === 'string') {
      // We are given a string name to call. Look it up in the global namespace.
      name = e;
      value = exports[e];
    } else {
      // We are given an object form exportList, which has both a name and a
      // value.
      name = e.name;
      value = e.value;
    }

    if (typeof value !== 'function') {
      continue;
    }

    // A task is a name + a function to call. For an export, the function is
    // simply a call of the export.
    tasks.push({ name: name, func: /* async */ () => callFunc(value) });
  }

  // Reverse the array, so the first task is at the end, for efficient
  // popping in the common case.
  tasks.reverse();

  // Execute tasks while they remain.
  while (tasks.length) {
    let task;
    if (ordering === undefined) {
      // Use the natural order.
      task = tasks.pop();
    } else {
      // Pick a random task.
      let i = hashCombine(tasks.length) % tasks.length;
      task = tasks.splice(i, 1)[0];
    }

    // Execute the task.
    console.log(`[fuzz-exec] calling ${task.name}${task.deferred ? ' (after defer)' : ''}`);
    let result;
    try {
      result = task.func();
    } catch (e) {
      console.log('exception thrown: ' + e);
      continue;
    }

    if (JSPI) {
      // When we are changing up the order, in JSPI we can also leave some
      // promises unresolved until later, which lets us interleave them. Note we
      // never defer a task more than once, and we only defer a promise (which
      // we check for using .then).
      // TODO: Deferring more than once may make sense, by chaining promises in
      //       JS (that would not add wasm execution in the middle, but might
      //       find JS issues in principle). We could also link promises by
      //       depending on each other, ensuring certain orders of execution.
      if (ordering !== undefined && !task.deferred && result &&
          typeof result == 'object' && typeof result.then === 'function') {
        if (randomBits() & 1) {
          // Defer it for later. Reuse the existing task for simplicity.
          console.log(`(jspi: defer ${task.name})`);
          task.func = /* async */ () => {
            console.log(`(jspi: finish ${task.name})`);
            return /* await */ result;
          };
          task.deferred = true;
          tasks.push(task);
          continue;
        }
        // Otherwise, continue down.
      }

      // Await it right now.
      try {
        result = /* await */ result;
      } catch (e) {
        console.log('exception thrown: ' + e);
        continue;
      }
    }

    // Log the result.
    if (typeof result !== 'undefined') {
      console.log('[fuzz-exec] note result: ' + task.name + ' => ' + printed(result));
    }
  }
}

// Build the main wasm.
build(binary);

// Build the second wasm, if one was provided.
if (secondBinary) {
  build(secondBinary);
}

// Run.
callExports();
callExports(3303769239);
callExports(1418767007);
