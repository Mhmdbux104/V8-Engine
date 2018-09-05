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
      : input_types_(std::move(input_types)), id_(id) {}
  void Add(Instruction instruction) {
    if (IsComplete())
      ReportError("Cannot add instruction after block terminator.");
    instructions_.push_back(std::move(instruction));
  }

  const Stack<const Type*>& InputTypes() const { return *input_types_; }

  void SetInputTypes(const Stack<const Type*>& input_types) {
    if (!input_types_) {
      input_types_ = input_types;
    } else if (*input_types_ != input_types) {
      ReportError("incompatible types at branch");
    }
  }
  void SetInputTypes(Stack<const Type*>&& input_types) {
    if (!input_types_) {
      input_types_ = std::move(input_types);
    } else if (*input_types_ != input_types) {
      ReportError("incompatible types at branch");
    }
  }

  bool HasInputTypes() const { return input_types_ != base::nullopt; }
  const std::vector<Instruction>& instructions() const { return instructions_; }
  bool IsComplete() const {
    return !instructions_.empty() && instructions_.back()->IsBlockTerminator();
  }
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
  }

  Block* NewBlock(base::Optional<Stack<const Type*>> input_types) {
    blocks_.emplace_back(next_block_id_++, std::move(input_types));
    return &blocks_.back();
  }
  Block* start() const { return start_; }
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
  const std::list<Block>& blocks() const { return blocks_; }

  void DeleteUnreachableBlocks();

 private:
  std::list<Block> blocks_;
  Block* start_;
  std::vector<NameAndType> parameters_;
  base::Optional<const Type*> return_type_;
  size_t next_block_id_;
};

class CfgAssembler {
 public:
  explicit CfgAssembler(Stack<const Type*> input_types)
      : current_stack_(std::move(input_types)), cfg_(current_stack_) {}

  Block* NewBlock(
      base::Optional<Stack<const Type*>> input_types = base::nullopt) {
    return cfg_.NewBlock(std::move(input_types));
  }

  bool TryBind(Block* block) {
    DCHECK(current_block_->IsComplete());
    if (!block->HasInputTypes()) return false;
    current_block_ = block;
    current_stack_ = block->InputTypes();
    return true;
  }
  void Bind(Block* block) {
    if (!TryBind(block)) {
      ReportError("could not infer input types of block");
    }
  }

  bool CurrentBlockIsComplete() const { return current_block_->IsComplete(); }

  void Emit(Instruction instruction) {
    instruction.TypeInstruction(&current_stack_);
    current_block_->Add(std::move(instruction));
  }

  const Stack<const Type*>& CurrentStack() const { return current_stack_; }

  void Goto(Block* block) { Emit(GotoInstruction{block}); }
  void Branch(Block* if_true, Block* if_false) {
    Emit(BranchInstruction{if_true, if_false});
  }

  // Delte the specified range of slots, moving upper slots to fill the gap.
  void DropRange(BottomOffset from, BottomOffset to) {
    if (from.offset == to.offset) return;
    Emit(DropInstruction{to.offset - from.offset,
                         current_stack_.AboveTop().offset - to.offset});
  }

  void DropTo(BottomOffset new_level) {
    DropRange(new_level, CurrentStack().AboveTop());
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
