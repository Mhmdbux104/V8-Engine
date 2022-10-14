// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_MEMORY_OPTIMIZATION_H_
#define V8_COMPILER_TURBOSHAFT_MEMORY_OPTIMIZATION_H_

#include "src/builtins/builtins.h"
#include "src/codegen/external-reference.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/utils.h"

namespace v8 ::internal::compiler::turboshaft {

CallDescriptor* CreateAllocateBuiltinDescriptor(Zone* zone);

struct MemoryAnalyzer {
  Zone* phase_zone;
  const Graph& input_graph;
  MemoryAnalyzer(Zone* phase_zone, const Graph& input_graph)
      : phase_zone(phase_zone), input_graph(input_graph) {}

  struct BlockState {
    const AllocateOp* last_allocation = nullptr;
    base::Optional<uint32_t> reserved_size = base::nullopt;

    bool operator!=(const BlockState& other) {
      return last_allocation != other.last_allocation ||
             reserved_size != other.reserved_size;
    }
  };
  FixedSidetable<base::Optional<BlockState>, BlockIndex> block_states{
      input_graph.block_count(), phase_zone};
  ZoneUnorderedMap<const AllocateOp*, const AllocateOp*> folded_into{
      phase_zone};
  ZoneUnorderedSet<OpIndex> needs_no_write_barrier{phase_zone};
  ZoneUnorderedMap<const AllocateOp*, uint32_t> reserved_size{phase_zone};
  BlockIndex current_block = BlockIndex(0);
  BlockState state;

  bool NeedsNoWriteBarrier(const Operation& object) {
    if (ShouldSkipOptimizationStep()) return false;
    if (state.last_allocation == nullptr ||
        state.last_allocation->type != AllocationType::kYoung) {
      return false;
    }
    if (state.last_allocation == &object) {
      return true;
    }
    if (!object.Is<AllocateOp>()) return false;
    auto it = folded_into.find(&object.Cast<AllocateOp>());
    return it != folded_into.end() && it->second == state.last_allocation;
  }

  bool IsFoldedAllocation(OpIndex op) {
    return folded_into.count(input_graph.Get(op).TryCast<AllocateOp>());
  }

  base::Optional<uint32_t> ReservedSize(OpIndex alloc) {
    if (auto it =
            reserved_size.find(input_graph.Get(alloc).TryCast<AllocateOp>());
        it != reserved_size.end()) {
      return it->second;
    }
    return base::nullopt;
  }

  void Run();
  void Process(const Operation& op);
  void ProcessBlockTerminator(const Operation& op);
  void ProcessAllocation(const AllocateOp& alloc);
  void ProcessStore(OpIndex store, OpIndex object);
  void MergeState(const Block* successor);
};

template <class Base>
class MemoryOptimizationAssembler
    : public AssemblerInterface<MemoryOptimizationAssembler<Base>, Base> {
 public:
  using AssemblerInterface<MemoryOptimizationAssembler,
                           Base>::AssemblerInterface;
  void Analyze(const Graph& input_graph) {
    analyzer_.emplace(this->phase_zone(), input_graph);
    analyzer_->Run();
  }

  OpIndex ReduceStore(OpIndex base, OpIndex index, OpIndex value,
                      StoreOp::Kind kind, MemoryRepresentation stored_rep,
                      WriteBarrierKind write_barrier, int32_t offset,
                      uint8_t element_scale) {
    if (!ShouldSkipOptimizationStep() &&
        analyzer_->needs_no_write_barrier.count(this->CurrentOrigin())) {
      write_barrier = WriteBarrierKind::kNoWriteBarrier;
    }
    return Base::ReduceStore(base, index, value, kind, stored_rep,
                             write_barrier, offset, element_scale);
  }

  OpIndex ReduceAllocate(OpIndex size, AllocationType type,
                         AllowLargeObjects allow_large_objects) {
    DCHECK_EQ(type, any_of(AllocationType::kYoung, AllocationType::kOld));

    if (v8_flags.single_generation && type == AllocationType::kYoung) {
      type = AllocationType::kOld;
    }

    OpIndex top_address = this->ExternalConstant(
        type == AllocationType::kYoung
            ? ExternalReference::new_space_allocation_top_address(isolate_)
            : ExternalReference::old_space_allocation_top_address(isolate_));
    OpIndex top =
        this->LoadOffHeap(top_address, MemoryRepresentation::PointerSized());

    if (analyzer_->IsFoldedAllocation(this->CurrentOrigin())) {
      this->StoreOffHeap(top_address, this->PointerAdd(top, size),
                         MemoryRepresentation::PointerSized());
      return this->BitcastWordToTagged(
          this->PointerAdd(top, this->IntPtrConstant(kHeapObjectTag)));
    }

    OpIndex allocate_builtin;
    if (type == AllocationType::kYoung) {
      if (allow_large_objects == AllowLargeObjects::kTrue) {
        allocate_builtin =
            this->BuiltinCode(Builtin::kAllocateInYoungGeneration, isolate_);
      } else {
        allocate_builtin = this->BuiltinCode(
            Builtin::kAllocateRegularInYoungGeneration, isolate_);
      }
    } else {
      if (allow_large_objects == AllowLargeObjects::kTrue) {
        allocate_builtin =
            this->BuiltinCode(Builtin::kAllocateInOldGeneration, isolate_);
      } else {
        allocate_builtin = this->BuiltinCode(
            Builtin::kAllocateRegularInOldGeneration, isolate_);
      }
    }

    Block* call_runtime = this->NewBlock(Block::Kind::kMerge);
    call_runtime->SetDeferred(true);
    Block* done = this->NewBlock(Block::Kind::kMerge);

    OpIndex limit_address = this->ExternalConstant(
        type == AllocationType::kYoung
            ? ExternalReference::new_space_allocation_limit_address(isolate_)
            : ExternalReference::old_space_allocation_limit_address(isolate_));
    OpIndex limit =
        this->LoadOffHeap(limit_address, MemoryRepresentation::PointerSized());

    OpIndex reservation_size;
    if (auto c = analyzer_->ReservedSize(this->CurrentOrigin())) {
      reservation_size = this->UintPtrConstant(*c);
    } else {
      reservation_size = size;
    }
    // Check if we can do bump pointer allocation here.
    bool bump_pointer_possible = true;
    if (allow_large_objects == AllowLargeObjects::kTrue) {
      bump_pointer_possible &= this->GotoIfNot(
          this->UintPtrLessThan(
              size, this->IntPtrConstant(kMaxRegularHeapObjectSize)),
          call_runtime);
    }
    if (bump_pointer_possible) {
      this->Branch(
          this->UintPtrLessThan(this->PointerAdd(top, reservation_size), limit),
          done, call_runtime);
    }

    // Call the runtime if bump pointer area exhausted.
    this->Bind(call_runtime);
    OpIndex allocated = this->Call(allocate_builtin, {reservation_size},
                                   AllocateBuiltinDescriptor());
    allocated = this->PointerSub(this->BitcastTaggedToWord(allocated),
                                 this->IntPtrConstant(kHeapObjectTag));
    this->Goto(done);

    this->Bind(done);
    top = bump_pointer_possible
              ? this->Phi({top, allocated}, WordRepresentation::PointerSized())
              : allocated;
    // Compute the new top and write it back.
    this->StoreOffHeap(top_address, this->PointerAdd(top, size),
                       MemoryRepresentation::PointerSized());
    return this->BitcastWordToTagged(
        this->PointerAdd(top, this->IntPtrConstant(kHeapObjectTag)));
  }

  OpIndex ReduceDecodeExternalPointer(OpIndex handle, ExternalPointerTag tag) {
    DCHECK(IsSandboxedExternalPointerType(tag));
#ifdef V8_ENABLE_SANDBOX
    // Decode loaded external pointer.
    //
    // Here we access the external pointer table through an ExternalReference.
    // Alternatively, we could also hardcode the address of the table since it
    // is never reallocated. However, in that case we must be able to guarantee
    // that the generated code is never executed under a different Isolate, as
    // that would allow access to external objects from different Isolates. It
    // also would break if the code is serialized/deserialized at some point.
    OpIndex table_address =
        IsSharedExternalPointerType(tag)
            ? this->LoadOffHeap(
                  this->ExternalConstant(
                      ExternalReference::
                          shared_external_pointer_table_address_address(
                              isolate_)),
                  MemoryRepresentation::PointerSized())
            : this->ExternalConstant(
                  ExternalReference::external_pointer_table_address(isolate_));
    OpIndex table = this->LoadOffHeap(
        table_address, Internals::kExternalPointerTableBufferOffset,
        MemoryRepresentation::PointerSized());
    OpIndex index = this->ShiftRightLogical(handle, kExternalPointerIndexShift,
                                            WordRepresentation::Word32());
    OpIndex pointer =
        this->LoadOffHeap(table, this->ChangeUint32ToUint64(index), 0,
                          MemoryRepresentation::PointerSized());
    pointer = this->Word64BitwiseAnd(pointer, this->Word64Constant(~tag));
    return pointer;
#else   // V8_ENABLE_SANDBOX
    UNREACHABLE();
#endif  // V8_ENABLE_SANDBOX
  }

  void SetIsolate(Isolate* isolate) {
    DCHECK_NULL(isolate_);
    isolate_ = isolate;
  }

 private:
  base::Optional<MemoryAnalyzer> analyzer_;
  Isolate* isolate_ = nullptr;
  CallDescriptor* allocate_builtin_descriptor_ = nullptr;

  CallDescriptor* AllocateBuiltinDescriptor() {
    if (allocate_builtin_descriptor_ == nullptr) {
      allocate_builtin_descriptor_ =
          CreateAllocateBuiltinDescriptor(this->graph().graph_zone());
    }
    return allocate_builtin_descriptor_;
  }
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_MEMORY_OPTIMIZATION_H_
