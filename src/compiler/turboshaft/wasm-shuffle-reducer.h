// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#ifndef V8_COMPILER_TURBOSHAFT_WASM_SHUFFLE_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_WASM_SHUFFLE_REDUCER_H_

#include <optional>

#include "src/base/template-utils.h"
#include "src/builtins/builtins.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/opmasks.h"
#include "src/compiler/turboshaft/phase.h"
#include "src/compiler/turboshaft/utils.h"
#include "src/zone/zone-containers.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

class DemandedElementAnalysis {
 public:
  static constexpr uint16_t k8x16 = 0xFFFF;
  static constexpr uint16_t k8x8Low = 0xFF;
  static constexpr uint16_t k8x4Low = 0xF;
  static constexpr uint16_t k8x2Low = 0x3;

  using LaneBitSet = std::bitset<16>;
  using DemandedElementMap =
      ZoneVector<std::pair<const Operation*, LaneBitSet>>;

  DemandedElementAnalysis(Zone* phase_zone, const Graph& input_graph)
      : phase_zone(phase_zone), input_graph(input_graph) {}

  void AddOrUpdateUnaryOp(const Simd128UnaryOp& unop, LaneBitSet lanes);
  void AddOrUpdateBinaryOp(const Simd128BinopOp& binop, LaneBitSet lanes);
  void RecordOrUpdateOp(const Operation* op, LaneBitSet lanes);

  const DemandedElementMap& demanded_elements() const {
    return demanded_elements_;
  }

 private:
  Zone* phase_zone;
  const Graph& input_graph;
  DemandedElementMap demanded_elements_{phase_zone};
};

class WasmShuffleAnalyzer {
 public:
  WasmShuffleAnalyzer(Zone* phase_zone, const Graph& input_graph)
      : phase_zone(phase_zone), input_graph(input_graph) {
    Run();
  }

  void Run();

  void Process(const Operation& op);
  void ProcessUnary(const Simd128UnaryOp& unop);
  void ProcessBinary(const Simd128BinopOp& binop);
  void ProcessShuffle(const Simd128ShuffleOp& shfop);
  void ProcessShuffleOfShuffle(const Simd128ShuffleOp& shf0,
                               const Simd128ShuffleOp& shf1,
                               const std::array<uint8_t, kSimd128Size>& shuffle,
                               uint8_t lower_limit, uint8_t upper_limit);
  bool ShouldReduce() const {
    return !demanded_element_analysis.demanded_elements().empty();
  }
  const DemandedElementAnalysis::DemandedElementMap& ops_to_reduce() const {
    return demanded_element_analysis.demanded_elements();
  }
  std::optional<DemandedElementAnalysis::LaneBitSet> DemandedByteLanes(
      const Operation* op) const {
    for (auto const& [narrow_op, lanes] : ops_to_reduce()) {
      if (op == narrow_op) {
        return lanes;
      }
    }
    return {};
  }
  bool IsShiftShuffle(const Simd128ShuffleOp* shuffle) const {
    for (auto shift_shuffle : shift_shuffles_) {
      if (shift_shuffle == shuffle) {
        return true;
      }
    }
    return false;
  }
  bool IsLowHalfShuffle(const Simd128ShuffleOp* shuffle) const {
    for (auto half_shuffle : low_half_shuffles_) {
      if (half_shuffle == shuffle) {
        return true;
      }
    }
    return false;
  }
  bool IsHighHalfShuffle(const Simd128ShuffleOp* shuffle) const {
    for (auto half_shuffle : high_half_shuffles_) {
      if (half_shuffle == shuffle) {
        return true;
      }
    }
    return false;
  }

 private:
  Zone* phase_zone;
  const Graph& input_graph;
  DemandedElementAnalysis demanded_element_analysis{phase_zone, input_graph};
  SmallZoneVector<const Simd128ShuffleOp*, 8> shift_shuffles_{phase_zone};
  SmallZoneVector<const Simd128ShuffleOp*, 8> low_half_shuffles_{phase_zone};
  SmallZoneVector<const Simd128ShuffleOp*, 8> high_half_shuffles_{phase_zone};
};

template <class Next>
class WasmShuffleReducer : public Next {
 private:
  std::optional<WasmShuffleAnalyzer> analyzer_;

 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(WasmShuffleReducer)

  void Analyze() {
    analyzer_.emplace(__ phase_zone(), __ input_graph());
    analyzer_->Run();
    Next::Analyze();
  }

  OpIndex REDUCE_INPUT_GRAPH(Simd128Shuffle)(OpIndex ig_index,
                                             const Simd128ShuffleOp& shfop) {
    LABEL_BLOCK(no_change) {
      return Next::ReduceInputGraphSimd128Shuffle(ig_index, shfop);
    }
    if (ShouldSkipOptimizationStep()) goto no_change;

    if (shfop.kind != Simd128ShuffleOp::Kind::kI8x16) goto no_change;

    auto og_left = __ MapToNewGraph(shfop.left());
    auto og_right = __ MapToNewGraph(shfop.right());
    std::array<uint8_t, kSimd128Size> shuffle = {0};
    constexpr size_t half_lanes = kSimd128Size / 2;

    // Shuffles to adjust because one, or both, of their inputs have been
    // narrowed.
    if (analyzer_->IsLowHalfShuffle(&shfop) &&
        analyzer_->IsHighHalfShuffle(&shfop)) {
      // We have a shuffle where both inputs have been reduced and shifted, so
      // something like this:
      // |--------|--------|---a1---|---b3---|  shf0 = (a, b)
      //
      // |--------|--------|---c2---|---d4---|  shf0 = (c, d)
      //
      // |---a1---|---b3---|---c2---|---d4---|  shf2 = (shf0, shf1)
      //
      // Is being changed into this:
      // |---a1---|---b3---|--------|--------|  shf0 = (a, b)
      //
      // |---c2---|---d4---|--------|--------|  shf0 = (c, d)
      //
      // |---a1---|---b3---|---c2---|---d4---|  shf2 = (shf0, shf1)

      std::transform(shfop.shuffle, shfop.shuffle + kSimd128Size,
                     shuffle.begin(),
                     [](uint8_t lane) { return lane - half_lanes; });

      return __ Simd128Shuffle(og_left, og_right,
                               Simd128ShuffleOp::Kind::kI8x16, shuffle.data());
    }

    if (analyzer_->IsLowHalfShuffle(&shfop)) {
      // We have a shuffle where both inputs have been reduced and shifted, so
      // something like this:
      // |--------|--------|---a1---|---b3---|  shf0 = (a, b)
      //
      // |---c2---|---d4---|--------|--------|  shf0 = (c, d)
      //
      // |---a1---|---b3---|---c2---|---d4---|  shf2 = (shf0, shf1)
      //
      // Is being changed into this:
      // |---a1---|---b3---|--------|--------|  shf0 = (a, b)
      //
      // |---c2---|---d4---|--------|--------|  shf0 = (c, d)
      //
      // |---a1---|---b3---|---c2---|---d4---|  shf2 = (shf0, shf1)
      //
      // Original shf2 lane-wise shuffle: [2, 3, 4, 5]
      // Needs to be converted to: [0, 1, 4, 5]

      std::copy(shfop.shuffle, shfop.shuffle + kSimd128Size, shuffle.begin());
      std::transform(shuffle.begin(), shuffle.begin() + half_lanes,
                     shuffle.begin(),
                     [](uint8_t lane) { return lane - half_lanes; });
      return __ Simd128Shuffle(og_left, og_right,
                               Simd128ShuffleOp::Kind::kI8x16, shuffle.data());
    }

    if (analyzer_->IsHighHalfShuffle(&shfop)) {
      // We have a shuffle where both inputs have been reduced and shifted, so
      // something like this:
      // |---a1---|---b3---|--------|--------|  shf0 = (a, b)
      //
      // |--------|--------|---c2---|---d4---|  shf0 = (c, d)
      //
      // |---a1---|---b3---|---c2---|---d4---|  shf2 = (shf0, shf1)
      //
      // Is being changed into this:
      // |---a1---|---b3---|--------|--------|  shf0 = (a, b)
      //
      // |---c2---|---d4---|--------|--------|  shf0 = (c, d)
      //
      // |---a1---|---b3---|---c2---|---d4---|  shf2 = (shf0, shf1)

      std::copy(shfop.shuffle, shfop.shuffle + kSimd128Size, shuffle.begin());
      std::transform(shuffle.begin() + half_lanes, shuffle.end(),
                     shuffle.begin() + half_lanes,
                     [](uint8_t lane) { return lane - half_lanes; });
      return __ Simd128Shuffle(og_left, og_right,
                               Simd128ShuffleOp::Kind::kI8x16, shuffle.data());
    }

    // Shuffles to narrow.
    if (auto maybe_lanes = analyzer_->DemandedByteLanes(&shfop);
        maybe_lanes.has_value()) {
      auto lanes = maybe_lanes.value();
      if (analyzer_->IsShiftShuffle(&shfop)) {
        DCHECK_EQ(lanes, DemandedElementAnalysis::k8x8Low);
        // Take the top half of the shuffle bytes.
        std::copy(shfop.shuffle + half_lanes, shfop.shuffle + kSimd128Size,
                  shuffle.begin());
      } else {
        // Just truncate the lower half.
        std::copy(shfop.shuffle, shfop.shuffle + half_lanes, shuffle.begin());
      }

      if (lanes == DemandedElementAnalysis::k8x2Low) {
        return __ Simd128Shuffle(og_left, og_right,
                                 Simd128ShuffleOp::Kind::kI8x2, shuffle.data());
      } else if (lanes == DemandedElementAnalysis::k8x4Low) {
        return __ Simd128Shuffle(og_left, og_right,
                                 Simd128ShuffleOp::Kind::kI8x4, shuffle.data());
      } else if (lanes == DemandedElementAnalysis::k8x8Low) {
        return __ Simd128Shuffle(og_left, og_right,
                                 Simd128ShuffleOp::Kind::kI8x8, shuffle.data());
      }
    }
    goto no_change;
  }
};

}  // namespace v8::internal::compiler::turboshaft

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

#endif  // V8_COMPILER_TURBOSHAFT_WASM_SHUFFLE_REDUCER_H_
