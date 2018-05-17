// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_LIMITS_H_
#define V8_WASM_WASM_LIMITS_H_

#include <cstddef>
#include <cstdint>
#include <limits>

#include "src/wasm/wasm-constants.h"

namespace v8 {
namespace internal {
namespace wasm {

// The following limits are imposed by the JavaScript embedding of
// WebAssembly as per the implementation-defined section of the
// specification.
constexpr size_t kJSWasmMaxMemoryPages = 65536;
constexpr size_t kJSWasmMaxTypes = 1000000;
constexpr size_t kJSWasmMaxFunctions = 1000000;
constexpr size_t kJSWasmMaxImports = 100000;
constexpr size_t kJSWasmMaxExports = 100000;
constexpr size_t kJSWasmMaxGlobals = 1000000;
constexpr size_t kJSWasmMaxExceptions = 1000000;
constexpr size_t kJSWasmMaxExceptionTypes = 1000000;
constexpr size_t kJSWasmMaxDataSegments = 100000;
constexpr size_t kJSWasmMaxStringSize = 100000;
constexpr size_t kJSWasmMaxModuleSize = 1024 * 1024 * 1024;  // = 1 GiB
constexpr size_t kJSWasmMaxFunctionSize = 7654321;
constexpr size_t kJSWasmMaxFunctionLocals = 50000;
constexpr size_t kJSWasmMaxFunctionParams = 1000;
constexpr size_t kJSWasmMaxFunctionMultiReturns = 1000;
constexpr size_t kJSWasmMaxFunctionReturns = 1;
constexpr size_t kJSWasmMaxTableSize = 10000000;
constexpr size_t kJSWasmMaxTableEntries = 10000000;
constexpr size_t kJSWasmMaxTables = 1;
constexpr size_t kJSWasmMaxMemories = 1;

constexpr uint64_t kJSWasmMaxMemoryBytes =
    static_cast<uint64_t>(kJSWasmMaxMemoryPages) * kWasmPageSize;

// TODO(wasm): internal limitations prevent allocation of more than
// ~2GiB memories.
constexpr size_t kV8WasmMaxMemoryPages = 32767;
constexpr uint64_t kV8WasmMaxMemoryBytes =
    static_cast<uint64_t>(kV8WasmMaxMemoryPages) * kWasmPageSize;

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_WASM_LIMITS_H_
