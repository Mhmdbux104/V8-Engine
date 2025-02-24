// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/maglev/turbolev-escape-analysis.h"

#include "src/maglev/maglev-graph-labeller.h"
#include "src/maglev/maglev-graph-processor.h"
#include "src/maglev/maglev-graph.h"
#include "src/maglev/maglev-ir.h"

namespace v8::internal::maglev {

namespace {

// TODO: extend this list.
bool IsLoad(Opcode opcode) { return opcode == Opcode::kLoadTaggedField; }

size_t FieldCountFromByteSizeAndKind(size_t byte_size, Vobj::Kind kind) {
  switch (kind) {
    case Vobj::Kind::kUnknown:
      UNREACHABLE();
    case Vobj::Kind::kDematerializedObj: {
      // In Maglev, the Map doesn't count as a field.
      constexpr int kMapField = 1;
      return byte_size / kTaggedSize - kMapField;
    }
    case Vobj::Kind::kRegularNode:
      UNREACHABLE();
    case Vobj::Kind::kConsString:
      return 2;
    case Vobj::Kind::kHeapNumber:
      return 1;
    case Vobj::Kind::kFixedDoubleArray:
      return byte_size / sizeof(double);
    case Vobj::Kind::kFixedArray:
      return byte_size / kTaggedSize;
  }
}

void UpdateVirtualObjects(DeoptFrame& deopt_frame,
                          VirtualObject::List& virtual_objects) {
  if (deopt_frame.type() == DeoptFrame::FrameType::kInterpretedFrame) {
    deopt_frame.as_interpreted().mutable_frame_state()->set_virtual_objects(
        virtual_objects);
    return;
  }
  DCHECK_NOT_NULL(deopt_frame.parent());
  return UpdateVirtualObjects(*deopt_frame.parent(), virtual_objects);
}

ValueNode* UpdateValue(
    ValueNode* node, std::unordered_map<ValueNode*, VirtualObject*> vobj_map) {
  auto it = vobj_map.find(node);
  if (it != vobj_map.end()) {
    return it->second;
  } else {
    return node;
  }
}

void UpdateInterpretedFrame(
    InterpretedDeoptFrame& frame,
    std::unordered_map<ValueNode*, VirtualObject*> vobj_map) {
  frame.closure() = UpdateValue(frame.closure(), vobj_map);

  frame.frame_state()->ForEachValue(
      frame.unit(),
      [&vobj_map](ValueNode*& value, interpreter::Register owner) {
        value = UpdateValue(value, vobj_map);
      });
}

void UpdateFrameState(DeoptFrame* frame_state,
                      std::unordered_map<ValueNode*, VirtualObject*> vobj_map) {
  if (frame_state->parent() != nullptr) {
    UpdateFrameState(frame_state->parent(), vobj_map);
  }

  switch (frame_state->type()) {
    case DeoptFrame::FrameType::kInterpretedFrame:
      UpdateInterpretedFrame(frame_state->as_interpreted(), vobj_map);
      return;
    case DeoptFrame::FrameType::kInlinedArgumentsFrame:
    case DeoptFrame::FrameType::kConstructInvokeStubFrame:
    case DeoptFrame::FrameType::kBuiltinContinuationFrame:
      UNIMPLEMENTED();
  }
}

}  // namespace

void EscapeAnalysis::Run(Graph* graph, MaglevCompilationInfo* compilation_info,
                         Zone* phase_zone) {
  EscapeAnalysis analyzer(graph, compilation_info, phase_zone);
  // Step 1: finding potential candidates: these are InlinedAllocations that
  // don't escape. This step is mainly to make the next step faster: it will
  // avoid having to track every InlinedAllocation, and allow to only track the
  // one that we actually want to remove.
  std::cout << "\n\nFindCandidates\n\n";
  analyzer.FindCandidates();
  std::cout << "\n\nAnalyzeCandidates\n\n";
  analyzer.AnalyzeCandidates();
  std::cout << "\n\nElideCandidates\n\n";
  analyzer.ElideCandidates();
}

class CandidateFinder {
 public:
  explicit CandidateFinder(
      Zone* zone, Candidates& candidates,
      ZoneUnorderedMap<InlinedAllocation*,
                       ZoneUnorderedSet<InlinedAllocation*>*>&
          alloc_dependencies)
      : zone_(zone),
        candidates_(candidates),
        alloc_dependencies_(alloc_dependencies) {}

  void PreProcessGraph(Graph* graph) {}
  void PostProcessGraph(Graph* graph) {}
  BlockProcessResult PreProcessBasicBlock(BasicBlock* block) {
    return BlockProcessResult::kContinue;
  }
  void PostPhiProcessing() {}

  ProcessResult Process(InlinedAllocation* node, const ProcessingState&) {
    std::cout << "Size for " << node << " : " << node->size() << "\n";
    candidates_.insert({node, CandidateInfo{Vobj::Kind::kUnknown, node->size(),
                                            std::nullopt}});
    std::cout << "Recording InlinedAllocation\n";
    // TODO: maybe don't mark everything as escaped here? Or, on the contrary,
    // use the "has_escaped" field to avoid recording things in `candidates_`?
    // node->SetEscaped();
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreMap* node, const ProcessingState&) {
    Node* object = node->object_input().node();
    if (InlinedAllocation* alloc = object->TryCast<InlinedAllocation>();
        alloc && candidates_.contains(alloc)) {
      std::cout << "Recording its map; might be useless\n";
      candidates_[alloc].map = node->map();
      // TODO: switch on the map, or just record something in StoreMap or in
      // InlinedAllocation to know what the kind is.
      candidates_[alloc].kind = Vobj::Kind::kDematerializedObj;
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(Phi* node, const ProcessingState&) {
    // TODO: record a dependency of some kind? If multiple allocations flow into
    // a phi, this should "group them" together: if one can't be escaped,
    // neither can the other one. And if only one input of a Phi is an
    // allocation, then it can't be escaped (or at least, not easily :D).
    return ProcessResult::kContinue;
  }

  template <class NodeT>
    requires std::is_base_of_v<NodeBase, NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState&) {
    if (IsLoad(Node::opcode_of<NodeT>)) {
      // Loading doesn't make the object escape.
      return ProcessResult::kContinue;
    }
    if (IsSimpleFieldStore(Node::opcode_of<NodeT>) ||
        node->template Is<StoreMap>()) {
      // TODO: do not mark objects stored into objects as escaping.
      bool is_first = true;
      ValueNode* first_input = nullptr;
      for (Input& input : *node) {
        if (is_first) {
          // Skipping destination: storing **to** an object doesn't make it
          // escape.
          is_first = false;
          first_input = input.node();
          continue;
        }
        std::cout << "Invalidating something\n";
        if (InlinedAllocation* alloc =
                input.node()->TryCast<InlinedAllocation>()) {
          DCHECK_NOT_NULL(first_input);
          if (InlinedAllocation* base =
                  first_input->TryCast<InlinedAllocation>();
              base && candidates_.contains(base)) {
            RecordDependendAllocation(base, alloc);
          } else {
            candidates_.erase(alloc);
          }
        }
      }
      return ProcessResult::kContinue;
    }

    // TODO: special handling for additional nodes, like map checks and phis.

    // All other uses are considered as escaping.
    // TODO: maybe DCHECK that if an input is in {candidates_}, then the node
    // can Call or something like that?
    if (node->properties().can_write()) {
      for (Input& input : *node) {
        if (InlinedAllocation* alloc =
                input.node()->TryCast<InlinedAllocation>()) {
          MarkAsEscaped(alloc);
        }
      }
    }

    return ProcessResult::kContinue;
  }

  // {value} is being stored into {base}. As a result, if {base} is not
  // escaped, then {value} cannot be escaped either.
  void RecordDependendAllocation(InlinedAllocation* base,
                                 InlinedAllocation* value) {
    if (!candidates_.contains(base)) {
      MarkAsEscaped(value);
      return;
    }

    DCHECK(candidates_.contains(base));
    if (!alloc_dependencies_.contains(base)) {
      alloc_dependencies_.insert(
          {base, zone_->New<ZoneUnorderedSet<InlinedAllocation*>>(zone_)});
    }
    alloc_dependencies_.at(base)->insert(value);
  }

  void MarkAsEscaped(InlinedAllocation* alloc) {
    alloc->SetEscaped();
    candidates_.erase(alloc);
    if (alloc_dependencies_.contains(alloc)) {
      for (InlinedAllocation* other : *alloc_dependencies_.at(alloc)) {
        if (candidates_.contains(other)) {
          MarkAsEscaped(other);
        }
      }
    }
  }

 private:
  Zone* zone_;
  Candidates& candidates_;
  ZoneUnorderedMap<InlinedAllocation*, ZoneUnorderedSet<InlinedAllocation*>*>&
      alloc_dependencies_;
};

void EscapeAnalysis::FindCandidates() {
  GraphProcessor<CandidateFinder, /* visit_identity_nodes */ true> processor(
      zone_, candidates_, alloc_dependencies_);
  processor.ProcessGraph(graph_);

  for (auto candidate : candidates_) {
    std::cout << "Candidate: " << labeller()->NodeId(candidate.first) << "\n";
  }
}

// TODO: in there, figure out which loop phis we need.
template <class MemoryManagerT>
class CandidateAnalyzer {
 public:
  CandidateAnalyzer(Zone* zone, Candidates& candidates)
      : zone_(zone), candidates_(candidates), virtuals_(zone) {}

  void PreProcessGraph(Graph* graph) {}
  void PostProcessGraph(Graph* graph) {}
  BlockProcessResult PreProcessBasicBlock(BasicBlock* block) {
    return BlockProcessResult::kContinue;
  }
  void PostPhiProcessing() {}

  ProcessResult Process(JumpLoop* jump, const ProcessingState&) {
    // TODO: figure out if loop needs to be revisited.
    return ProcessResult::kContinue;
  }

  ProcessResult Process(InlinedAllocation* node, const ProcessingState&) {
    // if (candidates_.contains(node)) {
    //   // TODO: figure out field count. From the InlinedAllocation maybe? Or
    //   from
    //   // the parent AllocationBlock? If needed, add a field to
    //   InlinedAllocation
    //   // for that.
    //   std::cout << "\n\n\n\nHERE: vobj = ";
    //   node->object()->Print();
    //   std::cout << "\n";
    //   Vobj* vobj = Vobj::NewDematerializedObj(zone_, 42);
    //   virtuals_.insert({node, vobj});
    // }
    return ProcessResult::kContinue;
  }

  void ProcessFieldStore(ValueNode* maybe_alloc, int offset, ValueNode* value) {
    if (InlinedAllocation* alloc = maybe_alloc->TryCast<InlinedAllocation>();
        alloc && candidates_.contains(alloc)) {
      MemoryAddress addr = MemoryAddress{alloc, offset};
      Key key;
      if (keys_mappings().contains(addr)) {
        key = keys_mappings()[addr];
      } else {
        key = memory().NewKey();
        keys_mappings().insert({addr, key});
      }
      DCHECK(key.valid());
      memory().Set(key, value);
      std::cout << "Recording value at addr " << addr << " value = " << value
                << "\n";
    } else {
      std::cout << "Nah, skipping this one\n";
    }
  }

  ProcessResult Process(StoreTaggedFieldNoWriteBarrier* node,
                        const ProcessingState&) {
    ProcessFieldStore(node->object_input().node(), node->offset(),
                      node->value_input().node());
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreTaggedFieldWithWriteBarrier* node,
                        const ProcessingState&) {
    ProcessFieldStore(node->object_input().node(), node->offset(),
                      node->value_input().node());
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreMap* node, const ProcessingState&) {
    // TODO: record map.
    return ProcessResult::kContinue;
  }

  template <class NodeT>
    requires std::is_base_of_v<NodeBase, NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState&) {
    // TODO: maybe do something for something :D
    return ProcessResult::kContinue;
  }

 private:
  // We need a SnapshotTable mapping Base+offset to value. Value is always a
  // Node I guess.

  MemoryManagerT* manager() { return static_cast<MemoryManagerT*>(this); }

  MemoryContent& memory() { return manager()->memory(); }
  ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings() {
    return manager()->keys_mappings();
  }

  Zone* zone_;
  Candidates& candidates_;
  ZoneAbslFlatHashMap<Node*, Vobj*> virtuals_;
};

class MemoryManager : public CandidateAnalyzer<MemoryManager> {
  using Base = CandidateAnalyzer<MemoryManager>;

 public:
  MemoryManager(Zone* zone, Candidates& candidates, MemoryContent& memory,
                ZoneAbslFlatHashMap<NodeBase*, Snapshot>& snapshots,
                ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings_)
      : Base(zone, candidates),
        memory_(memory),
        snapshots_(snapshots),
        keys_mappings_(keys_mappings_) {}

  template <class NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {
    // TODO: handle control flow.
    if (!memory_.IsSealed()) {
      Snapshot snapshot = memory_.Seal();
      snapshots_.insert({node, snapshot});
      std::cout << "Recording snapshot " << snapshot.data() << " for node "
                << node << "\n";
      memory_.StartNewSnapshot(snapshot);
    } else {
      // TODO: is that ok? Should only happen for the 1st node right? Maybe
      // start with a non-sealed snapshot (ie, open in PreProcessGraph) so that
      // we don't need the special case?
      memory_.StartNewSnapshot();
    }

    return Base::Process(node, state);
  }

  MemoryContent& memory() { return memory_; }
  ZoneAbslFlatHashMap<NodeBase*, Snapshot>& snapshots() { return snapshots_; }
  ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings() {
    return keys_mappings_;
  }

 private:
  MemoryContent& memory_;
  ZoneAbslFlatHashMap<NodeBase*, Snapshot>& snapshots_;
  ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings_;
};

void EscapeAnalysis::AnalyzeCandidates() {
  GraphProcessor<MemoryManager, /* visit_identity_nodes */ true> processor(
      zone_, candidates_, memory_, snapshots_, keys_mappings_);
  processor.ProcessGraph(graph_);
}

template <class EliderBaseT>
class Elider {
 public:
  void PreProcessGraph(Graph* graph) {}
  void PostProcessGraph(Graph* graph) {}
  BlockProcessResult PreProcessBasicBlock(BasicBlock* block) {
    return BlockProcessResult::kContinue;
  }
  void PostPhiProcessing() {}

  ProcessResult Process(InlinedAllocation* node, const ProcessingState&) {
    if (candidates().contains(node)) {
      std::cout << "Should remove InlinedAlloc\n";
      return ProcessResult::kRemove;
    }
    std::cout << "Nah nah, keeping InlinedAlloc\n";
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreMap* node, const ProcessingState&) {
    Node* object = node->object_input().node();
    if (object->Is<InlinedAllocation>() &&
        candidates().contains(object->Cast<InlinedAllocation>())) {
      std::cout << "Should remove InlinedAlloc\n";
      return ProcessResult::kRemove;
    }
    std::cout << "Nah nah, keeping InlinedAlloc\n";
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreTaggedFieldNoWriteBarrier* node,
                        const ProcessingState&) {
    if (InlinedAllocation* alloc =
            node->object_input().node()->TryCast<InlinedAllocation>();
        alloc && candidates().contains(alloc)) {
      return ProcessResult::kRemove;
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreTaggedFieldWithWriteBarrier* node,
                        const ProcessingState&) {
    if (InlinedAllocation* alloc =
            node->object_input().node()->TryCast<InlinedAllocation>();
        alloc && candidates().contains(alloc)) {
      return ProcessResult::kRemove;
    }
    return ProcessResult::kContinue;
  }

  maglev::ProcessResult Process(maglev::LoadTaggedField* node,
                                const maglev::ProcessingState& state) {
    return ProcessTaggedFieldLoad(node, state);
  }
  maglev::ProcessResult Process(maglev::LoadTaggedFieldForProperty* node,
                                const maglev::ProcessingState& state) {
    return ProcessTaggedFieldLoad(node, state);
  }

  template <typename T>
  maglev::ProcessResult ProcessTaggedFieldLoad(
      maglev::AbstractLoadTaggedField<T>* node,
      const maglev::ProcessingState& state) {
    std::cout << "Considering Load " << node << "\n";
    node->Print();
    std::cout << "\n";
    if (InlinedAllocation* alloc =
            node->object_input().node()->template TryCast<InlinedAllocation>();
        alloc && candidates().contains(alloc)) {
      MemoryAddress addr = MemoryAddress{alloc, node->offset()};
      std::cout << "Searching at address " << addr << "\n";
      DCHECK(keys_mappings().contains(addr));
      Key key = keys_mappings()[addr];
      ValueNode* replacement = memory().Get(key);

      node->template OverwriteWith<Identity>();
      node->change_input(0, replacement);

      // TODO: use kChange instead of kContinue.
      return ProcessResult::kContinue;
    }

    return ProcessResult::kContinue;
  }

  template <class NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {
    if constexpr (NodeT::kProperties.can_eager_deopt()) {
      UpdateDeoptFrame(node->eager_deopt_info()->top_frame());
      return ProcessResult::kContinue;
    } else if constexpr (NodeT::kProperties.can_lazy_deopt()) {
      UpdateDeoptFrame(node->lazy_deopt_info()->top_frame());
      return ProcessResult::kContinue;
    }
    // TODO: update deopt state. We'll need the shape of the object for that,
    // which we aren't currently recording anywhere.
    return ProcessResult::kContinue;
  }

 private:
  void UpdateDeoptFrame(DeoptFrame& frame) {
    // TODO: zone-allocate, don't re-compute everything.
    VirtualObject::List* virtual_objects = new VirtualObject::List();
    std::unordered_map<ValueNode*, VirtualObject*> vobj_map;

    // TODO: only use live objects.

    // Step 1: allocating the virtual object (needs to happen before setting the
    // fields to handle nested virtual objects).
    int next_id = 0;
    for (auto& [node, info] : candidates()) {
      int field_count = static_cast<int>(
          FieldCountFromByteSizeAndKind(info.byte_size, info.kind));
      std::cout << "field_count = " << field_count
                << " (byte_size=" << info.byte_size << ")\n";
      ValueNode** slots =
          zone()->template AllocateArray<ValueNode*>(field_count);
      VirtualObject* vobj = NodeBase::New<VirtualObject>(
          zone(), 0, *info.map, next_id, field_count, slots);
      std::cout << "Just created a Vobj: " << vobj << "\n";
      std::cout << "For obj : " << node << "\n";
      node->Print();
      std::cout << "\n";
      virtual_objects->Add(vobj);
      next_id++;
      vobj_map.insert({node, vobj});
    }

    // Step 2: setting the field values.
    for (auto& [node, info] : candidates()) {
      VirtualObject* vobj = vobj_map.at(node);
      int field_count = vobj->slot_count();
      std::cout << "field_count = " << field_count
                << " (byte_size=" << info.byte_size << ")\n";
      bool continue_outer = false;
      for (int i = 0; i < field_count; i++) {
        constexpr int kSkipMapField = kTaggedSize;
        int offset = kSkipMapField + i * kTaggedSize;
        MemoryAddress addr = MemoryAddress{node, offset};
        Key key = keys_mappings().at(addr);
        ValueNode* field_value = memory().Get(key);
        if (field_value == nullptr) {
          // TODO: this means that the object isn't live. It's a bit weird to do
          // it like that though.
          continue_outer = true;
          break;
        }
        if (InlinedAllocation* alloc_value =
                field_value->TryCast<InlinedAllocation>();
            alloc_value && candidates().contains(alloc_value)) {
          field_value = vobj_map.at(alloc_value);
        }
        std::cout << "For vobj=" << vobj << " offset=" << i
                  << " setting value=" << field_value << "\n";
        vobj->set(offset, field_value);
      }
      if (continue_outer) continue;
    }

    UpdateVirtualObjects(frame, *virtual_objects);
    // TODO: some nodes in the frame_states now need to be updated to point to
    // the right vobj.
    UpdateFrameState(&frame, vobj_map);
  }

  EliderBaseT* elider_base() { return static_cast<EliderBaseT*>(this); }
  Zone* zone() { return elider_base()->zone(); }
  Candidates& candidates() { return elider_base()->candidates(); }
  MemoryContent& memory() { return elider_base()->memory(); }
  ZoneAbslFlatHashMap<NodeBase*, Snapshot>& snapshots() {
    return elider_base()->snapshots();
  }
  ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings() {
    return elider_base()->keys_mappings();
  }
};

// TODO: this is not the base actually; swap the names.
class EliderBase : public Elider<EliderBase> {
  using Base = Elider<EliderBase>;

 public:
  EliderBase(Zone* zone, Candidates& candidates, MemoryContent& memory,
             ZoneAbslFlatHashMap<NodeBase*, Snapshot>& snapshots,
             ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings_,
             MaglevGraphLabeller* labeller)
      : zone_(zone),
        candidates_(candidates),
        memory_(memory),
        snapshots_(snapshots),
        keys_mappings_(keys_mappings_) {}

  template <class NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {
    if (!memory_.IsSealed()) {
      memory_.Seal();
    }
    if (snapshots_.contains(node)) {
      Snapshot snapshot = snapshots_.at(node);
      std::cout << "Will process node " << node << " with snapshot "
                << snapshot.data() << "\n";
      memory_.StartNewSnapshot(snapshot);
    } else {
      // TODO: DCHECK that this is the 1st node of the graph.
      std::cout << "Snapshot missing\n";
    }

    return Base::Process(node, state);
  }

  Zone* zone() { return zone_; }
  Candidates& candidates() { return candidates_; }
  MemoryContent& memory() { return memory_; }
  ZoneAbslFlatHashMap<NodeBase*, Snapshot>& snapshots() { return snapshots_; }
  ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings() {
    return keys_mappings_;
  }

 private:
  Zone* zone_;
  Candidates& candidates_;
  MemoryContent& memory_;
  ZoneAbslFlatHashMap<NodeBase*, Snapshot>& snapshots_;
  ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings_;
};

void EscapeAnalysis::ElideCandidates() {
  GraphProcessor<EliderBase, /* visit_identity_nodes */ true> processor(
      zone_, candidates_, memory_, snapshots_, keys_mappings_, labeller());
  processor.ProcessGraph(graph_);
}

}  // namespace v8::internal::maglev