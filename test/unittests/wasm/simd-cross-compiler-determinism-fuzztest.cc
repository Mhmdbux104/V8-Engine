// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/utils/ostreams.h"
#include "src/wasm/wasm-opcodes-inl.h"
#include "test/common/wasm/wasm-macro-gen.h"
#include "test/common/wasm/wasm-run-utils.h"
#include "test/unittests/fuzztest.h"
#include "test/unittests/test-utils.h"

namespace v8::internal::wasm {

class SimdCrossCompilerDeterminismTest
    : public fuzztest::PerFuzzTestFixtureAdapter<TestWithNativeContext> {
 public:
  SimdCrossCompilerDeterminismTest() = default;

  void TestTernop(WasmOpcode opcode, std::array<Simd128, 3> inputs,
                  int preconsumed_liftoff_regs);

  static constexpr int kMaxPreconsumedLiftoffRegs =
      kFpCacheRegList.GetNumRegsSet();

 private:
  // Those structs allow to reuse the same test logic for passing or embedding
  // values differently (constants or loading from memory or mixed).
  struct ConstantInputs {
    template <int param_idx>
    static auto GetInput(Simd128*, Simd128 value) {
      return std::to_array<uint8_t>({WASM_SIMD_CONSTANT(value.bytes())});
    }
  };
  template <int kIndexOfConstant>
  struct DynamicAndConstantInput {
    template <int param_idx>
    static auto GetInput(Simd128* memory, Simd128 value) {
      if constexpr (param_idx == kIndexOfConstant) {
        return ConstantInputs::GetInput<param_idx>(memory, value);
      } else {
        return TwoDynamicInputs::GetInput<param_idx>(memory, value);
      }
    }
  };
  struct TwoDynamicInputs {
    template <int param_idx>
    static auto GetInput(Simd128* memory, Simd128 value) {
      // Write the value to memory and emit code to load it from there.
      memory[param_idx] = value;
      return std::to_array<uint8_t>(
          {WASM_SIMD_LOAD_MEM(WASM_I32V_1(param_idx * sizeof(Simd128)))});
    }
  };

  template <typename Config>
  Simd128 GetTernopResult(TestExecutionTier tier, WasmOpcode opcode,
                          std::array<Simd128, 3> inputs,
                          int preconsumed_liftoff_regs = 0) {
    // Instantiate the WasmRunner of the right type.
    CommonWasmRunner<void> runner(isolate(), tier);
    Simd128* memory = runner.builder().AddMemoryElems<Simd128>(3);
    constexpr size_t kMaxBytecodeSize = 68 + 19 * kMaxPreconsumedLiftoffRegs;
    // Build the bytecode.
    base::SmallVector<uint8_t, kMaxBytecodeSize> bytecode;

    // Consume some registers.
    DCHECK_LE(preconsumed_liftoff_regs, kMaxPreconsumedLiftoffRegs);
    for (int i = 0; i < preconsumed_liftoff_regs; ++i) {
      bytecode.insert(bytecode.end(), {WASM_SIMD_CONSTANT(Simd128{}.bytes())});
    }

    bytecode.insert(bytecode.end(), {WASM_ZERO});  // argument for final store.
    bytecode.insert(bytecode.end(),
                    Config::template GetInput<0>(memory, inputs[0]));
    bytecode.insert(bytecode.end(),
                    Config::template GetInput<1>(memory, inputs[1]));
    bytecode.insert(bytecode.end(),
                    Config::template GetInput<2>(memory, inputs[2]));
    bytecode.insert(bytecode.end(), {WASM_SIMD_OP(opcode)});
    bytecode.insert(bytecode.end(), {WASM_SIMD_OP(kExprS128StoreMem),
                                     ZERO_ALIGNMENT, ZERO_OFFSET});
    bytecode.push_back(kExprReturn);

    // Compile.
    DCHECK_GE(kMaxBytecodeSize, bytecode.size());
    runner.Build(base::VectorOf(bytecode));

    // Call Wasm.
    runner.Call();

    // Read result from memory.
    return memory[0];
  }
};

inline bool AllResultsEqual(base::Vector<const Simd128> results) {
  DCHECK(!results.empty());
  auto equals_first = [first = results[0]](Simd128 v) { return v == first; };
  return std::all_of(results.begin() + 1, results.end(), equals_first);
}

void SimdCrossCompilerDeterminismTest::TestTernop(
    WasmOpcode opcode, std::array<Simd128, 3> inputs,
    int preconsumed_liftoff_regs) {
  // Remember all values from all configurations.
  Simd128 results[] = {
      // Liftoff does not special-handle float32 constants, so we only test this
      // one Liftoff mode.
      GetTernopResult<ConstantInputs>(TestExecutionTier::kLiftoff, opcode,
                                      inputs, preconsumed_liftoff_regs),

      // Turbofan, inputs as i32.
      GetTernopResult<ConstantInputs>(TestExecutionTier::kTurbofan, opcode,
                                      inputs),
      GetTernopResult<DynamicAndConstantInput<0>>(TestExecutionTier::kTurbofan,
                                                  opcode, inputs),
      GetTernopResult<DynamicAndConstantInput<1>>(TestExecutionTier::kTurbofan,
                                                  opcode, inputs),
      GetTernopResult<TwoDynamicInputs>(TestExecutionTier::kTurbofan, opcode,
                                        inputs),

      // Turbofan, inputs as f32.
      GetTernopResult<ConstantInputs>(TestExecutionTier::kTurbofan, opcode,
                                      inputs),
      GetTernopResult<DynamicAndConstantInput<0>>(TestExecutionTier::kTurbofan,
                                                  opcode, inputs),
      GetTernopResult<DynamicAndConstantInput<1>>(TestExecutionTier::kTurbofan,
                                                  opcode, inputs),
      GetTernopResult<TwoDynamicInputs>(TestExecutionTier::kTurbofan, opcode,
                                        inputs)};

  ASSERT_TRUE(AllResultsEqual(base::VectorOf(results)))
      << absl::StrFormat("Operation %s on inputs %v, %v, %v\n",
                         WasmOpcodes::OpcodeName(opcode), inputs[0], inputs[1],
                         inputs[2])
      << "Different results for different configs: "
      << PrintCollection(base::VectorOf(results));
}

inline fuzztest::Domain<Simd128> ArbitrarySimd() {
  return fuzztest::ReversibleMap(
      // Mapping function.
      [](Simd128::int32x4 bits) { return Simd128{bits}; },
      // Inverse mapping function, for mapping back initial seeds.
      [](Simd128 value) { return std::optional{std::tuple{value.to_i32x4()}}; },
      // Input to the mapping function.
      fuzztest::ArrayOf<4>(fuzztest::Arbitrary<int32_t>()));
}

constexpr std::array kTernops = {kExprF32x4Qfms};
// Check that we covered all SIMD binops.
#define CHECK_SIMD_BINOP(name, opcode, sig, ...)      \
  static_assert((std::string_view(#sig) == "s_ss") == \
                std::count(kTernops.begin(), kTernops.end(), kExpr##name));
// TODO(clemensb): Enable this for all SIMD binops.
// FOREACH_SIMD_OPCODE(CHECK_SIMD_BINOP)
#undef CHECK_SIMD_BINOP

constexpr Simd128 kSimdQuietNanF32WithPayload1 =
    Simd128::Splat(static_cast<int32_t>(0x7fc00002));
constexpr Simd128 kSimdQuietNanF32WithPayload2 =
    Simd128::Splat(static_cast<int32_t>(0x7fc00001));
constexpr std::tuple<WasmOpcode, std::array<Simd128, 3>, int> kTernopSeeds[]{
    {kExprF32x4Qfms,
     {kSimdQuietNanF32WithPayload1, kSimdQuietNanF32WithPayload2,
      Simd128::Splat(static_cast<int32_t>(1))},
     7}};

V8_FUZZ_TEST_F(SimdCrossCompilerDeterminismTest, TestTernop)
    .WithDomains(
        // opcode
        fuzztest::ElementOf<WasmOpcode>(kTernops),
        // inputs
        fuzztest::ArrayOf<3>(ArbitrarySimd()),
        // preconsumed_liftoff_regs
        fuzztest::InRange(
            0, SimdCrossCompilerDeterminismTest::kMaxPreconsumedLiftoffRegs))
    .WithSeeds(kTernopSeeds);

}  // namespace v8::internal::wasm
