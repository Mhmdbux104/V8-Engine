// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <algorithm>

#include "src/base/logging.h"
#include "src/base/vlq-base64.h"
#include "src/wasm/wasm-module-sourcemap.h"

namespace v8 {
namespace internal {
namespace wasm {

WasmModuleSourceMap::WasmModuleSourceMap(const char* src_map_str) {
  std::string json_str(src_map_str);

  // parse "sources" field
  size_t source_pos = json_str.find("\"sources\":");
  size_t lSqr = json_str.find('[', source_pos);
  size_t rSqr = json_str.find(']', source_pos);
  size_t source_size = rSqr - lSqr - 1;
  CHECK_NE(source_pos, -1);
  CHECK_NE(lSqr, -1);
  CHECK_NE(rSqr, -1);
  CHECK_LT(lSqr, rSqr);

  std::string source = json_str.substr(lSqr + 1, source_size);

  std::unique_ptr<char[]> source_buf(new char[source_size + 1]);
  char* source_ptr = source_buf.get();
  memcpy(source_ptr, source.c_str(), source_size);

#if V8_OS_WIN
#define strtok_r strtok_s
#endif
  char *save, *filename;
  while ((filename = strtok_r(source_ptr, ",\"", &save)) != NULL) {
    filenames.emplace_back(filename);
    source_ptr = NULL;
  }

#if V8_OS_WIN
#undef strtok_r
#endif

  // parse "mappings" field
  size_t mappings_pos = json_str.find("\"mappings\":");
  CHECK_NE(mappings_pos, -1);
  mappings_pos += sizeof("\"mappings\":") - 1;
  size_t lQuo = json_str.find('"', mappings_pos);
  size_t rQuo = json_str.find('"', lQuo + 1);
  size_t mapping_size = rQuo - lQuo - 1;
  CHECK_NE(lQuo, -1);
  CHECK_NE(rQuo, -1);
  CHECK_LT(lQuo, rQuo);

  std::string mapping = json_str.substr(lQuo + 1, mapping_size);

  decodeMapping(mapping);
}

size_t WasmModuleSourceMap::SourceLine(std::size_t wasm_offset) {
  std::vector<std::size_t>::iterator up =
      upper_bound(offsets.begin(), offsets.end(), wasm_offset);

  // Corner case treatment
  size_t idx = up - offsets.begin() - 1;
  return sourceRow[idx];
}

std::string WasmModuleSourceMap::getFilename(uint32_t offset) {
  std::vector<size_t>::iterator up =
      std::upper_bound(offsets.begin(), offsets.end(), offset);
  size_t offset_idx = up - offsets.begin() - 1;
  size_t filename_idx = fileIdxs[offset_idx];

  return filenames[filename_idx];
}

bool WasmModuleSourceMap::hasValidEntry(uint32_t start, uint32_t offset) {
  std::vector<size_t>::iterator up =
      std::upper_bound(offsets.begin(), offsets.end(), offset);
  if (up == offsets.begin()) return false;
  size_t offset_idx = up - offsets.begin() - 1;
  size_t entry_offset = offsets[offset_idx];
  if (entry_offset < start) return false;
  return true;
}

void WasmModuleSourceMap::decodeMapping(const std::string& s) {
  size_t pos = 0;
  size_t genCol = 0, genLine = 0, fileIdx = 0, oriCol = 0, oriLine = 0;

  while (pos < s.size()) {
    if (s[pos] == ';') {
      genLine++;
      genCol = 0;
      ++pos;
    } else if (s[pos] == ',') {
      ++pos;

    } else {
      genCol += base::VLQBase64Decode(s, pos);
      if (s[pos] != ';' && s[pos] != ',' && pos < s.size()) {
        fileIdx += base::VLQBase64Decode(s, pos);
        oriLine += base::VLQBase64Decode(s, pos);
        oriCol += base::VLQBase64Decode(s, pos);
      }

      fileIdxs.push_back(fileIdx);
      sourceRow.push_back(oriLine);
      sourceCol.push_back(oriCol);
      offsets.push_back(genCol);
    }
  }
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
