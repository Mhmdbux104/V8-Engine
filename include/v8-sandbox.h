// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_V8_SANDBOX_H_
#define INCLUDE_V8_SANDBOX_H_

#include <cstdint>

#include "v8-internal.h"  // NOLINT(build/include_directory)
#include "v8config.h"     // NOLINT(build/include_directory)

namespace v8 {

/**
 * A pointer tag used for wrapping and unwrapping `CppHeap` pointers as used
 * with JS API wrapper objects that rely on `v8::Object::Wrap()` and
 * `v8::Object::Unwrap()`.
 */
enum class CppHeapPointerTag : uint16_t {
  kNullTag = 0,

  kDefaultTag = 0x180 << internal::kCppHeapPointerTagShift,

  kAnyTag = 0xf000,
  kZappedEntryTag = 0xfff0,
  kEvacuationEntryTag = 0xfff8,
  kFreeEntryTag = 0xffff,
};

namespace internal {

#ifdef V8_COMPRESS_POINTERS
V8_INLINE static Address* GetCppHeapPointerTableBase(v8::Isolate* isolate) {
  Address addr = reinterpret_cast<Address>(isolate) +
                 Internals::kIsolateCppHeapPointerTableOffset +
                 Internals::kExternalPointerTableBasePointerOffset;
  return *reinterpret_cast<Address**>(addr);
}
#endif  // V8_COMPRESS_POINTERS

template <CppHeapPointerTag tag, typename T>
V8_INLINE static T* ReadCppHeapPointerField(v8::Isolate* isolate,
                                            Address heap_object_ptr,
                                            int offset) {
#ifdef V8_COMPRESS_POINTERS
  static_assert(tag != static_cast<CppHeapPointerTag>(kExternalPointerNullTag));
  // See src/sandbox/external-pointer-table-inl.h. Logic duplicated here so
  // it can be inlined and doesn't require an additional call.
  const CppHeapPointerHandle handle =
      Internals::ReadRawField<CppHeapPointerHandle>(heap_object_ptr, offset);
  if (handle == 0) {
    return reinterpret_cast<T*>(kNullAddress);
  }
  const uint32_t index = handle >> kExternalPointerIndexShift;
  const Address* table = GetCppHeapPointerTableBase(isolate);
  const std::atomic<Address>* ptr =
      reinterpret_cast<const std::atomic<Address>*>(&table[index]);
  Address entry = std::atomic_load_explicit(ptr, std::memory_order_relaxed);
  uint32_t actual_tag = static_cast<uint16_t>(entry);
  Address pointer = entry;
  // uint16_t expected_tag = static_cast<uint16_t>(tag);
  constexpr uint16_t expected_tag_low = 0x100 << 1;
  constexpr uint16_t expected_tag_high = 0x1ff << 1;
  uint16_t range = expected_tag_high - expected_tag_low + 1;
  if (V8_LIKELY((actual_tag - expected_tag_low) <= range)) {
    // if (V8_LIKELY(actual_tag >= expected_tag && actual_tag <= expected_tag +
    // 1)) {
    pointer = entry >> kCppHeapPointerPayloadShift;
  }
#ifdef V8_TARGET_ARCH_ARM64
  // On Arm64, we potentially have top byte ignore, and so we cannot rely on a
  // pointer access crashing if some of the top 16 bits are set (only if the
  // second most significant byte is non-zero). In addition, there shouldn't be
  // a different on Arm64 between returning nullptr or the original entry, since
  // it will simply compile to a `csel x0, x8, xzr, lo` instead of a
  // `csel x0, x10, x8, lo` instruction.
  else {
    pointer = 0;
  }
#endif
  return reinterpret_cast<T*>(pointer);
#else   // !V8_COMPRESS_POINTERS
  return reinterpret_cast<T*>(
      Internals::ReadRawField<Address>(heap_object_ptr, offset));
#endif  // !V8_COMPRESS_POINTERS
}

}  // namespace internal
}  // namespace v8

#endif  // INCLUDE_V8_SANDBOX_H_
