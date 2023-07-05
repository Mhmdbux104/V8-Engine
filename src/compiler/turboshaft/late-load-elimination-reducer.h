// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_LATE_LOAD_ELIMINATION_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_LATE_LOAD_ELIMINATION_REDUCER_H_

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/snapshot-table.h"
#include "src/compiler/turboshaft/utils.h"
#include "src/zone/zone.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

// Load Elimination removes redundant loads. Loads can be redundant because:
//
//   - they follow a store to the same address. For instance:
//
//       x.a = 42;
//       y = x.a;
//
//   - or, they follow the same load. For instance:
//
//       y = x.a;
//       z = x.a;
//
// The "annoying" part load elimination is that object can alias, and stores to
// dynamically computed indices tend to invalidate the whole state. For
// instance, if we don't know anything about aliasing regarding `a` and `b`,
// then, in this situation:
//
//     x.a = 42
//     y.a = 25
//     z = x.a
//
// We can't load-eliminate `z = x.a`, since `y` could alias with `x`, and `y.a =
// 25` could have overwritten `x.a`. Similarly, if we have something like:
//
//     x[0] = 42
//     y[i] = 25
//     z = x[0]
//
// We can't load-eliminate `z = x[0]`, since `y` could alias with `x`, and
// `y[i]` thus have overwritten `x[0]`.
//
//
// Implementation:
//
//   - In a `MemoryContentTable` (a SnapshotTable), we keep track of known
//     memory values.
//     * When we visit a Store:
//       + if it's to a constant offset, we invalidate all of the known values
//         at the same offset (for all bases).
//       + if it's to a dynamic index, we invalidate everything (because things
//         could alias).
//       We then update the known value at the address of the store.
//     * When we visit a Call, we invalidate everything (since the function
//       called could change any memory through aliases).
//     * When we visit a Load:
//       + if there is a known value at the address, we replace the Load by this
//         value.
//       + otherwise, the result of the Load becomes the known value at the load
//         address.
//
//   - We keep track (using a SparseOpIndexSnapshotTable) of some objects that
//     are known to not alias with anything: freshly allocated objects, until
//     they are passed to a function call, stored in an object, or flow in a
//     Phi. When storing in a fresh object, we only need to invalidate things in
//     the same object, leaving the rest of the state untouched. When storing in
//     a non-fresh object, we don't invalidate the state for fresh objects.
//
//   - We keep track (using a SparseOpIndexSnapshotTable) of the maps of some
//     objects (which we get from AssumeMap operations, which are inserted when
//     lowering CheckMaps). We use them to know if some objects can alias or
//     not: 2 objects with different maps cannot alias.
//
// When a loop contains a Store or a Call, it could invalidate previously
// eliminated loads in the begining of the loop. Thus, once we reach the end of
// a loop, we recompute the header's snapshot using {header, backedge} as
// predecessors, and if anything is invalidated by the backedge, we revisit the
// loop.

// MapMask and related functions are an attempt to avoid having to store sets of
// maps for each AssumeMap that we encounter by compressing all of the maps into
// a single uint64_t.
//
// For each object, we keep in a MapMaskMinMax the "minimum" and "maximum" of
// all of its potential maps, where
//   - "min" is computed using the union (logical or) of all of its potential
//     maps.
//   - "max" is computed using the intersection (logical and) of all of its
//     potential maps.
//
// Then, given two objects A and B, if A.max has a bit set that isn't set in
// B.min, it means that all of the maps of A have a bit that none of the maps of
// B have, ie, A and B are guaranteed to not have a map in common.
using MapMask = uint64_t;
struct MapMaskMinMax {
  MapMask min = 0;
  MapMask max = -1ull;

  bool operator==(const MapMaskMinMax& other) const {
    return min == other.min && max == other.max;
  }

  bool operator!=(const MapMaskMinMax& other) const {
    return !(*this == other);
  }
};
inline bool is_empty(MapMaskMinMax minmax) {
  return minmax.min == 0 && minmax.max == -1ull;
}
inline MapMask ComputeMapHash(MapRef map) {
  // `map.hash_value()` is probably not a good enough hash, since most user maps
  // will have the same upper bits, so we re-hash. We're using xorshift64* (from
  // "An experimental exploration of Marsaglia’s xorshift generators, scrambled"
  // by Vigna in ACM Transactions on Mathematical Software, Volume 42).
  MapMask hash = map.hash_value();
  hash ^= hash >> 12;
  hash ^= hash << 25;
  hash ^= hash >> 27;
  return hash * 0x2545f4914f6cdd1d;
}
inline MapMaskMinMax ComputeMinMaxHash(ZoneRefSet<Map> maps) {
  MapMaskMinMax minmax;
  for (MapRef map : maps) {
    MapMask hash = ComputeMapHash(map);
    minmax.min |= hash;
    minmax.max &= hash;
  }
  return minmax;
}
inline MapMaskMinMax CombineMinMax(MapMaskMinMax a, MapMaskMinMax b) {
  return {a.min | b.min, a.max & b.max};
}
// Returns true if {a} and {b} could have a map in common.
inline bool CouldHaveSameMap(MapMaskMinMax a, MapMaskMinMax b) {
  return ((a.max & b.min) == a.max) || ((b.max & a.min) == b.max);
}

#if 0

// A Wrapper around a SnapshotTable, which takes care of mapping OpIndex to Key.
// It uses a ZoneVector indexed by OpIndex to store this mapping, and is thus
// more appropriate for cases where a lot of OpIndex will have a corresponding
// key (otherwise, use a SparseOpIndexSnapshotTable).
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
#endif

// A Wrapper around a SnapshotTable, which takes care of mapping OpIndex to Key.
// It uses a ZoneUnorderMap to store this mapping, and is thus more appropriate
// for cases where not many OpIndex have a corresponding key (otherwise, use a
// DenseOpIndexSnapshotTable).
template <class Value, class KeyData = NoKeyData>
class SparseOpIndexSnapshotTable : public SnapshotTable<Value, KeyData> {
 public:
  using Base = SnapshotTable<Value, KeyData>;
  using Key = typename SnapshotTable<Value, KeyData>::Key;

  SparseOpIndexSnapshotTable(const Graph& graph, Zone* zone)
      : Base(zone), indices_to_keys_(zone) {}

  Value Get(OpIndex idx) const {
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

  bool HasKeyFor(OpIndex idx) const {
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
      Zone* zone, SparseOpIndexSnapshotTable<bool>& non_aliasing_objects,
      SparseOpIndexSnapshotTable<MapMaskMinMax>& object_maps,
      FixedSidetable<OpIndex>& replacements)
      : ChangeTrackingSnapshotTable(zone),
        zone_(zone),
        non_aliasing_objects_(non_aliasing_objects),
        object_maps_(object_maps),
        replacements_(replacements),
        keys_to_invalidate_(zone),
        base_keys_(zone),
        offset_keys_(zone) {}

  void OnNewKey(Key key, OpIndex value) {
    if (value.valid()) {
      AddKeyInBaseOffsetMaps(key);
    }
  }

  void OnValueChange(Key key, OpIndex old_value, OpIndex new_value) {
    DCHECK_NE(old_value, new_value);
    if (old_value.valid() && !new_value.valid()) {
      RemoveKeyFromBaseOffsetMaps(key);
    } else if (new_value.valid() && !old_value.valid()) {
      AddKeyInBaseOffsetMaps(key);
    } else {
      DCHECK_EQ(new_value.valid(), old_value.valid());
    }
  }

  // Invalidate all previous known memory that could alias with {store}. Returns
  // the number of invalidated keys.
  // TODO: consider returning a base::Optional<Key>
  size_t Invalidate(const StoreOp& store) {
    return Invalidate(store.base(), store.index(), store.offset);
  }

  size_t Invalidate(OpIndex base, OpIndex index, int32_t offset) {
    base = ResolveBase(base);

    if (non_aliasing_objects_.Get(base)) {
      // Since {base} is non-aliasing, it's enough to just iterate the values at
      // this base.
      auto base_keys = base_keys_.find(base);
      if (base_keys == base_keys_.end()) return 0;
      for (Key key : *(base_keys->second)) {
        DCHECK_EQ(key.data().base, base);
        if (index.valid() || key.data().index.valid()) {
          // If either key has a valid {index}, we nuke {key}.
          keys_to_invalidate_.push_back(key);
        } else if (offset == key.data().offset) {
          // Overwrites {key}.
          keys_to_invalidate_.push_back(key);
        }
      }
    } else {
      // {base} could alias with other things, so we iterate the whole state.
      if (index.valid()) {
        // {index} could be anything, so we invalidate everything.
        return InvalidateMaybeAliasing();
      }

      MapMaskMinMax base_maps = object_maps_.Get(base);
      auto offset_keys = offset_keys_.find(offset);
      if (offset_keys == offset_keys_.end()) return 0;
      for (Key key : *(offset_keys->second)) {
        DCHECK_EQ(offset, key.data().offset);
        // It can overwrite previous stores to any base (except non-aliasing
        // ones).
        if (non_aliasing_objects_.Get(key.data().base)) continue;
        MapMaskMinMax this_maps = key.data().base == base
                                      ? base_maps
                                      : object_maps_.Get(key.data().base);
        if (!is_empty(base_maps) && !is_empty(this_maps) &&
            !CouldHaveSameMap(base_maps, this_maps)) {
          continue;
        }
        DCHECK(!index.valid());
        if (key.data().index.valid()) {
          // If {key} valid {index}, it could alias with {offset}, so we nuke
          // it.
          // TODO(dmercadier): we probably never compute a map offset
          // dynamically, which means that we probably don't need to nuke keys
          // that have index Invalid and offset 0 here.
          keys_to_invalidate_.push_back(key);
        }
        // Could overwrite {key}.
        keys_to_invalidate_.push_back(key);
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
    // We find current active keys through {base_keys_} so that we can bail out
    // for whole buckets non-aliasing buckets (if we had gone through
    // {offset_keys_} instead, then for each key we would've had to check
    // whether it was non-aliasing or not).
    for (auto base_keys : base_keys_) {
      OpIndex base = base_keys.first;
      if (non_aliasing_objects_.Get(base)) continue;
      for (auto key : *(base_keys.second)) {
        keys_to_invalidate_.push_back(key);
      }
    }

    for (Key key : keys_to_invalidate_) {
      Set(key, OpIndex::Invalid());
    }
    return keys_to_invalidate_.size();
  }

  OpIndex Find(const LoadOp& load) {
    OpIndex base = ResolveBase(load.base());
    OpIndex index = load.index();
    int32_t offset = load.offset;
    uint8_t element_size_log2 = index.valid() ? load.element_size_log2 : 0;
    uint8_t size = load.loaded_rep.SizeInBytes();

    // In most cases, objects should be fairly small, so it's probably faster to
    // iterate through {base_keys_} rather than through {offset_keys_} to find
    // {load}.
    auto base_keys = base_keys_.find(base);
    if (base_keys == base_keys_.end()) return OpIndex::Invalid();
    for (Key key : *(base_keys->second)) {
      // TODO(dmercadier): if `size` is less than `key.data().size`, we could
      // consider doing a byte/half/word move instead of a load (using a bitwise
      // "and" could be a way to do this, since the instruction-selectors tend
      // to optimize "a = b & 0xff" into "a = load lower byte from b").
      DCHECK_EQ(key.data().base, base);
      if (key.data().index == index && key.data().offset == offset &&
          key.data().element_size_log2 == element_size_log2 &&
          key.data().size == size) {
        return Get(key);
      }
    }

    return OpIndex::Invalid();
  }

  void Insert(const StoreOp& store) {
    OpIndex base = ResolveBase(store.base());
    OpIndex index = store.index();
    int32_t offset = store.offset;
    uint8_t element_size_log2 = index.valid() ? store.element_size_log2 : 0;
    OpIndex value = store.value();
    uint8_t size = store.stored_rep.SizeInBytes();

    Insert(base, index, offset, element_size_log2, size, value);
  }

  void Insert(const LoadOp& load, OpIndex load_idx) {
    OpIndex base = ResolveBase(load.base());
    OpIndex index = load.index();
    int32_t offset = load.offset;
    uint8_t element_size_log2 = index.valid() ? load.element_size_log2 : 0;
    uint8_t size = load.loaded_rep.SizeInBytes();

    Insert(base, index, offset, element_size_log2, size, load_idx);
  }

#ifdef DEBUG
  void Print() {
    std::cout << "MemoryContentTable:\n";
    for (const auto base_keys : base_keys_) {
      for (const Key& key : *(base_keys.second)) {
        std::cout << "  * " << key.data().base << " - " << key.data().index
                  << " - " << key.data().offset << " - "
                  << key.data().element_size_log2 << " ==> " << Get(key)
                  << "\n";
      }
    }
  }
#endif

 private:
  void Insert(OpIndex base, OpIndex index, int32_t offset,
              uint8_t element_size_log2, uint8_t size, OpIndex value) {
    DCHECK_EQ(base, ResolveBase(base));

    // TODO(dmercadier): consider caching all existing keys, so that we don't
    // create multiple keys for the same location.

    // Creating a new key.
    Key key = NewKey({base, index, offset, element_size_log2, size});
    Set(key, value);
  }

  OpIndex ResolveBase(OpIndex base) {
    while (replacements_[base] != OpIndex::Invalid()) {
      base = replacements_[base];
    }
    return base;
  }

  void AddKeyInBaseOffsetMaps(Key key) {
    // Inserting in {base_keys_}.
    OpIndex base = key.data().base;
    auto base_keys = base_keys_.find(base);
    if (base_keys != base_keys_.end()) {
      base_keys->second->insert(key);
    } else {
      ZoneUnorderedSet<Key>* keys = zone_->New<ZoneUnorderedSet<Key>>(zone_);
      keys->insert(key);
      base_keys_.insert({base, keys});
    }

    // Inserting in {offset_keys_}.
    int offset = key.data().offset;
    auto offset_keys = offset_keys_.find(offset);
    if (offset_keys != offset_keys_.end()) {
      offset_keys->second->insert(key);
    } else {
      ZoneUnorderedSet<Key>* keys = zone_->New<ZoneUnorderedSet<Key>>(zone_);
      keys->insert(key);
      offset_keys_.insert({offset, keys});
    }
  }

  void RemoveKeyFromBaseOffsetMaps(Key key) {
    // Removing from {base_keys_}.
    OpIndex base = key.data().base;
    auto base_keys = base_keys_.find(base);
    DCHECK_NE(base_keys, base_keys_.end());
    base_keys->second->erase(key);

    // Removing from {offset_keys_}.
    int offset = key.data().offset;
    auto offset_keys = offset_keys_.find(offset);
    DCHECK_NE(offset_keys, offset_keys_.end());
    offset_keys->second->erase(key);
  }

  Zone* zone_;
  SparseOpIndexSnapshotTable<bool>& non_aliasing_objects_;
  SparseOpIndexSnapshotTable<MapMaskMinMax>& object_maps_;
  FixedSidetable<OpIndex>& replacements_;

  // {keys_to_invalidate_} is used as temporary vector in Invalidate. We store
  // it as member to avoid reallocation.
  ZoneVector<Key> keys_to_invalidate_;

  // Map from base OpIndex to keys associated with this base.
  ZoneUnorderedMap<OpIndex, ZoneUnorderedSet<Key>*> base_keys_;

  // Map from offsets to keys associated with this offset.
  ZoneUnorderedMap<int, ZoneUnorderedSet<Key>*> offset_keys_;
};

class LateLoadEliminationAnalyzer {
 public:
  using AliasTable = SparseOpIndexSnapshotTable<bool>;
  using AliasKey = AliasTable::Key;
  using AliasSnapshot = AliasTable::Snapshot;

  using MapTable = SparseOpIndexSnapshotTable<MapMaskMinMax>;
  using MapKey = MapTable::Key;
  using MapSnapshot = MapTable::Snapshot;

  using MemoryKey = MemoryContentTable::Key;
  using MemorySnapshot = MemoryContentTable::Snapshot;

  LateLoadEliminationAnalyzer(Graph& graph, Zone* phase_zone,
                              JSHeapBroker* broker)
      : graph_(graph),
        broker_(broker),
        replacements_(graph.op_id_count(), phase_zone),
        non_aliasing_objects_(graph, phase_zone),
        object_maps_(graph, phase_zone),
        memory_content_(phase_zone, non_aliasing_objects_, object_maps_,
                        replacements_),
        opindex_to_memory_key_(graph.op_id_count(), phase_zone),
        block_to_snapshot_mapping_(graph.block_count(), phase_zone),
        predecessor_alias_snapshots_(phase_zone),
        predecessor_maps_snapshots_(phase_zone),
        predecessor_memory_snapshots_(phase_zone) {}

  void Run() {
    bool compute_start_snapshot = true;
    for (uint32_t block_index = 0; block_index < graph_.block_count();
         block_index++) {
      const Block& block = graph_.Get(BlockIndex{block_index});

      ProcessBlock(block, compute_start_snapshot);
      compute_start_snapshot = true;

      // Consider re-processing for loops.
      if (const GotoOp* last = block.LastOperation(graph_).TryCast<GotoOp>()) {
        if (last->destination->IsLoop() &&
            last->destination->LastPredecessor() == &block) {
          const Block* loop_header = last->destination;
          // {block} is the backedge of a loop. We recompute the loop header's
          // initial snapshots, and if they differ from its original snapshot,
          // then we revisit the loop.
          if (BeginBlock<true>(loop_header)) {
            // We set the snapshot of the loop's 1st predecessor to the newly
            // computed snapshot. It's not quite correct, but this predecessor
            // is guaranteed to end with a Goto, and we are now visiting the
            // loop, which means that we don't really care about this
            // predecessor anymore.
            // The reason for saving this snapshot is to prevent inifinite
            // looping, since the next time we reach this point, the backedge
            // snapshot could still invalidate things from the forward edge
            // snapshot. By restricting the forward edge snapshot, we prevent
            // this.
            const Block* loop_1st_pred =
                loop_header->LastPredecessor()->NeighboringPredecessor();
            FinishBlock(loop_1st_pred);
            // And we start a new fresh snapshot from this predecessor.
            auto pred_snapshots =
                block_to_snapshot_mapping_[loop_1st_pred->index()];
            non_aliasing_objects_.StartNewSnapshot(
                std::get<0>(*pred_snapshots));
            object_maps_.StartNewSnapshot(std::get<1>(*pred_snapshots));
            memory_content_.StartNewSnapshot(std::get<2>(*pred_snapshots));


            block_index = loop_header->index().id() - 1;
            compute_start_snapshot = false;
          } else {
            SealAndDiscard();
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
  // During the 1st visit of a loop, we set its status to kFirstVisit. If it
  // needs revisiting, we set it to kNeedsRevisit. During the 2nd visit, we set
  // it to kSecondVisit. We never move status from kSecondVisit to kNeedsRevisit
  // (= we only visit loops at most twice) or from kNeedsRevisit to kFirstVisit.
  enum LoopStatus { kFirstVisit, kNeedsRevisit, kSecondVisit };
  void ProcessBlock(const Block& block, bool compute_start_snapshot);
  void ProcessLoad(OpIndex op_idx, const LoadOp& op);
  void ProcessStore(OpIndex op_idx, const StoreOp& op);
  void ProcessAllocate(OpIndex op_idx, const AllocateOp& op);
  void ProcessCall(OpIndex op_idx, const Operation& op);
  void ProcessPhi(OpIndex op_idx, const PhiOp& op);
  void ProcessAssumeMap(OpIndex op_idx, const AssumeMapOp& op);

  // BeginBlock initializes the various SnapshotTables for {block}, and returns
  // true if {block} is a loop that should be revisited.
  template <bool for_loop_revisit = false>
  bool BeginBlock(const Block* block);
  void FinishBlock(const Block* block);
  // Seals the current snapshot, but discards it. This is used when considering
  // whether a loop should be revisited or not: we recompute the loop header's
  // snapshots, and then revisit the loop if the snapshots contain
  // modifications. If the snapshots are unchanged, we discard them and don't
  // revisit the loop.
  void SealAndDiscard();

  void InvalidateIfAlias(OpIndex op_idx);

  Graph& graph_;
  JSHeapBroker* broker_;

  FixedSidetable<OpIndex> replacements_;

  // TODO(dmercadier): {non_aliasing_objects_} tends to be weak for
  // backing-stores, because they are often stored into an object right after
  // being created, and often don't have other aliases throughout their
  // lifetime. It would be more useful to have a more precise tracking of
  // aliases. Storing a non-aliasing object into a potentially-aliasing one
  // probably always means that the former becomes potentially-aliasing.
  // However, storing a non-aliasing object into another non-aliasing object
  // should be reasonably not-too-hard to track.
  AliasTable non_aliasing_objects_;
  MapTable object_maps_;
  MemoryContentTable memory_content_;
  FixedSidetable<base::Optional<MemoryKey>> opindex_to_memory_key_;
  FixedSidetable<
      base::Optional<std::tuple<AliasSnapshot, MapSnapshot, MemorySnapshot>>,
      BlockIndex>
      block_to_snapshot_mapping_;
  // {predecessor_alias_napshots_}, {predecessor_maps_snapshots_} and
  // {predecessor_memory_snapshots_} are used as temporary vectors when starting
  // to process a block. We store them as members to avoid reallocation.
  ZoneVector<AliasSnapshot> predecessor_alias_snapshots_;
  ZoneVector<MapSnapshot> predecessor_maps_snapshots_;
  ZoneVector<MemorySnapshot> predecessor_memory_snapshots_;
};

template <class Next>
class LateLoadEliminationReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE()

  void Analyze() {
    if (v8_flags.turboshaft_load_elimination) {
      DCHECK(AllowHandleDereference::IsAllowed());
      analyzer_.Run();
      Next::Analyze();
    }
  }

  OpIndex REDUCE_INPUT_GRAPH(Load)(OpIndex ig_index, const LoadOp& load) {
    if (v8_flags.turboshaft_load_elimination) {
      OpIndex replacement = analyzer_.Replacement(ig_index);
      if (replacement.valid()) {
        return Asm().MapToNewGraph(replacement);
      }
    }
    return Next::ReduceInputGraphLoad(ig_index, load);
  }

 private:
  LateLoadEliminationAnalyzer analyzer_{Asm().modifiable_input_graph(),
                                        Asm().phase_zone(),
                                        PipelineData::Get().broker()};
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_LATE_LOAD_ELIMINATION_REDUCER_H_
