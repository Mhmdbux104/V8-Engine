// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_TURBOLEV_ESCAPE_ANALYSIS_H_
#define V8_MAGLEV_TURBOLEV_ESCAPE_ANALYSIS_H_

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

class EscapeAnalysis {
 public:
  EscapeAnalysis(Graph* graph, MaglevCompilationInfo* compilation_info,
                 Zone* phase_zone)
      : graph_(graph),
        compilation_info_(compilation_info),
        zone_(phase_zone),
        candidates_(phase_zone),
        memory_(phase_zone),
        snapshots_(phase_zone),
        keys_mappings_(phase_zone),
        alloc_dependencies_(phase_zone),
        new_phis_(phase_zone) {}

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

  MaglevGraphLabeller* labeller() const {
    DCHECK(compilation_info_->has_graph_labeller());
    return compilation_info_->graph_labeller();
  }

  Graph* graph_;
  MaglevCompilationInfo* compilation_info_;
  Zone* zone_;

  Candidates candidates_;

  MemoryContent memory_;
  ZoneAbslFlatHashMap<NodeBase*, Snapshot> snapshots_;
  ZoneAbslFlatHashMap<MemoryAddress, Key> keys_mappings_;

  // If there is a key `alloc1` with values `{ alloc2, alloc3 }`, then it means
  // that if `alloc1` cannot be elided, then neither can `alloc2` and `alloc3`.
  ZoneUnorderedMap<InlinedAllocation*, ZoneUnorderedSet<InlinedAllocation*>*>
      alloc_dependencies_;

  ZoneAbslFlatHashMap<BasicBlock*, ZoneVector<EscapeAnalysisPhi*>*> new_phis_; 
};

}  // namespace v8::internal::maglev

#endif  // V8_MAGLEV_TURBOLEV_ESCAPE_ANALYSIS_H_