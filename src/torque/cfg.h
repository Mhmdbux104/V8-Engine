// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_CFG_H_
#define V8_TORQUE_CFG_H_

#include <list>
#include <memory>
#include <unordered_map>
#include <vector>

#include "src/torque/ast.h"
#include "src/torque/instructions.h"
#include "src/torque/source-positions.h"
#include "src/torque/types.h"

namespace v8 {
namespace internal {
namespace torque {

class Block {
 public:
  explicit Block(size_t id, base::Optional<Stack<const Type*>> input_types)
      : input_types_(std::move(input_types)), id_(id) {
    DCHECK_LE(id, 10000000000);
  }
  void Add(Instruction instruction) {
    if (IsComplete())
      ReportError("Cannot add instruction after block terminator.");
    instructions_.push_back(std::move(instruction));
  }

  const Stack<const Type*>& InputTypes() const { return *input_types_; }

  void SetInputTypes(const Stack<const Type*>& input_types);

  bool HasInputTypes() const { return input_types_ != base::nullopt; }
  const std::vector<Instruction>& instructions() const { return instructions_; }
  bool IsComplete() const {
    return !instructions_.empty() && instructions_.back()->IsBlockTerminator();
  }
  bool Empty() const { return instructions_.empty(); }
  size_t id() const { return id_; }

 private:
  std::vector<Instruction> instructions_;
  base::Optional<Stack<const Type*>> input_types_;
  const size_t id_;
};

class ControlFlowGraph {
 public:
  explicit ControlFlowGraph(Stack<const Type*> input_types) {
    start_ = NewBlock(std::move(input_types));
    PlaceBlock(start_);
  }

  Block* NewBlock(base::Optional<Stack<const Type*>> input_types) {
    blocks_.emplace_back(next_block_id_++, std::move(input_types));
    return &blocks_.back();
  }
  void PlaceBlock(Block* block) { placed_blocks_.push_back(block); }
  Block* start() const { return start_; }
  base::Optional<Block*> end() const { return end_; }
  void set_end(Block* end) { end_ = end; }
  const NameAndType& Parameter(size_t i) const { return parameters_.at(i); }
  size_t AddParameter(std::string name, const Type* type) {
    parameters_.push_back(NameAndType{std::move(name), type});
    return parameters_.size() - 1;
  }
  void SetReturnType(const Type* t) {
    if (!return_type_) {
      return_type_ = t;
      return;
    }
    if (t != *return_type_) {
      ReportError("expected return type ", **return_type_, " instead of ", *t);
    }
  }
  const std::vector<Block*>& blocks() const { return placed_blocks_; }

 private:
  std::list<Block> blocks_;
  Block* start_;
  std::vector<Block*> placed_blocks_;
  base::Optional<Block*> end_;
  std::vector<NameAndType> parameters_;
  base::Optional<const Type*> return_type_;
  size_t next_block_id_ = 0;
};

class CfgAssembler {
 public:
  explicit CfgAssembler(Stack<const Type*> input_types)
      : current_stack_(std::move(input_types)), cfg_(current_stack_) {}

  const ControlFlowGraph& Result() {
    if (!CurrentBlockIsComplete()) {
      cfg_.set_end(current_block_);
    }
    return cfg_;
  }

  Block* NewBlock(
      base::Optional<Stack<const Type*>> input_types = base::nullopt) {
    return cfg_.NewBlock(std::move(input_types));
  }

  void Bind(Block* block) {
    DCHECK(current_block_->IsComplete());
    DCHECK(block->Empty());
    DCHECK(block->HasInputTypes());
    current_block_ = block;
    current_stack_ = block->InputTypes();
    cfg_.PlaceBlock(block);
  }

  bool CurrentBlockIsComplete() const { return current_block_->IsComplete(); }

  void Emit(Instruction instruction) {
    instruction.TypeInstruction(&current_stack_, &cfg_);
    current_block_->Add(std::move(instruction));
  }

  const Stack<const Type*>& CurrentStack() const { return current_stack_; }

  StackRange TopRange(size_t slot_count) const {
    return CurrentStack().TopRange(slot_count);
  }

  StackRange Goto(Block* block, size_t preseved_slots = 0) {
    if (block->HasInputTypes()) {
      DCHECK_GE(CurrentStack().Size(), block->InputTypes().Size());
      Emit(DropInstruction{CurrentStack().Size() - block->InputTypes().Size(),
                           preseved_slots});
    }
    StackRange preserved_slot_range = TopRange(preseved_slots);
    Emit(GotoInstruction{block});
    return preserved_slot_range;
  }
  void Branch(Block* if_true, Block* if_false) {
    Emit(BranchInstruction{if_true, if_false});
  }

  // Delte the specified range of slots, moving upper slots to fill the gap.
  void DropRange(StackRange range) {
    DCHECK_LE(range.end, current_stack_.AboveTop());
    if (range.Size() == 0) return;
    Emit(DropInstruction{range.Size(),
                         current_stack_.AboveTop().offset - range.end.offset});
  }

  void DropTo(BottomOffset new_level) {
    DropRange(StackRange{new_level, CurrentStack().AboveTop()});
  }

  StackRange Peek(StackRange range, base::Optional<const Type*> type) {
    TopOffset offset = CurrentStack().FromTop(range.begin);
    std::vector<const Type*> lowered_types;
    if (type) {
      lowered_types = LowerType(*type);
      DCHECK_EQ(lowered_types.size(), range.Size());
      for (size_t i = 0; i < range.Size(); ++i) {
        Emit(PeekInstruction{offset, lowered_types[i]});
      }
    } else {
      for (size_t i = 0; i < range.Size(); ++i) {
        Emit(PeekInstruction{offset, base::nullopt});
      }
    }
    return TopRange(range.Size());
  }

  void Poke(StackRange destination, StackRange origin,
            base::Optional<const Type*> type) {
    DCHECK_EQ(destination.Size(), origin.Size());
    TopOffset offset = CurrentStack().FromTop(destination.end - 1);
    std::vector<const Type*> lowered_types;
    if (type) {
      lowered_types = LowerType(*type);
      DCHECK_EQ(lowered_types.size(), origin.Size());
      for (intptr_t i = origin.Size() - 1; i >= 0; --i) {
        Emit(PokeInstruction{offset, lowered_types[i]});
      }
    } else {
      for (size_t i = 0; i < origin.Size(); ++i) {
        Emit(PokeInstruction{offset, base::nullopt});
      }
    }
  }

  void AddAndPushParameter(std::string name, const Type* type) {
    size_t index = cfg_.AddParameter(std::move(name), type);
    Emit(ParameterInstruction{index});
  }

  void Print(std::string s) {
    Emit(PrintConstantStringInstruction{std::move(s)});
  }

  void Unreachable() { Emit(DebugBreakInstruction{true}); }
  void DebugBreak() { Emit(DebugBreakInstruction{false}); }

 private:
  Stack<const Type*> current_stack_;
  ControlFlowGraph cfg_;
  Block* current_block_ = cfg_.start();
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_CFG_H_
