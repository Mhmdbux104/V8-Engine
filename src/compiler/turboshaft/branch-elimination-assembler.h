// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_BRANCH_ELIMINATION_ASSEMBLER_H_
#define V8_COMPILER_TURBOSHAFT_BRANCH_ELIMINATION_ASSEMBLER_H_

#include "src/base/bits.h"
#include "src/base/optional.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/fast-hash.h"

namespace v8::internal::compiler::turboshaft {

template <class Key, class Value>
class FIFOHashMap {
  // A hash map whose interface offers Push/Pop/Top/Get/Contains, where Pop
  // removes the last inserted entry, Top returns the last inserted entry, Push
  // adds a new entry, Get returns the value associated to a key and Contains
  // checks if a key is present.
  // The map does not supported duplicated keys.

 public:
  explicit FIFOHashMap(Zone* zone, uint32_t initial_capacity = 64)
      : last_inserted_(nullptr),
        mask_(initial_capacity - 1),
        entry_count_(0),
        table_(zone, Entry{0, Key(), Value(), nullptr}, initial_capacity),
        zone_(zone) {
    // {initial_capacity} should be a power of 2, so that we can compute offset
    // in {table_} with a mask rather than a modulo.
    DCHECK_EQ(base::bits::CountPopulation(initial_capacity), 1);
  }
  void Push(Key key, Value value);
  void Pop();
  Value Top();
  base::Optional<Value> Get(Key key);
  bool Contains(Key key);

 private:
  struct Entry {
    intptr_t hash;
    Key key;
    Value value;
    Entry* prev;
  };

  void ResizeIfNeeded();
  Entry* InsertEntry(Entry entry);
  size_t NextEntryIndex(size_t index) { return (index + 1) & mask_; }

  size_t ComputeHash(Key key) {
    size_t hash = fast_hash<Key>()(key);
    return V8_UNLIKELY(hash == 0) ? 1 : hash;
  }

  Entry* last_inserted_;
  size_t mask_;
  size_t entry_count_;
  ZoneVector<Entry> table_;

  Zone* zone_;

  static constexpr double kNeedResizePercentage = 0.75;
  static constexpr int kGrowthFactor = 2;
};

template <class Base>
class BranchEliminationAssembler final
    : public AssemblerInterface<BranchEliminationAssembler<Base>, Base> {
  // # General overview
  //
  // BranchEliminationAssembler optimizes branches in two ways:
  //
  //   1- When a branch is nested in another branch and uses the same condition,
  //     then we can get rid of this branch and keep only the correct target.
  //     For instance:
  //
  //         if (cond) {
  //              if (cond) print("B1");
  //              else print("B2");
  //         } else {
  //              if (cond) print("B3");
  //              else print("B4");
  //         }
  //
  //     Will be simplified to:
  //
  //         if (cond) {
  //              print("B1");
  //         } else {
  //              print("B4");
  //         }
  //
  //     Because the 1st nested "if (cond)" is always true, and the 2nd is
  //     always false.
  //
  //     Or, if you prefer a more graph-oriented visual representation:
  //
  //           condition                             condition
  //           |   |   |                                 |
  //       -----   |   ------                            |
  //       |       |        |                            |
  //       |       v        |                            v
  //       |     branch     |                         branch
  //       |     /     \    |                          /   \
  //       |    /       \   |                         /     \
  //       v   /         \  v         becomes        v       v
  //       branch      branch         ======>       B1       B4
  //        /  \        /  \
  //       /    \      /    \
  //      B1     B2   B3     B4
  //
  //
  //   2- When 2 consecutive branches (where the 2nd one is after the merging of
  //     the 1st one) have the same condition, we can pull up the 2nd branch to
  //     get rid of the merge of the 1st branch and the branch of the 2nd
  //     branch. For instance:
  //
  //         if (cond) {
  //             B1;
  //         } else {
  //             B2;
  //         }
  //         B3;
  //         if (cond) {
  //             B4;
  //         } else {
  //             B5;
  //         }
  //
  //     Will be simplified to:
  //
  //         if (cond) {
  //             B1;
  //             B3;
  //             B4;
  //         } else {
  //             B2;
  //             B3;
  //             B5;
  //         }
  //
  //     Or, if you prefer a more graph-oriented visual representation:
  //
  //           condition                          condition
  //           |     |                                |
  //     -------     |                                |
  //     |           v                                v
  //     |        branch                           branch
  //     |         /  \                              /  \
  //     |        /    \                            /    \
  //     |       B1    B2                          B1    B2
  //     |        \    /                           |     |
  //     |         \  /          becomes           |     |
  //     |        merge          ======>           B3    B3
  //     \          /                              |     |
  //      \        /                               |     |
  //       \      /                                B4    B5
  //          B3                                    \    /
  //          |                                      \  /
  //          |                                      merge
  //        branch
  //         /  \
  //        /    \
  //       B4    B5
  //        \    /
  //         \  /
  //        merge2
  //
  //
  // # Technical overview of the implementation
  //
  // We iterate the graph in dominator order, and maintain a hash map of
  // conditions with a resolved value along the current path. For instance, if
  // we have:
  //     if (c) { B1 } else { B2 }
  // when iterating B1, we'll know that |c| is true, while when iterating
  // over B2, we'll know that |c| is false.
  // When reaching a Branch, we'll insert the condition in the hash map, while
  // when reaching a Merge, we'll remove it.
  //
  // Then, the 1st optimization (nested branches with the same condition) is
  // trivial: we just look in the hashmap if the condition is known, and only
  // generate the right branch target without generating the branch itself.
  //
  // For the 2nd optimization, when generating a Goto, we check if the
  // destination block ends with a branch with a known condition that isn't
  // known anymore upon reaching the destination block (which implies that the
  // destination block is a merge). If that's the case, then we copy the
  // destination block and end it with a Goto to the correct target rather than
  // a Branch.

 public:
  BranchEliminationAssembler(Graph* graph, Zone* phase_zone)
      : AssemblerInterface<BranchEliminationAssembler, Base>(graph, phase_zone),
        known_conditions_(phase_zone, graph->DominatorTreeDepth() * 2),
        current_depth_(0) {}

  void EnterBlock(const Block& block) {
    int new_depth = block.Depth();
    DCHECK_IMPLIES(current_depth_ == 0, new_depth != 0);
    DCHECK_LE(new_depth, current_depth_ + 1);
    while (current_depth_ >= new_depth) {
      // TODO(dm): Clear level.
    }
    current_depth_ = new_depth;
  }

 private:
  int current_depth_;
  FIFOHashMap<OpIndex, uint32_t> known_conditions_;
};

template <class Key, class Value>
typename FIFOHashMap<Key, Value>::Entry* FIFOHashMap<Key, Value>::InsertEntry(
    Entry entry) {
  size_t hash = entry.hash;
  size_t start_index = hash & mask_;
  for (size_t i = start_index;; i = NextEntryIndex(i)) {
    if (table_[i]->hash == 0) {
      // Found a free entry
      table_[i] = entry;
      return &table_[i];
    }
    // Making sure that keys are unique.
    DCHECK_NE(table_[i]->key, entry->key);
  }
}

template <class Key, class Value>
void FIFOHashMap<Key, Value>::Push(Key key, Value value) {
  ResizeIfNeeded();
  size_t hash = ComputeHash(key);
  Entry* entry = InsertEntry(Entry{hash, key, value, last_inserted_});
  last_inserted_ = entry;
}

template <class Key, class Value>
void FIFOHashMap<Key, Value>::Pop() {
  DCHECK_NE(last_inserted_, nullptr);
  Entry* previous_last_inserted_ = last_inserted_->prev;
  *last_inserted_ = Entry{0, Key(), Value(), nullptr};
  last_inserted_ = previous_last_inserted_;
}

template <class Key, class Value>
Value FIFOHashMap<Key, Value>::Top() {
  return last_inserted_->value;
}

template <class Key, class Value>
base::Optional<Value> FIFOHashMap<Key, Value>::Get(Key key) {
  size_t hash = ComputeHash(key);
  size_t start_index = hash & mask_;
  for (size_t i = start_index;; i = NextEntryIndex(i)) {
    if (table_[i]->hash == 0) {
      return base::nullopt;
    } else if (table_[i]->hash == hash && table_[i]->key == key) {
      return table_[i]->value;
    }
  }
}

template <class Key, class Value>
bool FIFOHashMap<Key, Value>::Contains(Key key) {
  return Get(key).has_value();
}

template <class Key, class Value>
void FIFOHashMap<Key, Value>::ResizeIfNeeded() {
  if (table_.size() * kNeedResizePercentage > entry_count_) return;
  ZoneVector<Entry> old_table = table_;
  ZoneVector<Entry> table_ =
      zone_->NewVector<Entry>(table_.size() * 2, Entry());
  mask_ = table_.size() - 1;
  DCHECK_EQ(base::bits::CountPopulation(mask_),
            sizeof(mask_) * 8 - base::bits::CountLeadingZeros(mask_));
  // Copying data from old table_ to new one.
  for (size_t i = 0; i < old_table.size(); i++) {
    if (old_table[i].hash != 0) {
      Entry* new_entry = InsertEntry(old_table[i]);
      // Storing a forward pointer to the new entry in the hash field, in order
      // to later update the {last_inserted_} linked list.
      old_table[i].hash = static_cast<intptr_t>(new_entry);
    }
  }
  // Updating the {last_inserted_} linked list
  for (Entry** entry = &last_inserted_; *entry != nullptr;) {
    *entry = static_cast<Entry*>((*entry)->hash);
    entry = &((*entry)->prev);
  }
}

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_BRANCH_ELIMINATION_ASSEMBLER_H_
