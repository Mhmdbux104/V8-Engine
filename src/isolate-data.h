// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_ISOLATE_DATA_H_
#define V8_ISOLATE_DATA_H_

#include "src/builtins/builtins.h"
#include "src/external-reference-table.h"
#include "src/roots.h"
#include "src/utils.h"

namespace v8 {
namespace internal {

class Isolate;

// This class contains a collection of data accessible from both C++ runtime
// and compiled code (including assembly stubs, builtins, interpreter bytecode
// handlers and optimized code).
// In particular, it contains pointer to the V8 heap roots table, external
// reference table and builtins array.
// The compiled code accesses the isolate data fields indirectly via the root
// register.
class IsolateData final {
 public:
  IsolateData() = default;

// Layout description.
#define FIELDS(V)                                                              \
  /* embedder_data_ */                                                         \
  V(kEmbedderDataOffset, Internals::kNumIsolateDataSlots* kPointerSize)        \
  /* roots_ */                                                                 \
  V(kRootsTableOffset, RootsTable::kEntriesCount* kPointerSize)                \
  V(kRootsTableEndOffset, 0)                                                   \
  /* external_reference_table_ */                                              \
  V(kExternalReferenceTableOffset, ExternalReferenceTable::SizeInBytes())      \
  V(kExternalReferenceTableEndOffset, 0)                                       \
  /* This padding aligns IsolateData size by 8 bytes. */                       \
  V(kPadding1Offset,                                                           \
    8 + RoundUp<8>(static_cast<int>(kPadding1Offset)) - kPadding1Offset)       \
  /* builtins_ */                                                              \
  V(kBuiltinsTableOffset, Builtins::builtin_count* kPointerSize)               \
  V(kBuiltinsTableEndOffset, 0)                                                \
  /* magic_number_ */                                                          \
  V(kMagicNumberOffset, kIntptrSize)                                           \
  /* virtual_call_target_register_ */                                          \
  V(kVirtualCallTargetRegisterOffset, kPointerSize)                            \
  V(kPadding2Offset,                                                           \
    512 + 8 + RoundUp<8>(static_cast<int>(kPadding2Offset)) - kPadding2Offset) \
  V(kExternalMemoryOffset, kInt64Size)                                         \
  V(kExternalMemoryLlimitOffset, kInt64Size)                                   \
  V(kExternalMemoryAtLastMarkCompactOffset, kInt64Size)                        \
  V(kPadding3Offset, 1024)                                                     \
  /* Total size. */                                                            \
  V(kSize, 0)

  DEFINE_FIELD_OFFSET_CONSTANTS(0, FIELDS)
#undef FIELDS

  // Returns true if this address points to data stored in this instance.
  // If it's the case then the value can be accessed indirectly through the
  // root register.
  bool contains(Address address) const {
    STATIC_ASSERT(std::is_unsigned<Address>::value);
    Address start = reinterpret_cast<Address>(this);
    return (address - start) < sizeof(*this);
  }

  RootsTable& roots() { return roots_; }
  const RootsTable& roots() const { return roots_; }

  ExternalReferenceTable* external_reference_table() {
    return &external_reference_table_;
  }

  Object** builtins() { return &builtins_[0]; }

  // For root register verification.
  // TODO(v8:6666): Remove once the root register is fully supported on ia32.
  static constexpr intptr_t kRootRegisterSentinel = 0xcafeca11;

 private:
  // These fields are accessed through the API, offsets must be kept in sync
  // with v8::internal::Internals (in include/v8.h) constants. This is also
  // verified in Isolate::Init() using runtime checks.
  void* embedder_data_[Internals::kNumIsolateDataSlots] = {};

  RootsTable roots_;

  ExternalReferenceTable external_reference_table_;

  // Ensure the size is 8-byte aligned in order to make alignment of the field
  // following the IsolateData field predictable. This solves the issue with
  // C++ compilers for 32-bit platforms which are not consistent at aligning
  // int64_t fields.
  // In order to avoid dealing with zero-size arrays the padding size is always
  // in the range [8, 15).
  STATIC_ASSERT(kPadding1OffsetEnd + 1 - kPadding1Offset >= 8);
  char padding1_[kPadding1OffsetEnd + 1 - kPadding1Offset];

  Object* builtins_[Builtins::builtin_count] = {};

  // For root register verification.
  // TODO(v8:6666): Remove once the root register is fully supported on ia32.
  const intptr_t magic_number_ = kRootRegisterSentinel;

  // For isolate-independent calls on ia32.
  // TODO(v8:6666): Remove once pc-relative jumps are supported on ia32.
  void* virtual_call_target_register_ = nullptr;

  STATIC_ASSERT(kPadding2OffsetEnd + 1 - kPadding2Offset >= 8);
  char padding2_[kPadding2OffsetEnd + 1 - kPadding2Offset];

  // The amount of external memory registered through the API.
  int64_t external_memory_ = 0;

  // The limit when to trigger memory pressure from the API.
  int64_t external_memory_limit_ = kExternalAllocationSoftLimit;

  // Caches the amount of external memory registered at the last MC.
  int64_t external_memory_at_last_mark_compact_ = 0;

  char padding3_[kPadding3OffsetEnd + 1 - kPadding3Offset];

  V8_INLINE static void AssertPredictableLayout();

  friend class Isolate;
  friend class Heap;
  FRIEND_TEST(HeapTest, ExternalLimitDefault);
  FRIEND_TEST(HeapTest, ExternalLimitStaysAboveDefaultForExplicitHandling);

  DISALLOW_COPY_AND_ASSIGN(IsolateData);
};

// IsolateData object must have "predictable" layout which does not change when
// cross-compiling to another platform. Otherwise there may be compatibility
// issues because of different compilers used for snapshot generator and
// actual V8 code.
void IsolateData::AssertPredictableLayout() {
  STATIC_ASSERT(std::is_standard_layout<RootsTable>::value);
  STATIC_ASSERT(std::is_standard_layout<ExternalReferenceTable>::value);
  STATIC_ASSERT(std::is_standard_layout<IsolateData>::value);
  STATIC_ASSERT(offsetof(IsolateData, roots_) ==
                IsolateData::kRootsTableOffset);
  STATIC_ASSERT(offsetof(IsolateData, external_reference_table_) ==
                IsolateData::kExternalReferenceTableOffset);
  STATIC_ASSERT(offsetof(IsolateData, builtins_) ==
                IsolateData::kBuiltinsTableOffset);
  STATIC_ASSERT(offsetof(IsolateData, magic_number_) ==
                IsolateData::kMagicNumberOffset);
  STATIC_ASSERT(offsetof(IsolateData, virtual_call_target_register_) ==
                IsolateData::kVirtualCallTargetRegisterOffset);
  STATIC_ASSERT(offsetof(IsolateData, external_memory_) ==
                IsolateData::kExternalMemoryOffset);
  STATIC_ASSERT(offsetof(IsolateData, external_memory_limit_) ==
                IsolateData::kExternalMemoryLlimitOffset);
  STATIC_ASSERT(offsetof(IsolateData, external_memory_at_last_mark_compact_) ==
                IsolateData::kExternalMemoryAtLastMarkCompactOffset);
  STATIC_ASSERT(sizeof(IsolateData) == IsolateData::kSize);
}

}  // namespace internal
}  // namespace v8

#endif  // V8_ISOLATE_DATA_H_
