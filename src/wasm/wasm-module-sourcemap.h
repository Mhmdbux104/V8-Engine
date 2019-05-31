// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_MODULE_SOURCEMAP_H_
#define V8_WASM_WASM_MODULE_SOURCEMAP_H_

#include <string>
#include <vector>

namespace v8 {
namespace internal {
namespace wasm {
class WasmModuleSourceMap {
 public:
  explicit WasmModuleSourceMap(const char*);

  size_t SourceLine(size_t wasm_offset);

  std::string getFilename(uint32_t offset);

  bool hasSource(uint32_t start, uint32_t end) {
    return start <= *(offsets.end() - 1) && end > *offsets.begin();
  }

  bool hasValidEntry(uint32_t start, uint32_t offset);

 private:
  std::vector<size_t> offsets;
  std::vector<std::string> filenames;
  std::vector<size_t> fileIdxs;
  std::vector<size_t> sourceRow;
  std::vector<size_t> sourceCol;

  void decodeMapping(const std::string& s);
};
}  // namespace wasm
}  // namespace internal
}  // namespace v8
#endif  // V8_WASM_WASM_MODULE_SOURCEMAP_H_
