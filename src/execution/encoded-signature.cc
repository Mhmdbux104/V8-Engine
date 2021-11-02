// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/execution/encoded-signature.h"

#include "include/v8-fast-api-calls.h"
#include "src/base/bits.h"
#include "src/base/logging.h"
#include "src/compiler/linkage.h"

namespace v8 {
namespace internal {

bool EncodedCSignature::IsFloat(int index) const {
  return (bitfield_ & (static_cast<uint32_t>(1) << index)) != 0;
}

void EncodedCSignature::SetFloat(int index) {
  bitfield_ |= (static_cast<uint32_t>(1) << index);
}

int EncodedCSignature::FPParameterCount() const {
  CHECK(IsValid());
  return base::bits::CountPopulation(bitfield_ & ~(1 << kReturnIndex));
}

EncodedCSignature::EncodedCSignature(const compiler::CallDescriptor* desc) {
  parameter_count_ = static_cast<int>(desc->ParameterCount());
  CHECK_LT(parameter_count_, kInvalidParamCount);

  for (int i = 0; i < parameter_count_; ++i) {
    if (IsFloatingPoint(desc->GetParameterType(i).representation())) {
      SetFloat(i);
    }
  }
  if (desc->ReturnCount() > 0) {
    DCHECK_EQ(1, desc->ReturnCount());
    if (IsFloatingPoint(desc->GetReturnType(0).representation())) {
      SetFloat(EncodedCSignature::kReturnIndex);
    }
  }
}

EncodedCSignature::EncodedCSignature(const CFunctionInfo* signature) {
  parameter_count_ = static_cast<int>(signature->ArgumentCount());
  for (int i = 0; i < parameter_count_; ++i) {
    if (CTypeInfo::IsFloatingPointType(signature->ArgumentInfo(i).GetType())) {
      SetFloat(i);
    }
  }
  // The struct holding the options of the CFunction (e.g. callback) is not
  // included in the number of regular parameters, so we add it manually here.
  if (signature->HasOptions()) {
    parameter_count_++;
  }
  if (CTypeInfo::IsFloatingPointType(signature->ReturnInfo().GetType())) {
    SetFloat(EncodedCSignature::kReturnIndex);
  }
}

}  // namespace internal
}  // namespace v8
