// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_TURBOLEV_ESCAPE_ANALYSIS_H_
#define V8_MAGLEV_TURBOLEV_ESCAPE_ANALYSIS_H_

#include "src/maglev/maglev-graph-labeller.h"
#include "src/maglev/maglev-graph.h"
#include "src/maglev/maglev-ir.h"

namespace v8::internal::maglev {

struct Vobj {
  enum class Kind {
    kUnknown,
    kDematerializedObj,
    kRegularNode,
    kConsString,
    kHeapNumber,
    kFixedDoubleArray,
    kFixedArray
  };

  // compiler::MapRef map;

  struct DoubleArray {
    uint32_t length;
    compiler::FixedDoubleArrayRef values;
  };

  struct ObjectFields {
    uint32_t count;  // Does not count the map.
    Vobj** data;     // Does not contain the map.
  };

  static Vobj* NewDematerializedObj(Zone* zone, int field_count) {
    Vobj* vobj = zone->New<Vobj>();
    vobj->slots_.count = field_count;
    // TODO: there is little point in storing anything in slots_.data. Instead,
    // we should use a snapshot table so that we know at a given point what
    // slots_.data contains.
    vobj->slots_.data = zone->AllocateArray<Vobj*>(field_count);
    return vobj;
  }

  Vobj() {}

  union {
    Float64 number_;
    DoubleArray double_array_;
    ObjectFields slots_;
    ValueNode* regular_;
  };
};

struct CandidateInfo {
  Vobj::Kind kind;
  size_t byte_size;
  // TODO: transitions can change the map --> we should instead use a
  // SnapshotTable to record maps.
  std::optional<compiler::MapRef> map;
};

using Candidates = ZoneAbslFlatHashMap<InlinedAllocation*, CandidateInfo>;

struct MemoryAddress {
  InlinedAllocation* base = nullptr;
  int offset = 0;

  bool operator==(const MemoryAddress& other) const {
    return base == other.base && offset == other.offset;
  }
};

inline size_t hash_value(MemoryAddress const& mem) {
  return compiler::turboshaft::fast_hash_combine(mem.base, mem.offset);
}

inline std::ostream& operator<<(std::ostream& os, const MemoryAddress& mem) {
  return os << mem.base << "[" << mem.offset << "]\n";
}

// TODO: use this in MemoryContent.
struct ValueNodeOrPseudoPhi {
  enum class Kind { kValueNode, kPseudoPhi };
  Kind kind;

  union {
    ValueNode* node;
    struct {
      ValueNodeOrPseudoPhi** inputs;
    } pseudo_phi;
  };
};

using MemoryContent =
    compiler::turboshaft::SnapshotTable<ValueNode*, MemoryAddress>;
using Key = MemoryContent::Key;
using Snapshot = MemoryContent::Snapshot;
using MaybeSnapshot = MemoryContent::MaybeSnapshot;

struct EscapeAnalysisData {
  EscapeAnalysisData(Graph* graph, MaglevCompilationInfo* compilation_info,
                 Zone* phase_zone) :
                 graph(graph),
        compilation_info(compilation_info),
        zone(phase_zone),
        candidates(phase_zone),
        memory(phase_zone),
        snapshots(phase_zone),
        keys_mappings(phase_zone),
        alloc_dependencies(phase_zone),
        new_phis(phase_zone),
        replacement_table(phase_zone),
        to_remove(phase_zone) {}

  Graph* graph;
  MaglevCompilationInfo* compilation_info;
  Zone* zone;

  Candidates candidates;

  MemoryContent memory;
  ZoneAbslFlatHashMap<NodeBase*, Snapshot> snapshots;
  ZoneAbslFlatHashMap<MemoryAddress, Key> keys_mappings;

  // If there is a key `alloc1` with values `{ alloc2, alloc3 }`, then it means
  // that if `alloc1` cannot be elided, then neither can `alloc2` and `alloc3`.
  ZoneUnorderedMap<InlinedAllocation*, ZoneUnorderedSet<InlinedAllocation*>*>
      alloc_dependencies;

  ZoneAbslFlatHashMap<BasicBlock*, ZoneVector<EscapeAnalysisPhi*>*> new_phis; 

  ZoneAbslFlatHashMap<ValueNode*, ValueNode*> replacement_table;
  ZoneAbslFlatHashSet<NodeBase*> to_remove;

  MaglevGraphLabeller* labeller() {
    DCHECK(compilation_info->has_graph_labeller());
    return compilation_info->graph_labeller();
  }

  ValueNode* ResolveBase(Input& input) { return ResolveBase(input.node()); }
  ValueNode* ResolveBase(ValueNode* node) {
    switch (node->opcode()) {
      case Opcode::kLoadTaggedField: {
        LoadTaggedField* load = node->Cast<LoadTaggedField>();
        return ResolveLoadBase(load->object_input(), load->offset(), load);
      }

      case Opcode::kLoadTaggedFieldForProperty: {
        LoadTaggedFieldForProperty* load =
            node->Cast<LoadTaggedFieldForProperty>();
        return ResolveLoadBase(load->object_input(), load->offset(), load);
      }

      case Opcode::kIdentity:
        // Just checking. If needed, this is easy to support: just return the
        // input.
        UNREACHABLE();

      default:
        return node;
    }
  }

  ValueNode* ResolveLoadBase(Input& base_input, int offset,
                             ValueNode* fallback) {
    return ResolveLoadBase(base_input.node(), offset, fallback);
  }
  ValueNode* ResolveLoadBase(ValueNode* base, int offset, ValueNode* fallback) {
    base = ResolveBase(base);
    if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base)) {
      MemoryAddress addr = MemoryAddress{alloc, offset};
      Key key = TryGetKeyFor(addr);
      DCHECK(key.valid());
      return memory.Get(key);
    }
    return fallback;
  }

  Key TryGetKeyFor(MemoryAddress addr) {
    auto key_it = keys_mappings.find(addr);
    if (key_it != keys_mappings.end()) {
      return key_it->second;
    }
    return Key{};
  }

  InlinedAllocation* TryGetCandidateInlinedAllocation(Input& input) {
    return TryGetCandidateInlinedAllocation(input.node());
  }

  InlinedAllocation* TryGetCandidateInlinedAllocation(ValueNode* node) {
    // TODO: actually, call ResolveBase here, instead of in the callers, no?
    DCHECK_EQ(node, ResolveBase(node));
    if (InlinedAllocation* alloc = node->TryCast<InlinedAllocation>()) {
      if (candidates.contains(alloc)) {
        return alloc;
      }
    }
    return nullptr;
  }
};

class EscapeAnalysis {
 public:
  EscapeAnalysis(Graph* graph, MaglevCompilationInfo* compilation_info,
                 Zone* phase_zone)
      : data_(graph, compilation_info, phase_zone) {}

  static void Run(Graph* graph, MaglevCompilationInfo* compilation_info,
                  Zone* phase_zone);

 private:
  // Iterates the graph forward to find all candidate for escape analysis: these
  // are the fresh allocations that don't escape.
  void FindCandidates();

  // Iterate the graph forward, tracking every field of each candidate to
  // determine if they can be elided or not.
  void AnalyzeCandidates();

  // Actually does the eliding of objects that can be escape-analyzed away.
  void ElideCandidates();

  MaglevGraphLabeller* labeller() { return data_.labeller(); }

  EscapeAnalysisData data_;
};

}  // namespace v8::internal::maglev

#endif  // V8_MAGLEV_TURBOLEV_ESCAPE_ANALYSIS_H_