// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_LOW_LEVEL_LOAD_ELIMINATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_LOW_LEVEL_LOAD_ELIMINATION_REDUCER_H_

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/snapshot-table.h"
#include "src/compiler/turboshaft/utils.h"
#include "src/zone/zone.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

template <class Value, class KeyData = NoKeyData>
class DenseOpIndexSnapshotTable : public SnapshotTable<Value, KeyData> {
 public:
  using Base = SnapshotTable<Value, KeyData>;
  using Key = typename SnapshotTable<Value, KeyData>::Key;

  DenseOpIndexSnapshotTable(const Graph& graph, Zone* zone)
      : Base(zone), indices_to_keys_(graph.op_id_count(), zone) {}

  Value Get(OpIndex idx) {
    base::Optional<Key> key = indices_to_keys_[idx];
    if (!key.has_value()) return Value{};
    return Base::Get(key.value());
  }

  bool Set(OpIndex idx, Value new_value) {
    Key key = GetOrCreateKey(idx);
    return Base::Set(key, new_value);
  }

  void NewKey(OpIndex idx, KeyData data, Value initial_value = Value{}) {
    DCHECK(!indices_to_keys_[idx].has_value());
    indices_to_keys_[idx] = Base::NewKey(data, initial_value);
  }
  void NewKey(OpIndex idx, Value initial_value = Value{}) {
    NewKey(idx, KeyData{}, initial_value);
  }

 private:
  Key GetOrCreateKey(OpIndex idx) {
    base::Optional<Key> maybe_key = indices_to_keys_[idx];
    if (maybe_key.has_value()) return maybe_key.value();
    Key key = Base::NewKey();
    indices_to_keys_[idx] = key;
    return key;
  }

  FixedSidetable<base::Optional<Key>> indices_to_keys_;
};

template <class Value, class KeyData = NoKeyData>
class SparseOpIndexSnapshotTable : public SnapshotTable<Value, KeyData> {
 public:
  using Base = SnapshotTable<Value, KeyData>;
  using Key = typename SnapshotTable<Value, KeyData>::Key;

  SparseOpIndexSnapshotTable(const Graph& graph, Zone* zone)
      : Base(zone), indices_to_keys_(zone) {}

  Value Get(OpIndex idx) {
    auto it = indices_to_keys_.find(idx);
    if (it == indices_to_keys_.end()) return Value{};
    return Base::Get(it->second);
  }

  bool Set(OpIndex idx, Value new_value) {
    Key key = GetOrCreateKey(idx);
    return Base::Set(key, new_value);
  }

  void NewKey(OpIndex idx, KeyData data, Value initial_value = Value{}) {
    DCHECK(!indices_to_keys_[idx].has_value());
    indices_to_keys_[idx] = Base::NewKey(data, initial_value);
  }
  void NewKey(OpIndex idx, Value initial_value = Value{}) {
    NewKey(idx, KeyData{}, initial_value);
  }

  bool HasKeyFor(OpIndex idx) {
    return indices_to_keys_.find(idx) != indices_to_keys_.end();
  }

 private:
  Key GetOrCreateKey(OpIndex idx) {
    auto it = indices_to_keys_.find(idx);
    if (it != indices_to_keys_.end()) return it->second;
    Key key = Base::NewKey();
    indices_to_keys_.insert({idx, key});
    return key;
  }

  ZoneUnorderedMap<OpIndex, Key> indices_to_keys_;
};

struct MemoryAddress {
  OpIndex base;
  OpIndex index;
  int32_t offset;
  uint8_t element_size_log2;
  uint8_t size;
};

class MemoryContentTable
    : public ChangeTrackingSnapshotTable<MemoryContentTable, OpIndex,
                                         MemoryAddress> {
 public:
  explicit MemoryContentTable(
      Zone* zone, SparseOpIndexSnapshotTable<bool>& non_aliasing_objects)
      : ChangeTrackingSnapshotTable(zone),
        zone_(zone),
        active_keys_(zone),
        non_aliasing_objects_(non_aliasing_objects),
        keys_to_invalidate_(zone),
        key_map_(zone) {}

  void OnNewKey(Key key, OpIndex value) {
    if (value.valid()) {
      active_keys_.insert(key);
    }
  }

  void OnValueChange(Key key, OpIndex old_value, OpIndex new_value) {
    DCHECK_NE(old_value, new_value);
    if (new_value.valid()) {
      active_keys_.insert(key);
    } else {
      if (old_value.valid()) {
        DCHECK_NE(active_keys_.find(key), active_keys_.end());
        active_keys_.erase(key);
      } else {
        // An Key with an Invalid value shouldn't be in {active_keys_}.
        DCHECK_EQ(active_keys_.find(key), active_keys_.end());
      }
    }
  }

  // Invalidate all previous known memory that could alias with {store}.
  size_t Invalidate(const StoreOp& store) {
    OpIndex base = store.base();
    OpIndex index = store.index();
    int32_t offset = store.offset;

    bool is_non_aliasing = non_aliasing_objects_.Get(base);

    keys_to_invalidate_.clear();
    for (Key key : active_keys_) {
      DCHECK(Get(key).valid());
      if (is_non_aliasing) {
        // {store} can only overwrite previous stores to the same base.
        if (key.data().base == base) {
          if (index.valid() || key.data().index.valid()) {
            // If either key has a valid {index}, we nuke the old state.
            keys_to_invalidate_.push_back(key);
          } else {
            if (offset == key.data().offset) {
              // {store} overwrites {key}.
              keys_to_invalidate_.push_back(key);
            }
          }
        }
      } else {
        // {store} can overwrite previous stores to any base (except
        // non-aliasing ones).
        if (non_aliasing_objects_.Get(key.data().base)) continue;
        if (index.valid() || key.data().index.valid()) {
          // If either key has a valid {index}, we nuke the old state.
          keys_to_invalidate_.push_back(key);
        } else {
          if (offset == key.data().offset) {
            // {store} could overwrite {key}.
            keys_to_invalidate_.push_back(key);
          }
        }
      }
    }

    for (Key key : keys_to_invalidate_) {
      Set(key, OpIndex::Invalid());
    }
    return keys_to_invalidate_.size();
  }

  // Invalidates all Keys that are not known as non-aliasing.
  size_t InvalidateMaybeAliasing() {
    keys_to_invalidate_.clear();
    for (Key key : active_keys_) {
      if (!non_aliasing_objects_.Get(key.data().base)) {
        keys_to_invalidate_.push_back(key);
      }
    }

    for (Key key : keys_to_invalidate_) {
      Set(key, OpIndex::Invalid());
    }
    return keys_to_invalidate_.size();
  }

  OpIndex Find(const LoadOp& load) {
    OpIndex base = load.base();
    OpIndex index = load.index();
    int32_t offset = load.offset;
    uint8_t element_size_log2 = index.valid() ? load.element_size_log2 : 0;
    uint8_t size = load.loaded_rep.SizeInBytes();

#ifdef DEBUG
    // Checking that at most one key matches.
    int number_of_matching_keys = 0;
    for (Key key : active_keys_) {
      if (key.data().base == base && key.data().index == index &&
          key.data().offset == offset &&
          key.data().element_size_log2 == element_size_log2 &&
          key.data().size == size) {
        number_of_matching_keys++;
      }
    }
    DCHECK_LE(number_of_matching_keys, 1);
#endif

    auto base_keys = key_map_.find(base);
    if (base_keys == key_map_.end()) return OpIndex::Invalid();
    for (Key key : *(base_keys->second)) {
      // TODO(dmercadier): if `size` is less than `key.data().size`, we could
      // consider doing a byte/half/word move instead of a load (using a bitwise
      // "and" could be a way to do this, since the instruction-selectors tend
      // to optimize "a = b & 0xff" into "a = load lower byte from b").
      if (key.data().base == base && key.data().index == index &&
          key.data().offset == offset &&
          key.data().element_size_log2 == element_size_log2 &&
          key.data().size == size) {
        // Note that if the key isn't currently active, the Get will return
        // Invalid, which is fine.
        return Get(key);
      }
    }

    return OpIndex::Invalid();
  }

  void Insert(const StoreOp& store) {
    OpIndex base = store.base();
    OpIndex index = store.index();
    int32_t offset = store.offset;
    uint8_t element_size_log2 = index.valid() ? store.element_size_log2 : 0;
    OpIndex value = store.value();
    uint8_t size = store.stored_rep.SizeInBytes();

    Insert(base, index, offset, element_size_log2, size, value);
  }

  void Insert(const LoadOp& load, OpIndex load_idx) {
    OpIndex base = load.base();
    OpIndex index = load.index();
    int32_t offset = load.offset;
    uint8_t element_size_log2 = index.valid() ? load.element_size_log2 : 0;
    uint8_t size = load.loaded_rep.SizeInBytes();

    Insert(base, index, offset, element_size_log2, size, load_idx);
  }

#ifdef DEBUG
  void Print() {
    std::cout << "MemoryContentTable:\n";
    for (Key key : active_keys()) {
      std::cout << "  * " << key.data().base << " - " << key.data().index
                << " - " << key.data().offset << " - "
                << key.data().element_size_log2 << " ==> " << Get(key) << "\n";
    }
  }
#endif

  ZoneUnorderedSet<Key> active_keys() { return active_keys_; }

 private:
  void Insert(OpIndex base, OpIndex index, int32_t offset,
              uint8_t element_size_log2, uint8_t size, OpIndex value) {
    // Searching for an existing matching key.
    auto base_keys = key_map_.find(base);
    if (base_keys != key_map_.end()) {
      for (Key key : *(base_keys->second)) {
        if (key.data().base == base && key.data().index == index &&
            key.data().offset == offset &&
            key.data().element_size_log2 == element_size_log2 &&
            key.data().size == size) {
          Set(key, value);
          return;
        }
      }
    }

    // No existing key found, creating a new one.
    Key key = NewKey({base, index, offset, element_size_log2, size});
    Set(key, value);

    // Inserting the new key in {key_map_}.
    if (base_keys != key_map_.end()) {
      base_keys->second->push_back(key);
    } else {
      ZoneVector<Key>* keys = zone_->New<ZoneVector<Key>>(zone_);
      keys->push_back(key);
      key_map_.insert({base, keys});
    }
  }

  Zone* zone_;
  // {active_keys_} contains all of the keys that have a value in the current
  // scope.
  ZoneUnorderedSet<Key> active_keys_;
  SparseOpIndexSnapshotTable<bool>& non_aliasing_objects_;
  // {keys_to_invalidate_} is used as temporary vector in Invalidate. We store
  // it as member to avoid reallocation.
  ZoneVector<Key> keys_to_invalidate_;

  // Map from base OpIndex to keys associated with this base. This structure
  // contains all of the keys, active or not. It is used to speed up lookup (one
  // only has to look through keys at the same base), and avoid creating too
  // many duplicated keys (in case of repeated stores at a given address).
  ZoneUnorderedMap<OpIndex, ZoneVector<Key>*> key_map_;
};

class LowLevelLoadEliminationAnalyzer {
 public:
  using AliasTable = SnapshotTable<bool>;
  using AliasKey = AliasTable::Key;
  using AliasSnapshot = AliasTable::Snapshot;

  using MemoryKey = MemoryContentTable::Key;
  using MemorySnapshot = MemoryContentTable::Snapshot;

  LowLevelLoadEliminationAnalyzer(Graph& graph, Zone* phase_zone)
      : graph_(graph),
        non_aliasing_objects_(graph, phase_zone),
        memory_content_(phase_zone, non_aliasing_objects_),
        opindex_to_memory_key_(graph.op_id_count(), phase_zone),
        block_to_snapshot_mapping_(graph.block_count(), phase_zone),
        loop_has_invalidation_(phase_zone),
        predecessor_alias_snapshots_(phase_zone),
        predecessor_memory_snapshots_(phase_zone),
        replacements_(graph.op_id_count(), phase_zone) {}

  void Run() {
    for (uint32_t block_index = 0; block_index < graph_.block_count();
         block_index++) {
      const Block& block = graph_.Get(BlockIndex{block_index});
      ProcessBlock(block);
      // Consider re-processing for loops.
      if (const GotoOp* last = block.LastOperation(graph_).TryCast<GotoOp>()) {
        if (last->destination->IsLoop() &&
            last->destination->LastPredecessor() == &block) {
          // {block} is the backedge of a loop. We should revisit the loop if:
          //   - it contained an operation that invalidated some memory
          //     addresses (like Store or Call) or aliases.
          //   - and we only visited it once so far. We check this by checking
          //     if the current block (the backedge) has snapshots or not.
          bool curr_loop_needs_revisit = loop_has_invalidation_.size() >= 1 &&
                                         loop_has_invalidation_.back();
          bool curr_block_is_1st_visit =
              !block_to_snapshot_mapping_[block.index()].has_value();
          bool needs_revisit =
              curr_loop_needs_revisit && curr_block_is_1st_visit;

          loop_has_invalidation_.pop_back();
          if (needs_revisit) {
            block_index = last->destination->index().id() - 1;
          }
        }
      }
    }
  }

  OpIndex Replacement(OpIndex index) {
    DCHECK(graph_.Get(index).Is<LoadOp>());
    return replacements_[index];
  }

 private:
  void ProcessBlock(const Block& block);
  void ProcessLoad(OpIndex op_idx, const Operation& op);
  void ProcessStore(OpIndex op_idx, const Operation& op);
  void ProcessAllocate(OpIndex op_idx, const Operation& op);
  void ProcessCall(OpIndex op_idx, const Operation& op);
  void ProcessPhi(OpIndex op_idx, const Operation& op);
  void BeginBlock(const Block* block);
  void SetLoopAsInvalidating();

  Graph& graph_;
  const Block* current_block_ = nullptr;
  SparseOpIndexSnapshotTable<bool> non_aliasing_objects_;
  MemoryContentTable memory_content_;
  FixedSidetable<base::Optional<MemoryKey>> opindex_to_memory_key_;
  FixedSidetable<base::Optional<std::pair<AliasSnapshot, MemorySnapshot>>,
                 BlockIndex>
      block_to_snapshot_mapping_;
  ZoneVector<bool> loop_has_invalidation_;
  // {predecessor_alias_napshots_} and {predecessor_memory_snapshots_} are used
  // as temporary vectors when starting to process a block. We store them as
  // members to avoid reallocation.
  ZoneVector<AliasSnapshot> predecessor_alias_snapshots_;
  ZoneVector<MemorySnapshot> predecessor_memory_snapshots_;

  FixedSidetable<OpIndex> replacements_;
};

template <class Next>
class LowLevelLoadEliminationReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE()

  void Analyze() {
    analyzer_.Run();
    Next::Analyze();
  }

  OpIndex REDUCE_INPUT_GRAPH(Load)(OpIndex ig_index, const LoadOp& load) {
    OpIndex replacement = analyzer_.Replacement(ig_index);
    if (replacement.valid()) {
      return Asm().MapToNewGraph(replacement);
    }
    return Next::ReduceInputGraphLoad(ig_index, load);
  }

 private:
  LowLevelLoadEliminationAnalyzer analyzer_{Asm().modifiable_input_graph(),
                                            Asm().phase_zone()};
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_LOW_LEVEL_LOAD_ELIMINATION_REDUCER_H_
