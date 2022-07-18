// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_VALUE_NUMBERING_ASSEMBLER_H_
#define V8_COMPILER_TURBOSHAFT_VALUE_NUMBERING_ASSEMBLER_H_

#include "src/base/logging.h"
#include "src/base/vector.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/utils/utils.h"
#include "src/zone/zone-containers.h"

namespace v8 {
namespace internal {
namespace compiler {
namespace turboshaft {

// Value numbering removes redundant nodes from the graph. A simple example
// could be:
//
//   x = a + b
//   y = a + b
//   z = x * y
//
// Is simplified to
//
//   x = a + b
//   z = x * x
//
// It works by storing previously seen nodes in a hashmap, and when visiting a
// new node, we check to see if it's already in the hashmap. If yes, then we
// return the old node. If not, then we keep the new one (and add it into the
// hashmap). A high-level pseudo-code would be:
//
//   def VisitOp(op):
//     if op in hashmap:
//        return hashmap.get(op)
//     else:
//        hashmap.add(op)
//        return op
//
// We implemented our own hashmap (to have more control, it should become
// clearer why by the end of this explanation). When there is a collision, we
// look at the next index (and the next one if there is yet another collision,
// etc). While not the fastest approach, it has the advantage of not requiring
// any dynamic memory allocation (besides the initial table, and the resizing).
//
// For the approach describe above (the pseudocode and the paragraph before it)
// to be correct, a node should only be replaced by a node defined in blocks
// that dominate the current block. Thus, this assembler should only be used
// with OptimizationPhases that iterate the graph in VisitOrder::kDominator
// order. Then, when going down the dominator tree, we add nodes to the hashmap,
// and when going back up the dominator tree, we remove nodes from the hashmap.
//
// In order to efficiently remove all the nodes of a given block from the
// hashmap, we maintain a linked-list of hashmap entries per block (this way, we
// don't have to iterate the wole hashmap). Note that, in practice, we think in
// terms of "depth" rather than "block", and we thus have one linked-list per
// depth of the dominator tree. The heads of those linked lists are stored in
// the vector {depths_heads_}. The linked lists are then implemented in-place in
// the hashtable entries, thanks to the `depth_neighboring_entry` fied of the
// `Entry` structure.
//
// To remove all of the entries from a given linked list, we iterate the entries
// in the linked list, setting all of their `hash` field to 0 (we prevent hashes
// from being equal to 0, in order to detect empty entries: their hash is 0).
// However, we can't completely clear those entries, because some collisions
// might be resolved further. Consider for instance:
//
//    -----+--------+--------+--------+-----
//     ... |   e1   |   e2   |   e3   | ...
//    -----+--------+--------+--------+-----
//
// Where e1, e2 and e3 all have the same hash (remember that we resolve
// collisions by putting stuff in the next free slot). If we remove e2, then
// we'd get:
//
//    -----+--------+--------+--------+-----
//     ... |   e1   |  null  |   e3   | ...
//    -----+--------+--------+--------+-----
//
// If we now search for e3, we'll start by inspecting e1 (because e3 should be
// where e1 is, if it was not for the collision). Then, we'll move on to the
// next, slot, see that it's empty, and conclude that e3 isn't in the table.
// To avoid this issue, instead of completely emptying entries that we remove,
// we set their `depth_neighboring_entry` to a special value (called `filler_`):
//
//    -----+--------+--------+--------+-----
//     ... |   e1   | filler |   e3   | ...
//    -----+--------+--------+--------+-----
//
// When we see this value in an entry, we know that colliding entries could be
// past it, but we also know that we can reuse the entry.
// Before marking an entry as "filler", we check the next one: if it's null,
// then the current entry can be set to null as well, and previous fillers can
// also be set to null. Expanding the example above, consider that after e3, the
// next slot contains null:
//
//    -----+--------+--------+--------+--------+-----
//     ... |   e1   | filler |   e3   |  null  | ...
//    -----+--------+--------+--------+--------+-----
//
// If we remove e3, we can set it to null instead of filler, and set the
// preceding filler to null also:
//
//    -----+--------+--------+--------+--------+-----
//     ... |   e1   |  null  |  null  |  null  | ...
//    -----+--------+--------+--------+--------+-----
//
// (note that in the diagrams above, "null" means "an entry wose hash field is 0
// and depth_neighboring_entry is nullptr", and "filler" means "an entry wose
// hash field is 0 and depth_neighboring_entry is &filler_")

class ValueNumberingAssembler : public Assembler {
  using Base = Assembler;

  // TODO(dmercadier): use a separate hash for PhiOp, in order to get rid of
  // this `same_blobk_only` logic and the `block` field of `Entry`.

  // TODO(dmercadier): it would be nice to have a DCHECK making sure that the
  // OptimizationPhase is iterating the graph in VisitOrder::kDominator order.

 public:
  ValueNumberingAssembler(Graph* graph, Zone* phase_zone)
      : Assembler(graph, phase_zone), depths_heads_(phase_zone) {
    table_ = phase_zone->NewVector<Entry>(
        base::bits::RoundUpToPowerOfTwo(
            std::max<size_t>(128, graph->op_id_capacity() / 2)),
        Entry());
    entry_count_ = 0;
    mask_ = table_.size() - 1;
    current_depth_ = -1;
  }

#define EMIT_OP(Name)                                    \
  template <class... Args>                               \
  OpIndex Name(Args... args) {                           \
    OpIndex next_index = graph().next_operation_index(); \
    USE(next_index);                                     \
    OpIndex result = Base::Name(args...);                \
    DCHECK_EQ(next_index, result);                       \
    return AddOrFind<Name##Op>(result);                  \
  }
  TURBOSHAFT_OPERATION_LIST(EMIT_OP)
#undef EMIT_OP

  void EnterBlock(const Block& block) {
    int new_depth = block.Depth();
    DCHECK_LE(new_depth, current_depth_ + 1);
    if (new_depth <= current_depth_) {
      while (current_depth_-- >= new_depth) {
        ClearCurrentDepthEntries();
      }
    }
    current_depth_ = new_depth;
    depths_heads_.push_back(nullptr);
  }

 private:
  struct Entry {
    OpIndex value;
    size_t hash = 0;
    BlockIndex block;
    Entry* depth_neighboring_entry = nullptr;
  };

  template <class Op>
  OpIndex AddOrFind(OpIndex op_idx) {
    if constexpr (!Op::properties.is_pure ||
                  std::is_same<Op, PendingLoopPhiOp>::value) {
      return op_idx;
    }
    RehashIfNeeded();

    const Op& op = graph().Get(op_idx).Cast<Op>();
    constexpr bool same_block_only = std::is_same<Op, PhiOp>::value;
    size_t hash = ComputeHash<same_block_only>(op);
    Entry* first_free_entry = nullptr;
    size_t start_index = hash & mask_;
    for (size_t i = start_index;; i = NextEntryIndex(i)) {
      Entry& entry = table_[i];
      if (entry.hash == 0 && first_free_entry == nullptr) {
        // Remember that we prevent hash 0 from ever being used. An entry with
        // hash 0 is thus unused (and its `depth_neighboring_entry` field should
        // be nullptr or filler_) and can be used to store this new Op if
        // needed.
        DCHECK(entry.depth_neighboring_entry == &filler_ ||
               entry.depth_neighboring_entry == nullptr);
        first_free_entry = &table_[i];
      }
      if (entry.hash == 0 && entry.depth_neighboring_entry == nullptr) {
        break;
      }
      if (entry.hash == hash) {
        const Operation& entry_op = graph().Get(entry.value);
        if (entry_op.Is<Op>() &&
            (!same_block_only || entry.block == current_block()->index()) &&
            entry_op.Cast<Op>() == op) {
          graph().RemoveLast();
          return entry.value;
        }
      }
      // Making sure that we don't have an infinite loop.
      DCHECK_NE(start_index, NextEntryIndex(i));
    }

    DCHECK_NOT_NULL(first_free_entry);
    DCHECK_NE(depths_heads_.back(), &filler_);
    *first_free_entry =
        Entry{op_idx, hash, current_block()->index(), depths_heads_.back()};
    depths_heads_.back() = first_free_entry;
    ++entry_count_;
    return op_idx;
  }

  // Remove all of the Entries of the current depth.
  void ClearCurrentDepthEntries() {
    for (Entry* entry = depths_heads_.back(); entry != nullptr;) {
      DCHECK_NE(entry, &filler_);
      entry->hash = 0;
      Entry* next_entry = entry->depth_neighboring_entry;
      DCHECK_NE(entry, next_entry);
      DCHECK_NE(next_entry, &filler_);
      entry->depth_neighboring_entry = &filler_;
      Entry* next_slot = NextEntry(entry);
      if (next_slot->hash == 0 &&
          next_slot->depth_neighboring_entry == nullptr) {
        // The next entry is empty, so there is no need to keep a filler in this
        // one. We might also be able to clear previous fillers that couldn't be
        // cleared because they were blocked by the current entry.
        while (entry->depth_neighboring_entry == &filler_) {
          DCHECK_EQ(entry->hash, 0);
          entry->depth_neighboring_entry = nullptr;
          entry = PrevEntry(entry);
        }
      } else {
        // Next entry is not empty. We set depth_neighboring_entry to filler_,
        // for reasons explained at the begining of this file.
        entry->depth_neighboring_entry = &filler_;
      }
      entry = next_entry;
      --entry_count_;
    }
    depths_heads_.pop_back();
  }

  // If the table is too full, double its size and re-insert the old entries.
  void RehashIfNeeded() {
    if (table_.size() - (table_.size() / 4) > entry_count_) return;
    base::Vector<Entry> new_table = table_ =
        phase_zone()->NewVector<Entry>(table_.size() * 2, Entry());
    size_t mask = mask_ = table_.size() - 1;

    for (size_t depth_idx = 0; depth_idx < depths_heads_.size(); depth_idx++) {
      Entry* entry = depths_heads_[depth_idx];
      depths_heads_[depth_idx] = nullptr;

      while (entry != nullptr) {
        DCHECK_NE(entry, &filler_);
        for (size_t i = entry->hash & mask;; i = NextEntryIndex(i)) {
          if (new_table[i].hash == 0) {
            new_table[i] = *entry;
            Entry* next_entry = entry->depth_neighboring_entry;
            new_table[i].depth_neighboring_entry = depths_heads_[depth_idx];
            depths_heads_[depth_idx] = &new_table[i];
            entry = next_entry;
            break;
          }
        }
      }
    }
  }

  template <bool same_block_only, class Op>
  size_t ComputeHash(const Op& op) {
    size_t hash = op.hash_value();
    if (same_block_only) {
      hash = base::hash_combine(current_block()->index(), hash);
    }
    if (hash == 0) return 1;
    return hash;
  }

  size_t NextEntryIndex(size_t index) { return (index + 1) & mask_; }
  Entry* NextEntry(Entry* entry) {
    return entry + 1 < table_.end() ? entry + 1 : &table_[0];
  }
  Entry* PrevEntry(Entry* entry) {
    return entry > table_.begin() ? entry - 1 : table_.end() - 1;
  }

  int current_depth_;
  base::Vector<Entry> table_;
  size_t mask_;
  size_t entry_count_;
  ZoneVector<Entry*> depths_heads_;

  // A placeholder used for the `depth_neighboring_entry` field of entries that
  // have been cleared but cannot yet be removed.
  Entry filler_;
};

}  // namespace turboshaft
}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_TURBOSHAFT_VALUE_NUMBERING_ASSEMBLER_H_
