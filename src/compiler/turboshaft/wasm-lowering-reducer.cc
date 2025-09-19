// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/wasm-lowering-reducer.h"

#include "src/compiler/turboshaft/analyzer-iterator.h"
#include "src/compiler/turboshaft/loop-finder.h"

namespace v8::internal::compiler::turboshaft {

void TypeCastRttAnalyzer::Run() {
  LoopFinder loop_finder(phase_zone_, &input_graph_, LoopFinder::Config{});

  for (const Block& block : input_graph_.blocks()) {
    const Block* header =
        block.IsLoop() ? &block : loop_finder.GetLoopHeader(&block);
    if (!header) {
      // This block isn't in a loop; no need to look inside.
      continue;
    }

    ProcessBlock(block, header);
  }
}

void TypeCastRttAnalyzer::ProcessBlock(const Block& block,
                                       const Block* header) {
  DCHECK(header->IsLoop());

  for (const Operation& op : input_graph_.operations(block)) {
    if (const WasmTypeCastOp* type_cast = op.TryCast<WasmTypeCastOp>()) {
      if (!type_cast->rtt().valid() ||
          type_cast->config.exactness != kExactMatchLastSupertype) {
        // This won't need a cache.
        continue;
      }

      RecordTypeCastInLoop(header, type_cast);
    }
  }
}

void TypeCastRttAnalyzer::RecordTypeCastInLoop(
    const Block* header, const WasmTypeCastOp* type_cast) {
  OpIndex idx = input_graph_.Index(*type_cast);

  if (loop_headers_type_cast_map_.contains(header)) {
    loop_headers_type_cast_map_.at(header).push_back(idx);
  } else {
    auto it = loop_headers_type_cast_map_.emplace(header, phase_zone_);
    DCHECK(it.second);
    it.first->second.push_back(idx);
  }
}

const ZoneVector<OpIndex>* TypeCastRttAnalyzer::loop_type_casts(
    const Block* header) {
  if (!loop_headers_type_cast_map_.contains(header)) return nullptr;

  return &loop_headers_type_cast_map_.at(header);
}

}  // namespace v8::internal::compiler::turboshaft
