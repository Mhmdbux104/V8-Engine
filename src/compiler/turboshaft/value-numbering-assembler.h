// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_VALUE_NUMBERING_ASSEMBLER_H_
#define V8_COMPILER_TURBOSHAFT_VALUE_NUMBERING_ASSEMBLER_H_

#include <iostream>
#include <unordered_map>
#include <unordered_set>
#include <vector>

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

class ValueNumberingAssembler : public Assembler {
  using Base = Assembler;

  // todo: keep separate hash for same_blobk_only

 public:
  ValueNumberingAssembler(Graph* graph, Zone* phase_zone)
      : Assembler(graph, phase_zone), depths_heads_(phase_zone) {
    table_ = phase_zone->NewVector<Entry>(
        base::bits::RoundUpToPowerOfTwo(
            std::max<size_t>(128, graph->op_id_capacity() / 4)) +
            1,
        Entry());
    entry_count_ = 0;
    mask_ = table_.size() - 2;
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
    // std::cout << "Entering block " << block.index().id() << "\n";
    // std::cout << "Current depth = " << current_depth_ << "\n";
    // std::cout << "New depth = " << new_depth << "\n";
    DCHECK(new_depth <= current_depth_ + 1);
    if (new_depth <= current_depth_) {
      // std::cout << "Need to do some cleanup\n";
      while (current_depth_-- >= new_depth) {
        ClearCurrentDepthEntries();
      }
    }
    current_depth_ = new_depth;
    depths_heads_.push_back(nullptr);
  }
  void ExitBlock(const Block& block) {
    USE(block);
    // std::cout << "Exiting block " << block.index().id() << "\n\n\n";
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
    // CheckTableIntegrity();
    if (!Op::properties.is_pure || std::is_same<Op, PendingLoopPhiOp>::value) {
      return op_idx;
    }
    RehashIfNeeded();
    const Op& op = graph().Get(op_idx).Cast<Op>();
    constexpr bool same_block_only = std::is_same<Op, PhiOp>::value;
    // std::cout << "AddOrFind " /*<< op*/ << "\n";
    size_t hash = ComputeHash<same_block_only>(op);
    Entry* first_free_entry = nullptr;
    // PrintHashTable();
    //  PrintF("hash = %zu == 0x%016lx\n", hash, hash);
    //  PrintF("mask = %zu == 0x%016lx\n", mask_, mask_);
    //  PrintF("hash & mask = %zu == 0x%016lx\n", hash & mask_, hash & mask_);
    //  PrintF("hash & mask +1= %zu == 0x%016lx\n", ((hash & mask_) + 1 &
    //  mask_),
    //         ((hash & mask_) + 1 & mask_));
    size_t start_index = hash & mask_;
    for (size_t i = start_index;; i = (i + 1) & mask_) {
      if (i == 0) continue;
      // PrintF("Ckecking entry %zu\n", i);
      Entry& entry = table_[i];
      if (entry.hash == 0 && first_free_entry == nullptr) {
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
          // std::cout << "Found it!\n";
          return entry.value;
        }
      }
      // Making sure that we don't have an infinite loop.
      DCHECK_NE(start_index, (i + 1) & mask_);
    }
    DCHECK_NOT_NULL(first_free_entry);

    // std::cout << "Not found, inserting it!\n";
    // PrintF("Inserting in cell %zu\n", static_cast<uintptr_t>(
    //                                       first_free_entry-&(table_[0])));
    DCHECK_NE(depths_heads_.back(), &filler_);
    *first_free_entry =
        Entry{op_idx, hash, current_block()->index(), depths_heads_.back()};
    depths_heads_.back() = first_free_entry;
    ++entry_count_;
    // PrintHashTable();
    return op_idx;
  }

  void ClearCurrentDepthEntries() {
    // std::cout << "Removing current depth entries\n";
    // PrintHashTable();
    // PrintF("Current chain:\n");
    // for (Entry* entry = depths_heads_.back(); entry != nullptr;
    //      entry = entry->depth_neighboring_entry) {
    //   PrintF("  %zu\n", static_cast<uintptr_t>(entry-&(table_[0])));
    //   DCHECK_NE(entry, &filler_);
    // }
    for (Entry* entry = depths_heads_.back(); entry != nullptr;) {
      CHECK_NE(entry, &filler_);
      entry->hash = 0;
      Entry* next_entry = entry->depth_neighboring_entry;
      DCHECK_NE(entry, next_entry);
      DCHECK_NE(next_entry, &filler_);
      entry->depth_neighboring_entry = &filler_;
      if ((entry + 1)->hash == 0 &&
          (entry + 1)->depth_neighboring_entry == nullptr) {
        // The next entry is empty, so there is no need to keep this one. We
        // might also be able to clear previous entries. Note that the 1st and
        // last entries of the hash are always empty, so there is no need for
        // bound checking here.
        while (entry->depth_neighboring_entry == &filler_) {
          DCHECK_EQ(entry->hash, 0);
          DCHECK_GE(entry, &table_[0]);
          entry->depth_neighboring_entry = nullptr;
          entry = entry - 1;
        }
      } else {
        entry->depth_neighboring_entry = &filler_;
      }
      entry = next_entry;
      --entry_count_;
    }
    depths_heads_.pop_back();
    // std::cout << "Done removing current depth entries\n";
    // PrintHashTable();
    // std::cout << "\n\n";
  }

  void RehashIfNeeded() {
    if (table_.size() - (table_.size() / 4) > entry_count_) return;
    // std::cout << "@@@@@@@ It's crowded here. Rehashing.\n";
    base::Vector<Entry> new_table = table_ =
        phase_zone()->NewVector<Entry>((table_.size() - 1) * 2 + 1, Entry());
    size_t mask = mask_ = table_.size() - 2;

    for (size_t depth_idx = 0; depth_idx < depths_heads_.size(); depth_idx++) {
      Entry* prev = nullptr;
      Entry* entry = depths_heads_[depth_idx];

      while (entry != nullptr) {
        for (size_t i = entry->hash & mask;; i = (i + 1) & mask) {
          if (i == 0) continue;
          if (new_table[i].hash == 0) {
            if (prev != nullptr) {
              prev->depth_neighboring_entry = &new_table[i];
            } else {
              // 1st entry of the depth
              depths_heads_[depth_idx] = &new_table[i];
            }
            new_table[i] = *entry;
            prev = &new_table[i];
            break;
          }
        }
        entry = entry->depth_neighboring_entry;
      }
      if (prev != nullptr) {
        prev->depth_neighboring_entry = nullptr;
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

  void PrintHashTable() {
    PrintF("Table capacity = %zu (+2)\n", table_.size() - 2);
    PrintF("Entry count: %zu\n", entry_count_);
    PrintF("Content: [\n");
    PrintF("  0: hash=%zu - block=%d - ==>%p  [guard]\n", table_[0].hash,
           table_[0].block.id(), table_[0].depth_neighboring_entry);
    for (size_t i = 1; i < table_.size() - 2; i++) {
      if (table_[i].depth_neighboring_entry == &filler_) {
        PrintF("  %zu: hash=%zu - block=%d - filler\n", i, table_[i].hash,
               table_[i].block.id());
      } else if (table_[i].depth_neighboring_entry == nullptr) {
        PrintF("  %zu: hash=%zu - block=%d - nullptr\n", i, table_[i].hash,
               table_[i].block.id());
      } else {
        PrintF("  %zu: hash=%zu - block=%d - ==>%zu\n", i, table_[i].hash,
               table_[i].block.id(),
               static_cast<uintptr_t>(table_[i].depth_neighboring_entry -
                                      &(table_[0])));
      }
    }
    PrintF("  %zu: hash=%zu - block=%d - ==>%p  [guard]\n", table_.size() - 1,
           table_[table_.size() - 1].hash, table_[table_.size() - 1].block.id(),
           table_[table_.size() - 1].depth_neighboring_entry);
    PrintF("]\n");
    PrintF("Chains:\n");
    for (size_t i = 0; i < depths_heads_.size(); i++) {
      PrintF("  %zu: [ ", i);
      for (Entry* e = depths_heads_[i]; e != nullptr;
           e = e->depth_neighboring_entry) {
        PrintF("%zu ", static_cast<uintptr_t>(e - &(table_[0])));
      }
      PrintF("]\n");
    }
  }

  void CheckTableIntegrity() {
    std::set<Entry*> seen;
    PrintF("CheckTableIntegrity\n");

    for (size_t i = 0; i < depths_heads_.size(); i++) {
      PrintF("Chain %zu\n", i);
      Entry* entry = depths_heads_[i];
      while (entry != nullptr) {
        if (seen.count(entry) != 0) {
          PrintF("entry %zu seen more than once\n",
                 static_cast<uintptr_t>(entry - &(table_[0])));
        }
        if (entry == &filler_) {
          PrintF("entry is filler...\n");
        }
        if (entry->hash == 0) {
          PrintF("entry %zu hash is 0\n",
                 static_cast<uintptr_t>(entry - &(table_[0])));
        }
        DCHECK_EQ(seen.count(entry), 0);
        DCHECK_NE(entry, &filler_);
        DCHECK_NE(entry->hash, 0);
        entry = entry->depth_neighboring_entry;
      }
    }
  }

  int current_depth_;
  base::Vector<Entry> table_;
  size_t mask_;
  size_t entry_count_;
  ZoneVector<Entry*> depths_heads_;

  Entry filler_;
};

}  // namespace turboshaft
}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_TURBOSHAFT_VALUE_NUMBERING_ASSEMBLER_H_
