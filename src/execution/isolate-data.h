// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_EXECUTION_ISOLATE_DATA_H_
#define V8_EXECUTION_ISOLATE_DATA_H_

#include "src/builtins/builtins.h"
#include "src/codegen/constants-arch.h"
#include "src/codegen/external-reference-table.h"
#include "src/execution/stack-guard.h"
#include "src/execution/thread-local-top.h"
#include "src/heap/linear-allocation-area.h"
#include "src/roots/roots.h"
#include "src/security/external-pointer-table.h"
#include "src/utils/utils.h"
#include "testing/gtest/include/gtest/gtest_prod.h"  // nogncheck

namespace v8 {
namespace internal {

class Isolate;

// We define a set of fast slots within IsolateData.
// On x64, the operand encoding for [kRootRegister+offset] is compact and fast
// for int8 offsets. We set the kRootRegisterBias s.t. the whole int8 range is
// used (including negative offsets), this 32 pointer-sized slots are
// available. It's likely that other platforms show similar behavior s.t.
// accesses at small offsets are more efficient.

static constexpr int kNumFastAddressableSlots = 32;

// TODO(jgruber): Only dedicate a single slot for the relevant field in
// StackGuard to free up 6 slots.
STATIC_ASSERT(StackGuard::kSizeInBytes == 7 * kSystemPointerSize);
static constexpr int kNumFastIsolateDataSlots =
    kNumFastAddressableSlots - StackGuard::kSizeInBytes / kSystemPointerSize;
STATIC_ASSERT(kNumFastIsolateDataSlots == 25);

// Fast slots are filled with
//
// 1. slots we think are referenced frequently
// 2. deopt builtins which we must be able to encode with an int8 offset.
#define ISOLATE_DATA_FAST_SLOT_LIST(BUILTIN_ENTRY, ROOT, EXTREF, CUSTOM)     \
  ROOT(0, RootIndex::kUndefinedValue, undefined_value)                       \
  ROOT(1, RootIndex::kHeapNumberMap, heap_number_map)                        \
  ROOT(2, RootIndex::kTheHoleValue, the_hole_value)                          \
  ROOT(3, RootIndex::kFalseValue, false_value)                               \
  ROOT(4, RootIndex::kempty_string, empty_string)                            \
  ROOT(5, RootIndex::kBigIntMap, bigint_map)                                 \
  ROOT(6, RootIndex::kTrueValue, true_value)                                 \
  ROOT(7, RootIndex::kEmptyFixedArray, empty_fixed_array)                    \
  ROOT(8, RootIndex::kNullValue, null_value)                                 \
  ROOT(9, RootIndex::kFixedArrayMap, fixed_array_map)                        \
  ROOT(10, RootIndex::kSingleCharacterStringCache,                           \
       single_character_string_cache)                                        \
  EXTREF(11, new_space_allocation_top_address)                               \
  EXTREF(12, new_space_allocation_limit_address)                             \
  EXTREF(13, fast_c_call_caller_fp_address)                                  \
  EXTREF(14, fast_c_call_caller_pc_address)                                  \
  BUILTIN_ENTRY(15, Builtin::kDeoptimizationEntry_Eager)                     \
  BUILTIN_ENTRY(16, Builtin::kDeoptimizationEntry_Soft)                      \
  BUILTIN_ENTRY(17, Builtin::kDeoptimizationEntry_Bailout)                   \
  BUILTIN_ENTRY(18, Builtin::kDeoptimizationEntry_Lazy)                      \
  BUILTIN_ENTRY(19, Builtin::kDynamicCheckMapsTrampoline)                    \
  BUILTIN_ENTRY(20, Builtin::kDynamicCheckMapsWithFeedbackVectorTrampoline)  \
  /* Stores the state of the caller for TurboAssembler::CallCFunction so */  \
  /* that the sampling CPU profiler can iterate the stack during such */     \
  /* calls. These are stored on IsolateData so that they can be stored to */ \
  /* with only one move  instruction in compiled code. The FP and PC that */ \
  /* are saved right before TurboAssembler::CallCFunction. */                \
  CUSTOM(21, FastCCallCallerFP, fast_c_call_caller_fp)                       \
  CUSTOM(22, FastCCallCallerPC, fast_c_call_caller_pc)                       \
  /* The address of the fast API callback right before it's executed from */ \
  /* generated code. */                                                      \
  CUSTOM(23, FastApiCallTarget, fast_api_call_target)                        \
  ROOT(24, RootIndex::kStringMap, string_map)

#define PLUS1(...) +1
STATIC_ASSERT(ISOLATE_DATA_FAST_SLOT_LIST(PLUS1, PLUS1, PLUS1, PLUS1) ==
              kNumFastIsolateDataSlots);
#undef PLUS1

// IsolateData fields, defined as: V(Offset, Size, Name)
#define ISOLATE_DATA_FIELDS(V)                                                \
  /* These first slots can be efficiently accessed from generated code. */    \
  V(kFastSlots, kNumFastIsolateDataSlots* kSystemPointerSize, fast_slots)     \
  V(kStackGuardOffset, StackGuard::kSizeInBytes, stack_guard)                 \
  /* Misc. fields. */                                                         \
  V(kCageBaseOffset, kSystemPointerSize, cage_base)                           \
  V(kEmbedderDataOffset, Internals::kNumIsolateDataSlots* kSystemPointerSize, \
    embedder_data)                                                            \
  V(kLongTaskStatsCounterOffset, kSizetSize, long_task_stats_counter)         \
  V(kRootsTableOffset, RootsTable::kEntriesCount* kSystemPointerSize,         \
    roots_table)                                                              \
  V(kExternalReferenceTableOffset, ExternalReferenceTable::kSizeInBytes,      \
    external_reference_table)                                                 \
  V(kThreadLocalTopOffset, ThreadLocalTop::kSizeInBytes, thread_local_top)    \
  V(kBuiltinEntryTableOffset, Builtins::kBuiltinCount* kSystemPointerSize,    \
    builtin_entry_table)                                                      \
  V(kBuiltinTableOffset, Builtins::kBuiltinCount* kSystemPointerSize,         \
    builtin_table)                                                            \
  /* Linear allocation areas for the heap's new and old space */              \
  V(kNewAllocationInfo, LinearAllocationArea::kSize, new_allocation_info)     \
  V(kOldAllocationInfo, LinearAllocationArea::kSize, old_allocation_info)     \
  ISOLATE_DATA_FIELDS_EXTERNAL_CODE_SPACE(V)                                  \
  ISOLATE_DATA_FIELDS_HEAP_SANDBOX(V)                                         \
  V(kStackIsIterableOffset, kUInt8Size, stack_is_iterable)

#ifdef V8_EXTERNAL_CODE_SPACE
#define ISOLATE_DATA_FIELDS_EXTERNAL_CODE_SPACE(V) \
  V(kBuiltinCodeDataContainerTableOffset,          \
    Builtins::kBuiltinCount* kSystemPointerSize,   \
    builtin_code_data_container_table)
#else
#define ISOLATE_DATA_FIELDS_EXTERNAL_CODE_SPACE(V)
#endif  // V8_EXTERNAL_CODE_SPACE

#ifdef V8_HEAP_SANDBOX
#define ISOLATE_DATA_FIELDS_HEAP_SANDBOX(V) \
  V(kExternalPointerTableOffset, kSystemPointerSize * 3, external_pointer_table)
#else
#define ISOLATE_DATA_FIELDS_HEAP_SANDBOX(V)
#endif  // V8_HEAP_SANDBOX

// This class contains a collection of data accessible from both C++ runtime
// and compiled code (including builtins, interpreter bytecode handlers and
// optimized code). The compiled code accesses the isolate data fields
// indirectly via the root register.
class IsolateData final {
 public:
  IsolateData(Isolate* isolate, Address cage_base)
      : stack_guard_(isolate), cage_base_(cage_base) {}

  IsolateData(const IsolateData&) = delete;
  IsolateData& operator=(const IsolateData&) = delete;

  static constexpr intptr_t kIsolateRootBias = kRootRegisterBias;

#define V(SlotIndex, CamelName, LowerName) \
  static constexpr int k##CamelName##Index = SlotIndex;
#define NOP(...)
  ISOLATE_DATA_FAST_SLOT_LIST(NOP, NOP, NOP, V)
#undef NOP
#undef V

  // The value of the kRootRegister.
  Address isolate_root() const {
    return reinterpret_cast<Address>(this) + kIsolateRootBias;
  }

  // Root-register-relative offsets.

#define V(Offset, Size, Name) \
  static constexpr int Name##_offset() { return Offset - kIsolateRootBias; }
  ISOLATE_DATA_FIELDS(V)
#undef V

  static constexpr int fast_slot_offset(int slot_index) {
    DCHECK_LT(slot_index, kNumFastIsolateDataSlots);
    return fast_slots_offset() + slot_index * kSystemPointerSize;
  }

  static constexpr bool HasFastBuiltinEntrySlot(Builtin builtin) {
    return
#define BUILTIN_ENTRY(SlotIndex, Builtin_) builtin == Builtin_ ||
#define NOP(...)
        ISOLATE_DATA_FAST_SLOT_LIST(BUILTIN_ENTRY, NOP, NOP, NOP)
#undef NOP
#undef BUILTIN_ENTRY
            false;
  }
  static base::Optional<int> TryGetFastBuiltinEntrySlotOffset(Builtin builtin);
  static base::Optional<int> TryGetFastRootSlotOffset(RootIndex root_index);
  static base::Optional<int> TryGetFastExternalReferenceSlotOffset(
      Isolate* isolate, const ExternalReference& ref);

  static constexpr int root_slot_offset(RootIndex root_index) {
    return roots_table_offset() + RootsTable::offset_of(root_index);
  }

  static constexpr int BuiltinEntrySlotOffset(Builtin id) {
    DCHECK(Builtins::IsBuiltinId(id));
    return builtin_entry_table_offset() +
           Builtins::ToInt(id) * kSystemPointerSize;
  }
  // TODO(ishell): remove in favour of typified id version.
  static constexpr int builtin_slot_offset(int builtin_index) {
    return BuiltinSlotOffset(Builtins::FromInt(builtin_index));
  }
  static constexpr int BuiltinSlotOffset(Builtin id) {
    return builtin_table_offset() + Builtins::ToInt(id) * kSystemPointerSize;
  }

  static int BuiltinCodeDataContainerSlotOffset(Builtin id) {
#ifdef V8_EXTERNAL_CODE_SPACE
    // TODO(v8:11880): implement table tiering once the builtin table containing
    // Code objects is no longer used.
    return builtin_code_data_container_table_offset() +
           Builtins::ToInt(id) * kSystemPointerSize;
#else
    UNREACHABLE();
#endif  // V8_EXTERNAL_CODE_SPACE
  }

#define V(Offset, Size, Name) \
  Address Name##_address() { return reinterpret_cast<Address>(&Name##_); }
  ISOLATE_DATA_FIELDS(V)
#undef V

#define V(SlotIndex, CamelName, LowerName)                                 \
  static constexpr int LowerName##_offset() {                              \
    return fast_slots_offset() + k##CamelName##Index * kSystemPointerSize; \
  }                                                                        \
  Address LowerName##_address() {                                          \
    return reinterpret_cast<Address>(&fast_slots_[k##CamelName##Index]);   \
  }                                                                        \
  Address LowerName() const { return fast_slots_[k##CamelName##Index]; }
#define NOP(...)
  ISOLATE_DATA_FAST_SLOT_LIST(NOP, NOP, NOP, V)
#undef NOP
#undef V

  // The value of kPointerCageBaseRegister.
  Address cage_base() const { return cage_base_; }
  StackGuard* stack_guard() { return &stack_guard_; }
  RootsTable& roots() { return roots_table_; }
  const RootsTable& roots() const { return roots_table_; }
  ExternalReferenceTable* external_reference_table() {
    return &external_reference_table_;
  }
  ThreadLocalTop& thread_local_top() { return thread_local_top_; }
  ThreadLocalTop const& thread_local_top() const { return thread_local_top_; }
  Address* builtin_entry_table() { return builtin_entry_table_; }
  Address* builtin_table() { return builtin_table_; }
  Address* builtin_code_data_container_table() {
#ifdef V8_EXTERNAL_CODE_SPACE
    return builtin_code_data_container_table_;
#else
    UNREACHABLE();
#endif
  }
  uint8_t stack_is_iterable() const { return stack_is_iterable_; }

  // Returns true if this address points to data stored in this instance. If
  // it's the case then the value can be accessed indirectly through the root
  // register.
  bool contains(Address address) const {
    STATIC_ASSERT(std::is_unsigned<Address>::value);
    Address start = reinterpret_cast<Address>(this);
    return (address - start) < sizeof(*this);
  }

  void InitializeFastSlots(Isolate* isolate);
  // Translate offsets pointing at fast slots to their canonical location (e.g.
  // for roots, into the roots_table_).
  static int CanonicalizeRootRegisterOffset(Isolate* isolate, int offset);

 private:
  // Static layout definition.
  //
  // Note: The location of fields within IsolateData is significant. The
  // closer they are to the value of kRootRegister (i.e.: isolate_root()), the
  // cheaper it is to access them. See also: https://crbug.com/993264.
  // The recommended guideline is to put frequently-accessed fields close to
  // the beginning of IsolateData.
#define FIELDS(V)                                                      \
  ISOLATE_DATA_FIELDS(V)                                               \
  /* This padding aligns IsolateData size by 8 bytes. */               \
  V(kPaddingOffset,                                                    \
    8 + RoundUp<8>(static_cast<int>(kPaddingOffset)) - kPaddingOffset) \
  /* Total size. */                                                    \
  V(kSize, 0)

  DEFINE_FIELD_OFFSET_CONSTANTS(0, FIELDS)
#undef FIELDS

  Address fast_slots_[kNumFastIsolateDataSlots] = {};

  // Fields related to the system and JS stack. In particular, this contains
  // the stack limit used by stack checks in generated code.
  StackGuard stack_guard_;

  const Address cage_base_;

  // These fields are accessed through the API, offsets must be kept in sync
  // with v8::internal::Internals (in include/v8-internal.h) constants. The
  // layout consistency is verified in Isolate::CheckIsolateLayout() using
  // runtime checks.
  void* embedder_data_[Internals::kNumIsolateDataSlots] = {};

  // Used for implementation of LongTaskStats. Counts the number of potential
  // long tasks.
  size_t long_task_stats_counter_ = 0;

  RootsTable roots_table_;
  ExternalReferenceTable external_reference_table_;

  ThreadLocalTop thread_local_top_;

  // The entry points for builtins. This corresponds to
  // Code::InstructionStart() for each Code object in the builtins table below.
  // The entry table is in IsolateData for easy access through kRootRegister.
  Address builtin_entry_table_[Builtins::kBuiltinCount] = {};

  // The entries in this array are tagged pointers to Code objects.
  Address builtin_table_[Builtins::kBuiltinCount] = {};

  LinearAllocationArea new_allocation_info_;
  LinearAllocationArea old_allocation_info_;

#ifdef V8_EXTERNAL_CODE_SPACE
  Address builtin_code_data_container_table_[Builtins::kBuiltinCount] = {};
#endif

  // Table containing pointers to external objects.
#ifdef V8_HEAP_SANDBOX
  ExternalPointerTable external_pointer_table_;
#endif

  // Whether the SafeStackFrameIterator can successfully iterate the current
  // stack. Only valid values are 0 or 1.
  uint8_t stack_is_iterable_ = 1;

  // Ensure the size is 8-byte aligned in order to make alignment of the field
  // following the IsolateData field predictable. This solves the issue with
  // C++ compilers for 32-bit platforms which are not consistent at aligning
  // int64_t fields.
  // In order to avoid dealing with zero-size arrays the padding size is always
  // in the range [8, 15).
  STATIC_ASSERT(kPaddingOffsetEnd + 1 - kPaddingOffset >= 8);
  char padding_[kPaddingOffsetEnd + 1 - kPaddingOffset];

  V8_INLINE static void AssertPredictableLayout();

  friend class Isolate;
  friend class Heap;
  FRIEND_TEST(HeapTest, ExternalLimitDefault);
  FRIEND_TEST(HeapTest, ExternalLimitStaysAboveDefaultForExplicitHandling);
};

// IsolateData object must have "predictable" layout which does not change when
// cross-compiling to another platform. Otherwise there may be compatibility
// issues because of different compilers used for snapshot generator and
// actual V8 code.
void IsolateData::AssertPredictableLayout() {
  STATIC_ASSERT(std::is_standard_layout<RootsTable>::value);
  STATIC_ASSERT(std::is_standard_layout<ThreadLocalTop>::value);
  STATIC_ASSERT(std::is_standard_layout<ExternalReferenceTable>::value);
  STATIC_ASSERT(std::is_standard_layout<IsolateData>::value);
#define V(Offset, Size, Name) \
  STATIC_ASSERT(offsetof(IsolateData, Name##_) == Offset);
  ISOLATE_DATA_FIELDS(V)
#undef V
  STATIC_ASSERT(sizeof(IsolateData) == IsolateData::kSize);
}

#undef ISOLATE_DATA_FIELDS_HEAP_SANDBOX
#undef ISOLATE_DATA_FIELDS

}  // namespace internal
}  // namespace v8

#endif  // V8_EXECUTION_ISOLATE_DATA_H_
