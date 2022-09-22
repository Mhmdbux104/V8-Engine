// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_MEMORY_OPTIMIZATION_H_
#define V8_COMPILER_TURBOSHAFT_MEMORY_OPTIMIZATION_H_

#include "src/builtins/builtins.h"
#include "src/codegen/external-reference.h"
#include "src/compiler/turboshaft/assembler.h"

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

  void Run() {
    block_states[current_block] = BlockState{};
    BlockIndex end = BlockIndex(input_graph.block_count());
    while (current_block < end) {
      state = *block_states[current_block];
      auto operations_range =
          input_graph.operations(input_graph.Get(current_block));
      // Set the next block index here already, to allow it to be changed if
      // needed.
      current_block = BlockIndex(current_block.id() + 1);
      for (const Operation& op : operations_range) {
        Process(op);
      }
    }
  }

  void Process(const Operation& op) {
    if (auto* alloc = op.TryCast<AllocateOp>()) {
      ProcessAllocation(*alloc);
    } else if (auto* store = op.TryCast<StoreOp>()) {
      ProcessStore(input_graph.Index(op), store->base());
    } else if (auto* store = op.TryCast<IndexedStoreOp>()) {
      ProcessStore(input_graph.Index(op), store->base());
    } else if (op.properties().can_allocate) {
      state = BlockState();
    }
    if (op.properties().is_block_terminator) {
      ProcessBlockTerminator(op);
    }
  }

  void ProcessBlockTerminator(const Operation& op) {
    if (auto* goto_op = op.TryCast<GotoOp>()) {
      if (input_graph.IsLoopBackedge(*goto_op)) {
        base::Optional<BlockState>& target_state =
            block_states[goto_op->destination->index()];
        BlockState old_state = *target_state;
        MergeState(goto_op->destination);
        if (old_state != *target_state) {
          if (old_state.last_allocation == target_state->last_allocation) {
            // We are trying to fold allocations inside of the loop into an
            // allocation before the loop. Since this leads to unbounded
            // allocation size, this cannot work.
            target_state->reserved_size = base::nullopt;
          }
          // Redo the analysis from the beginning of the loop.
          current_block = goto_op->destination->index();
        }
        return;
      }
    }
    for (Block* successor : SuccessorBlocks(op)) {
      MergeState(successor);
    }
  }

  void ProcessAllocation(const AllocateOp& alloc) {
    base::Optional<uint64_t> new_size;
    if (auto* size = input_graph.Get(alloc.size()).TryCast<ConstantOp>()) {
      new_size = size->integral();
    }
    if (state.last_allocation && new_size.has_value() &&
        state.reserved_size.has_value() &&
        alloc.type == state.last_allocation->type &&
        *new_size <= kMaxRegularHeapObjectSize - *state.reserved_size) {
      state.reserved_size =
          static_cast<uint32_t>(*state.reserved_size + *new_size);
      folded_into[&alloc] = state.last_allocation;
      uint32_t& max_reserved_size = reserved_size[state.last_allocation];
      max_reserved_size = std::max(max_reserved_size, *state.reserved_size);
      return;
    }
    state.last_allocation = &alloc;
    state.reserved_size = base::nullopt;
    if (new_size.has_value() && *new_size <= kMaxRegularHeapObjectSize) {
      state.reserved_size = static_cast<uint32_t>(*new_size);
    }
    reserved_size.erase(&alloc);
    folded_into.erase(&alloc);
  }

  bool NeedsNoWriteBarrier(const Operation& object) {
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

  void ProcessStore(OpIndex store, OpIndex object) {
    if (NeedsNoWriteBarrier(input_graph.Get(object))) {
      needs_no_write_barrier.insert(store);
    } else {
      needs_no_write_barrier.erase(store);
    }
  }

  void MergeState(const Block* successor) {
    base::Optional<BlockState>& target_state = block_states[successor->index()];
    if (!target_state.has_value()) {
      target_state = state;
      return;
    }
    if (target_state->last_allocation != state.last_allocation) {
      target_state = BlockState();
      return;
    }
    if (target_state->reserved_size.has_value() &&
        state.reserved_size.has_value()) {
      target_state->reserved_size =
          std::max(*target_state->reserved_size, *state.reserved_size);
    } else {
      target_state->reserved_size = base::nullopt;
    }
  }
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

  OpIndex IndexedStore(OpIndex base, OpIndex index, OpIndex value,
                       IndexedStoreOp::Kind kind,
                       MemoryRepresentation stored_rep,
                       WriteBarrierKind write_barrier, int32_t offset,
                       uint8_t element_scale) {
    if (!ShouldSkipOptimizationStep() &&
        analyzer_->needs_no_write_barrier.count(this->CurrentOrigin())) {
      write_barrier = WriteBarrierKind::kNoWriteBarrier;
    }
    return Base::IndexedStore(base, index, value, kind, stored_rep,
                              write_barrier, offset, element_scale);
  }

  OpIndex Store(OpIndex base, OpIndex value, StoreOp::Kind kind,
                MemoryRepresentation stored_rep, WriteBarrierKind write_barrier,
                int32_t offset) {
    if (!ShouldSkipOptimizationStep() &&
        analyzer_->needs_no_write_barrier.count(this->CurrentOrigin())) {
      write_barrier = WriteBarrierKind::kNoWriteBarrier;
    }
    return Base::Store(base, value, kind, stored_rep, write_barrier, offset);
  }

  OpIndex Allocate(OpIndex size, AllocationType type,
                   AllowLargeObjects allow_large_objects) {
    DCHECK_EQ(type, any_of(AllocationType::kYoung, AllocationType::kOld));

    if (FLAG_single_generation && type == AllocationType::kYoung) {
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
      return this->BitcastPointerToTagged(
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
    allocated = this->PointerSub(this->BitcastTaggedToPointer(allocated),
                                 this->IntPtrConstant(kHeapObjectTag));
    this->Goto(done);

    this->Bind(done);
    top = bump_pointer_possible
              ? this->Phi({top, allocated}, WordRepresentation::PointerSized())
              : allocated;
    // Compute the new top and write it back.
    this->StoreOffHeap(top_address, this->PointerAdd(top, size),
                       MemoryRepresentation::PointerSized());
    return this->BitcastPointerToTagged(
        this->PointerAdd(top, this->IntPtrConstant(kHeapObjectTag)));
  }

  OpIndex DecodeExternalPointer(OpIndex handle, ExternalPointerTag tag) {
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
                              isolate())),
                  MemoryRepresentation::PointerSized())
            : this->ExternalConstant(
                  ExternalReference::external_pointer_table_address(isolate()));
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

  CallDescriptor* AllocateBuiltinDescriptor() {
    if (allocate_builtin_descriptor_ == nullptr) {
      allocate_builtin_descriptor_ =
          CreateAllocateBuiltinDescriptor(this->graph().graph_zone());
    }
    return allocate_builtin_descriptor_;
  }

  void SetIsolate(Isolate* isolate) {
    DCHECK_NULL(isolate_);
    isolate_ = isolate;
  }

 private:
  base::Optional<MemoryAnalyzer> analyzer_;
  Isolate* isolate_ = nullptr;
  CallDescriptor* allocate_builtin_descriptor_ = nullptr;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_MEMORY_OPTIMIZATION_H_
