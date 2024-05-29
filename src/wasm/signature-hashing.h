// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#ifndef V8_WASM_SIGNATURE_HASHING_H_
#define V8_WASM_SIGNATURE_HASHING_H_

#if V8_ENABLE_SANDBOX

#include "src/codegen/linkage-location.h"
#include "src/codegen/machine-type.h"
#include "src/codegen/signature.h"
#include "src/wasm/value-type.h"
#include "src/wasm/wasm-linkage.h"

namespace v8::internal::wasm {

// Computes a "signature hash" for sandbox hardening: two functions should have
// the same "signature hash" iff mixing them up (due to in-sandbox corruption)
// cannot possibly lead to a sandbox escape. That means in particular that we
// must ensure the following properties:
// - there must be no tagged/untagged mixups among parameters passed in GP
//   registers.
// - there must be no tagged/untagged mixups among parameters passed on the
//   stack.
// - there must be no mismatch in the sizes of the stack regions used for
//   passing parameters.
// - these same properties must hold for return values.
// To achieve this, we simulate the linkage locations that
// {GetWasmCallDescriptor} would assign, and collect the counts of
// tagged/untagged parameters in registers and on the stack, respectively.
class SignatureHasher {
 public:
  template <typename SigType>
  static uint64_t Hash(const SigType* sig) {
    SignatureHasher params_hash;
    constexpr int kParamsSlotOffset = 0;
    LinkageLocationAllocator params(wasm::kGpParamRegisters,
                                    wasm::kFpParamRegisters, kParamsSlotOffset);
    // Account for the instance object.
    params.Next(MachineRepresentation::kTaggedPointer);

    bool has_tagged_param = false;
    for (size_t i = 0; i < sig->parameter_count(); i++) {
      MachineRepresentation param = sig->GetParam(i).machine_representation();
      if (IsAnyTagged(param)) {
        has_tagged_param = true;
        continue;
      }
      params_hash.Count(params.Next(param));
    }
    params.EndSlotArea();  // End the untagged area.
    params_hash.untagged_on_stack_ = params.NumStackSlots();

    if (has_tagged_param) {
      for (size_t i = 0; i < sig->parameter_count(); i++) {
        MachineRepresentation param = sig->GetParam(i).machine_representation();
        if (!IsAnyTagged(param)) continue;
        params_hash.Count(params.Next(param));
      }
    }
    int params_stack_height = AddArgumentPaddingSlots(params.NumStackSlots());
    params_hash.tagged_on_stack_ =
        params_stack_height - params_hash.untagged_on_stack_;

    SignatureHasher results_hash;
    LinkageLocationAllocator results(wasm::kGpReturnRegisters,
                                     wasm::kFpReturnRegisters,
                                     params_stack_height);
    bool has_tagged_result = false;
    for (size_t i = 0; i < sig->return_count(); i++) {
      MachineRepresentation ret = sig->GetReturn(i).machine_representation();
      if (IsAnyTagged(ret)) {
        has_tagged_result = true;
        continue;
      }
      results_hash.Count(results.Next(ret));
    }
    results.EndSlotArea();  // End the untagged area.
    results_hash.untagged_on_stack_ = results.NumStackSlots();
    if (has_tagged_result) {
      for (size_t i = 0; i < sig->return_count(); i++) {
        MachineRepresentation ret = sig->GetReturn(i).machine_representation();
        if (!IsAnyTagged(ret)) continue;
        results_hash.Count(results.Next(ret));
      }
    }
    results_hash.tagged_on_stack_ =
        results.NumStackSlots() - results_hash.untagged_on_stack_;

    return (results_hash.GetHash() << kTotalWidth) | params_hash.GetHash();
  }

 private:
  static constexpr int kUntaggedInRegBits = 3;
  static constexpr int kTaggedInRegBits = 3;
  static constexpr int kUntaggedOnStackBits = 11;
  static constexpr int kTaggedOnStackBits = 10;

  using UntaggedInReg = base::BitField<int, 0, kUntaggedInRegBits, uint64_t>;
  using TaggedInReg = UntaggedInReg::Next<int, kTaggedInRegBits>;
  using UntaggedOnStack = TaggedInReg::Next<int, kUntaggedOnStackBits>;
  using TaggedOnStack = UntaggedOnStack::Next<int, kTaggedOnStackBits>;

  static constexpr int kTotalWidth = TaggedOnStack::kLastUsedBit + 1;
  // Make sure we can return the full result (params + results) in a uint64_t.
  static_assert(kTotalWidth * 2 <= 64);

  // Make sure we chose the bit fields large enough.
  static_assert(arraysize(wasm::kGpParamRegisters) <=
                UntaggedInReg::kNumValues);
  static_assert(arraysize(wasm::kGpParamRegisters) <= TaggedInReg::kNumValues);
  static_assert(arraysize(wasm::kGpReturnRegisters) <=
                UntaggedInReg::kNumValues);
  static_assert(arraysize(wasm::kGpReturnRegisters) <= TaggedInReg::kNumValues);
  static constexpr int kMaxValueSizeInPointers =
      kMaxValueTypeSize / kSystemPointerSize;
  static_assert(wasm::kV8MaxWasmFunctionParams * kMaxValueSizeInPointers <=
                UntaggedOnStack::kNumValues);
  static_assert(wasm::kV8MaxWasmFunctionParams <= TaggedOnStack::kNumValues);
  static_assert(wasm::kV8MaxWasmFunctionReturns * kMaxValueSizeInPointers <=
                UntaggedOnStack::kNumValues);
  static_assert(wasm::kV8MaxWasmFunctionReturns <= TaggedOnStack::kNumValues);

  void Count(LinkageLocation loc) {
    MachineType type = loc.GetType();
    if (loc.IsRegister()) {
      if (type.IsTagged()) {
        tagged_in_reg_++;
      } else if (IsIntegral(type.representation())) {
        untagged_in_reg_++;
      } else {
        DCHECK(IsFloatingPoint(type.representation()));
        // No need to count FP registers.
      }
    } else {
      DCHECK(loc.IsCallerFrameSlot());
      // Stack slots are handled elsewhere.
    }
  }

  uint64_t GetHash() const {
    return UntaggedInReg::encode(untagged_in_reg_) |
           TaggedInReg::encode(tagged_in_reg_) |
           UntaggedOnStack::encode(untagged_on_stack_) |
           TaggedOnStack::encode(tagged_on_stack_);
  }

  int tagged_in_reg_{0};
  int untagged_in_reg_{0};
  int tagged_on_stack_{0};
  int untagged_on_stack_{0};
};

}  // namespace v8::internal::wasm

#endif  // V8_ENABLE_SANDBOX

#endif  // V8_WASM_SIGNATURE_HASHING_H_
