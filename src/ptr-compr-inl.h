// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_PTR_COMPR_INL_H_
#define V8_PTR_COMPR_INL_H_

#if V8_TARGET_ARCH_64_BIT

#include "src/ptr-compr.h"

#include "src/base/atomic-utils.h"
#include "src/base/platform/platform.h"

namespace v8 {
namespace internal {

V8_INLINE Address DecompressTaggedPointer(Address address, int32_t value) {
  Address root =
      (address + kPtrComprIsolateRootBias) & (-kPtrComprIsolateRootAlignment);
  return root + static_cast<Address>(value);
}

V8_INLINE Address DecompressTaggedAny(Address address, int32_t value) {
  Address root_mask = (-static_cast<Address>(value & kSmiTagMask)) << 32;
  Address masked_root = root_mask & (address + kPtrComprIsolateRootBias);
  return masked_root + static_cast<Address>(value);
}

Address ReadDecompressTagged(Address address) {
#ifdef DEBUG
  Address expected_result = *reinterpret_cast<Address const*>(address);
  int32_t value = static_cast<int32_t>(expected_result);
#else
  int32_t value = *reinterpret_cast<int32_t const*>(address);
#endif
  Address result = DecompressTaggedAny(address, value);
#ifdef DEBUG
  if (expected_result != result) {
    base::OS::DebugBreak();
    result = DecompressTaggedAny(address, value);
  }
#endif
  DCHECK_EQ(expected_result, result);
  return result;
}

Address AquireReadDecompressTagged(Address address) {
#ifdef DEBUG
  Address expected_result =
      base::Acquire_Load(reinterpret_cast<const base::AtomicWord*>(address));
  int32_t value = static_cast<int32_t>(expected_result);
#else
  int32_t value =
      base::Acquire_Load(reinterpret_cast<const base::Atomic32*>(address));
#endif
  Address result = DecompressTaggedAny(address, value);
#ifdef DEBUG
  if (expected_result != result) {
    base::OS::DebugBreak();
    result = DecompressTaggedAny(address, value);
  }
#endif
  DCHECK_EQ(expected_result, result);
  return result;
}

Address RelaxedReadDecompressTagged(Address address) {
#ifdef DEBUG
  Address expected_result =
      base::Relaxed_Load(reinterpret_cast<const base::AtomicWord*>(address));
  uint32_t value = static_cast<uint32_t>(expected_result);
#else
  uint32_t value =
      base::Relaxed_Load(reinterpret_cast<const base::Atomic32*>(address));
#endif
  Address result = DecompressTaggedAny(address, value);
#ifdef DEBUG
  if (expected_result != result) {
    base::OS::DebugBreak();
    result = DecompressTaggedAny(address, value);
  }
#endif
  DCHECK_EQ(expected_result, result);
  return result;
}

}  // namespace internal
}  // namespace v8

#endif  // V8_TARGET_ARCH_64_BIT

#endif  // V8_PTR_COMPR_INL_H_
