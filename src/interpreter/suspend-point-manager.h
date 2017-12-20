// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTERPRETER_SUSPEND_POINT_MANAGER_H_
#define V8_INTERPRETER_SUSPEND_POINT_MANAGER_H_

#include "src/interpreter/bytecode-array-builder.h"
#include "src/interpreter/bytecode-jump-table.h"

#include "src/zone/zone-containers.h"

namespace v8 {
namespace internal {
namespace interpreter {

// Used to keep track of the suspend id.
class SuspendPointManager final : public ZoneObject {
 public:
  // Represents a block of suspend points, which have a separate jump table.
  // This is a scoped class which restores the creating manager's state when
  // it is destructed.
  class SuspendPointBlock {
   public:
    SuspendPointBlock() : suspend_point_manager_(nullptr) {}

    ~SuspendPointBlock() {
      if (suspend_point_manager_ == nullptr) return;

      suspend_point_manager_->current_jump_table_ = parent_jump_table_;

      DCHECK_LE(suspend_point_manager_->current_suspend_id_, end_suspend_id_);
      suspend_point_manager_->current_suspend_id_ = end_suspend_id_;
    }

    SuspendPointBlock(SuspendPointBlock&& other)
        : suspend_point_manager_(other.suspend_point_manager_),
          parent_jump_table_(other.parent_jump_table_),
          end_suspend_id_(other.end_suspend_id_) {
      other.suspend_point_manager_ = nullptr;
    }

    SuspendPointBlock& operator=(SuspendPointBlock&& other) {
      suspend_point_manager_ = other.suspend_point_manager_;
      parent_jump_table_ = other.parent_jump_table_;
      end_suspend_id_ = other.end_suspend_id_;

      other.suspend_point_manager_ = nullptr;

      return *this;
    }

   private:
    friend class SuspendPointManager;

    SuspendPointBlock(SuspendPointManager* suspend_point_manager,
                      BytecodeJumpTable* parent_jump_table, int end_suspend_id)
        : suspend_point_manager_(suspend_point_manager),
          parent_jump_table_(parent_jump_table),
          end_suspend_id_(end_suspend_id) {}

    SuspendPointManager* suspend_point_manager_;
    BytecodeJumpTable* parent_jump_table_;
    int end_suspend_id_;

    DISALLOW_COPY_AND_ASSIGN(SuspendPointBlock);
  };

  SuspendPointManager(BytecodeArrayBuilder* builder, int total_suspend_count)
      : builder_(builder), current_suspend_id_(0) {
    current_jump_table_ = builder_->AllocateJumpTable(total_suspend_count, 0);
  }

  void BuildSwitchOnGeneratorState() {
    builder_->SwitchOnSmiNoFeedback(current_jump_table_);
  }

  bool IsFirstSuspend() const { return current_suspend_id_ == 0; }

  int GetNextSuspendId() { return current_suspend_id_++; }

  void BindSuspendId(int suspend_id) {
    builder_->Bind(current_jump_table_, suspend_id);
  }

  // Bind a block of suspend points in preperation for entering a new
  // SuspendPointBlock
  void BindBeforeBlockEntry(int suspend_count) {
    DCHECK_GT(suspend_count, 0);

    // Bind all the suspend points that are inside the loop to be at the loop
    // header, but do not increment the actual current suspend id.
    for (int id = current_suspend_id_; id < current_suspend_id_ + suspend_count;
         ++id) {
      builder_->Bind(current_jump_table_, id);
    }
  }

  SuspendPointBlock StartNewBlock(int suspend_count) {
    DCHECK_GT(suspend_count, 0);

    // Create a new jump table, after the loop header, for only the suspend
    // points that are inside the loop.
    BytecodeJumpTable* parent_generator_jump_table_ = current_jump_table_;
    current_jump_table_ =
        builder_->AllocateJumpTable(suspend_count, current_suspend_id_);

    return SuspendPointBlock(this, parent_generator_jump_table_,
                             current_suspend_id_ + suspend_count);
  }

 private:
  friend class SuspendPointBlock;

  BytecodeArrayBuilder* builder_;
  BytecodeJumpTable* current_jump_table_;
  int current_suspend_id_;
};

}  // namespace interpreter
}  // namespace internal
}  // namespace v8

#endif  // V8_INTERPRETER_SUSPEND_POINT_MANAGER_H_
