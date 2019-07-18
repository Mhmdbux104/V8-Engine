// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_WASM_MODULE_SOURCEMAP_H_
#define V8_WASM_WASM_MODULE_SOURCEMAP_H_

#include <string>
#include <vector>

#include "src/execution/isolate.h"

namespace v8 {
namespace internal {
namespace wasm {
class V8_EXPORT_PRIVATE WasmModuleSourceMap {
 public:
  explicit WasmModuleSourceMap(v8::internal::Isolate* isolate,
                               v8::Local<v8::String> src_map_str);

  bool IsValid() const { return valid_; }

  size_t SourceLine(size_t wasm_offset) const;

  std::string GetFilename(uint32_t offset) const;

  bool HasSource(uint32_t start, uint32_t end) const {
    return start <= *(offsets.end() - 1) && end > *offsets.begin();
  }

  bool HasValidEntry(uint32_t start, uint32_t offset) const;

 private:
  std::vector<size_t> offsets;
  std::vector<std::string> filenames;
  std::vector<size_t> file_idxs;
  std::vector<size_t> source_row;
  std::vector<size_t> source_col;

  bool valid_ = false;

  bool DecodeMapping(const std::string& s);
};
}  // namespace wasm
}  // namespace internal
}  // namespace v8
#endif  // V8_WASM_WASM_MODULE_SOURCEMAP_H_
