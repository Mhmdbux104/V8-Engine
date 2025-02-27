// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/maglev/turbolev-escape-analysis.h"

#include "src/base/container-utils.h"
#include "src/interpreter/bytecode-register.h"
#include "src/maglev/maglev-graph-labeller.h"
#include "src/maglev/maglev-graph-processor.h"
#include "src/maglev/maglev-graph.h"
#include "src/maglev/maglev-interpreter-frame-state.h"
#include "src/maglev/maglev-ir.h"

namespace v8::internal::maglev {

namespace {

// TODO: extend this list.
bool IsLoad(Opcode opcode) { return opcode == Opcode::kLoadTaggedField; }

size_t FieldCountFromByteSizeAndKind(size_t byte_size, VirtualObject::Type kind) {
  switch (kind) {
    case VirtualObject::kDefault: {
     // In Maglev, the Map doesn't count as a field.
     constexpr int kMapField = 1;
     return byte_size / kTaggedSize - kMapField;
    }
    case VirtualObject::kHeapNumber:
      return 1;
    case VirtualObject::kFixedDoubleArray:
    case VirtualObject::kConsString:
      UNIMPLEMENTED();
  }
}

void UpdateVirtualObjects(DeoptFrame* deopt_frame,
                          VirtualObject::List& virtual_objects) {
  if (deopt_frame->type() == DeoptFrame::FrameType::kInterpretedFrame) {
    deopt_frame->as_interpreted().mutable_frame_state()->set_virtual_objects(
        virtual_objects);
    return;
  }
  DCHECK_NOT_NULL(deopt_frame->parent());
  return UpdateVirtualObjects(deopt_frame->parent(), virtual_objects);
}

ValueNode* UpdateValue(
    ValueNode* node, std::unordered_map<ValueNode*, VirtualObject*> vobj_map) {
  auto it = vobj_map.find(node);
  if (it != vobj_map.end()) {
    std::cout << "> Updating " << node << " ==> now becomes " << it->second << "\n";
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
        if (value->Is<VirtualObject>()) {
          std::cout << "FrameState already contains a Vobj: " << value << "\n";
        }
        value = UpdateValue(value, vobj_map);
      });
}

void UpdateFrameState(DeoptFrame* frame_state,
                      std::unordered_map<ValueNode*, VirtualObject*> vobj_map) {
  if (frame_state->parent() != nullptr) {

    // The current bug: the parent frame state may already have been updated somewhere else, in which case it will contain its own VirtualObject, and because
    // we recreate VirtualObjects everytime, there will be no correspondance between these and the ones in the current frame state.

    // One fix would be to never update frame states in place, but always clone them and modify the clone.
    // Another fix could be to not create new Vobj everywhere? Not sure about that though.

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

CompactInterpreterFrameState* CloneCompactInterpreterFrameState(
    const CompactInterpreterFrameState* input_frame_state,
    const MaglevCompilationUnit& info, Zone* zone) {
  CompactInterpreterFrameState* new_frame_state =
      zone->New<CompactInterpreterFrameState>(info,
                                              input_frame_state->liveness());
  new_frame_state->set_virtual_objects(input_frame_state->virtual_objects());

  new_frame_state->ForEachValue(
      info, [&](ValueNode*& entry, interpreter::Register reg) {
        entry = input_frame_state->GetValueOf(reg, info);
      });

  return new_frame_state;
}

InterpretedDeoptFrame* CloneInterpretedFrame(const InterpretedDeoptFrame& input_frame,
                                             DeoptFrame* parent, Zone* zone) {
  CompactInterpreterFrameState* frame_state = CloneCompactInterpreterFrameState(
      input_frame.frame_state(), input_frame.unit(), zone);

  return zone->New<InterpretedDeoptFrame>(
      input_frame.unit(), frame_state, input_frame.closure(),
      input_frame.bytecode_position(), input_frame.source_position(), parent);
}

DeoptFrame* DeepClone(const DeoptFrame& input_frame, Zone* zone) {
  DeoptFrame* parent = nullptr;
  if (input_frame.parent() != nullptr) {
    parent = DeepClone(*input_frame.parent(), zone);
  }

  switch (input_frame.type()) {
    case DeoptFrame::FrameType::kInterpretedFrame:
      return CloneInterpretedFrame(input_frame.as_interpreted(), parent, zone);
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
  //analyzer.FindCandidates();
  std::cout << "\n\nAnalyzeCandidates\n\n";
  analyzer.AnalyzeCandidates();

  std::cout << "\n\n@@@@@@@@@@@@@@@@@@@@@@ Initial candidates:\n";
  for (auto candidate : analyzer.candidates_) {
    std::cout << "Candidate: " << analyzer.labeller()->NodeId(candidate.first) << "\n";
  }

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
  void PostProcessBasicBlock(BasicBlock* block) {}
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
      // TODO: split off to check different things for different objects. For
      // instance, for StoreFixedArrayElementNoWriteBarrier, we need to check
      // that the index is Int32Constant (well, for now: long-term we'll want to
      // allow indices as well but force stack-allocation of the array in that
      // case).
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
  void PostProcessBasicBlock(BasicBlock* block) {}
  void PostPhiProcessing() {}

  ProcessResult Process(JumpLoop* jump, const ProcessingState&) {
    // TODO: figure out if loop needs to be revisited.
    return ProcessResult::kContinue;
  }

  ProcessResult Process(InlinedAllocation* node, const ProcessingState&) {
    candidates_.insert({node, CandidateInfo{Vobj::Kind::kUnknown, node->size(),
                                            std::nullopt}});
    return ProcessResult::kContinue;
  }
  ProcessResult Process(StoreMap* node, const ProcessingState&) {
    if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(node->object_input())) {
      candidates_.at(alloc).map = node->map();
      // TODO: figure out more precise type.
      candidates_.at(alloc).kind = Vobj::Kind::kDematerializedObj;
    }
    return ProcessResult::kContinue;
  }

  void ProcessFieldStore(ValueNode* base, int offset, ValueNode* value) {
    // TODO: record "dependent" allocations (cf RecordDependendAllocation)
    base = ResolveBase(base);
    if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base)) {
      MemoryAddress addr = MemoryAddress{alloc, offset};
      Key key;
      if (keys_mappings().contains(addr)) {
        key = keys_mappings()[addr];
      } else {
        key = memory().NewKey();
        keys_mappings().insert({addr, key});
      }
      DCHECK(key.valid());

      if (value->properties().is_conversion()) {
        // TODO: is that always ok?
        value->remove_use();
        value = value->input(0).node();
        value->add_use();
      }

      switch (value->opcode()) {
        case Opcode::kConstant: {
          Constant* cst = value->Cast<Constant>();
          if (cst->object().IsHeapNumber()) {
            // TODO: we could unwrap the heapnumber. But, at this point it might not matter anymore: it has already been created :/
          } 
        }
        break;

        default:
        break;
      }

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

  ProcessResult Process(StoreFixedArrayElementNoWriteBarrier* node,
                        const ProcessingState&) {
    // TODO: handle non-constant indices. This will require stack-allocating the
    // array.
    DCHECK(node->index_input().node()->Is<Int32Constant>());
    int index = node->index_input().node()->Cast<Int32Constant>()->value();
    int offset = OFFSET_OF_DATA_START(FixedArray) + index * kTaggedSize;
    ProcessFieldStore(node->elements_input().node(), offset,
                      node->value_input().node());
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreFloat64* node,
                        const ProcessingState&) {
    ProcessFieldStore(node->object_input().node(), node->offset(),
                      node->value_input().node());
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreDoubleField* node,
                        const ProcessingState&) {
    ProcessFieldStore(node->object_input().node(), node->offset(),
                      node->value_input().node());
    return ProcessResult::kContinue;
  }

  ProcessResult Process(CheckMaps* node,
                        const ProcessingState&) {
    ValueNode* base = ResolveBase(node->receiver_input());
    if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base)) {
      CandidateInfo alloc_info = candidates_.at(alloc);
      DCHECK(alloc_info.map.has_value());
      for (compiler::MapRef map : node->maps()) {
        if (map == alloc_info.map.value()) {
          // TODO: with loop phis, this may not be yet true. I think that it
          // might make sense to have this early check, because it allows to
          // prevent some lowering, but at the same time, we'll need to still
          // have some kind of CheckMaps at the end, but which will take a
          // single map as input rather than an object.
          return ProcessResult::kContinue;
        }
      }
      // No maps matched.
      candidates_.erase(alloc);
    }
    return ProcessResult::kContinue;
  }


  template <class NodeT>
    requires std::is_base_of_v<NodeBase, NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState&) {
    // TODO: invalidate.
    return ProcessResult::kContinue;
  }

 private:

  ValueNode* ResolveBase(Input& input) {
    return ResolveBase(input.node());
  }
  ValueNode* ResolveBase(ValueNode* node) {
    switch (node->opcode()) {
      case Opcode::kLoadTaggedField: {
        LoadTaggedField* load = node->Cast<LoadTaggedField>();
        ValueNode* base = ResolveBase(load->object_input());
        if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base)) {
          // TODO: might need the loop? Not if we normalize before inserting
          // into the table though.
          MemoryAddress addr = MemoryAddress{alloc, load->offset()};
          if (Key key = TryGetKeyFor(addr); key.valid()) {
            if  (ValueNode* new_val = memory().Get(key)) {
              return new_val;
            }
          }
        }
        return node;
      }

      case Opcode::kIdentity:
      // Just checking. If needed, this is easy to support: just return the input.
      UNREACHABLE();

      default:
        return node;
    }
  }

  Key TryGetKeyFor(MemoryAddress addr) {
    auto key_it = keys_mappings().find(addr);
    if (key_it != keys_mappings().end()) {
      return key_it->second;
    }
    return Key{};
  }

  InlinedAllocation* TryGetCandidateInlinedAllocation(Input& input) {
    return TryGetCandidateInlinedAllocation(input.node());
  }

  InlinedAllocation* TryGetCandidateInlinedAllocation(ValueNode* node) {
    if (InlinedAllocation* alloc = node->TryCast<InlinedAllocation>()) {
      if (candidates_.contains(alloc)) {
        return alloc;
      }
    }
    return nullptr;
  }

  // We need a SnapshotTable mapping Base+offset to value. Value is always a
  // Node I guess.

  MemoryManagerT* manager() { return static_cast<MemoryManagerT*>(this); }

  MemoryContent& memory() { return manager()->memory(); }
  ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings() {
    return manager()->keys_mappings();
  }
  ZoneAbslFlatHashMap<BasicBlock*, ZoneVector<EscapeAnalysisPhi*>*>& new_phis() {
    return manager()->new_phis();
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
                ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings_, 
                ZoneAbslFlatHashMap<BasicBlock*, ZoneVector<EscapeAnalysisPhi*>*>& new_phis ,
                MaglevGraphLabeller* labeller)
      : Base(zone, candidates),
        zone_(zone),
        memory_(memory),
        snapshots_(snapshots),
        block_snapshots_(zone),
        keys_mappings_(keys_mappings_),
        new_phis_(new_phis),
        labeller_(labeller) {}

  BlockProcessResult PreProcessBasicBlock(BasicBlock* block) {
    // TODO: clear new_phis() maybe? (for revisits for loops)
    // or, maybe we should reuse previously created phis?
    DCHECK(!new_phis().contains(block));

    std::cout << "Preparing memory for block " << labeller()->BlockId(block) << "\n";
    DCHECK(memory_.IsSealed());
    base::SmallVector<Snapshot, 4> predecessors_snapshots_;
    block->ForEachPredecessor([&](BasicBlock* pred) {
      // TODO: this will break with loops.
      DCHECK(block_snapshots_.contains(pred));
      predecessors_snapshots_.push_back(block_snapshots_.at(pred));
      std::cout << " > pred: " << labeller()->BlockId(pred) << " -- snapshot=" << block_snapshots_.at(pred).data() << "\n";
    });
    int predecessor_count = static_cast<int>(predecessors_snapshots_.size());

    auto merge_memory =
        [&](Key key,
            base::Vector<ValueNode* const > predecessors) -> ValueNode* {
      // TODO: check if one is invalid or if they are all equal?
      std::cout << " >> Will need a Phi. Predecessors: \n";
      EscapeAnalysisPhi* phi =
          NodeBase::New<EscapeAnalysisPhi>(zone(), predecessor_count);
      for (int i = 0; i < predecessor_count; i++) {
        phi->set_input(i, predecessors[i]);
        std::cout << " >>> " << labeller()->NodeId(predecessors[i]) << " : ";
         predecessors[i]->Print();
         std::cout << "\n";
      }
      RegisterNewPhi(phi, block);
      return phi;
    };

    memory_.ThisStartNewSnapshot(base::VectorOf(predecessors_snapshots_), merge_memory);


    return BlockProcessResult::kContinue;
  }

  void PostProcessBasicBlock(BasicBlock* block) {
    DCHECK(!memory_.IsSealed());
    block_snapshots_.insert({block, memory_.Seal()});
    std::cout << "Sealing snapshot for block " << labeller()->BlockId(block)
              << " -- snapshot=" << block_snapshots_.at(block).data() << "\n";
  }

  template <class NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {
    // TODO: maybe we don't need to record for every node? However, currently,
    // we need to record for:
    //
    //  - deopting node, to be able to patch the deopt state.
    //
    //  - elided node to be able to ResolveBase. But this might be simplified by
    //    keeping a "replacement table" on the side, rather than creating snapshots.
    if (!memory_.IsSealed()) {
      DCHECK(!memory_.IsSealed());
      Snapshot snapshot = memory_.Seal();
      std::cout << "Recording snapshot " << snapshot.data() << " for node "
                << node << "\n";
      snapshots_.insert({node, snapshot});

      // Continuing like nothing happened.
      memory_.StartNewSnapshot(snapshot);
    }

    return Base::Process(node, state);
  }

  void RegisterNewPhi(EscapeAnalysisPhi* phi, BasicBlock* block) {
    std::cout << "Will register new phi " << phi << " in block b"
              << labeller()->BlockId(block) << "\n";
    ZoneVector<EscapeAnalysisPhi*>* current_new_phis;
    if (new_phis().contains(block)) {
      current_new_phis = new_phis().at(block);
    } else {
       current_new_phis = zone_->New<ZoneVector<EscapeAnalysisPhi*>>(zone_);
       new_phis().insert({block, current_new_phis});
    }

    std::cout << "Registering!\n";
    current_new_phis->push_back(phi);
  }

  Zone* zone() { return zone_; }
  MemoryContent& memory() { return memory_; }
  ZoneAbslFlatHashMap<NodeBase*, Snapshot>& snapshots() { return snapshots_; }
  ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings() {
    return keys_mappings_;
  }
  ZoneAbslFlatHashMap<BasicBlock*, ZoneVector<EscapeAnalysisPhi*>*>& new_phis() {
    return new_phis_;
  }
  MaglevGraphLabeller* labeller() { return labeller_; }

 private:
 Zone* zone_;
  MemoryContent& memory_;
  ZoneAbslFlatHashMap<NodeBase*, Snapshot>& snapshots_;
  ZoneAbslFlatHashMap<BasicBlock*, Snapshot> block_snapshots_;
  ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings_;
  ZoneAbslFlatHashMap<BasicBlock*, ZoneVector<EscapeAnalysisPhi*>*>& new_phis_;
  MaglevGraphLabeller* labeller_;
};

void EscapeAnalysis::AnalyzeCandidates() {
  GraphProcessor<MemoryManager, /* visit_identity_nodes */ true> processor(
      zone_, candidates_, memory_, snapshots_, keys_mappings_, new_phis_, labeller());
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
  void PostProcessBasicBlock(BasicBlock* block) {}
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
    ValueNode* base = ResolveBase(node->object_input());
    if (TryGetCandidateInlinedAllocation(base)) {
      std::cout << "Should remove InlinedAlloc\n";
      return ProcessResult::kRemove;
    }
    std::cout << "Nah nah, keeping InlinedAlloc\n";
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreTaggedFieldNoWriteBarrier* node,
                        const ProcessingState&) {
    ValueNode* base = ResolveBase(node->object_input());
    if (TryGetCandidateInlinedAllocation(base)) {
      return ProcessResult::kRemove;
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreTaggedFieldWithWriteBarrier* node,
                        const ProcessingState&) {
    ValueNode* base = ResolveBase(node->object_input());
    if (TryGetCandidateInlinedAllocation(base)) {
      return ProcessResult::kRemove;
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreFixedArrayElementNoWriteBarrier* node,
                        const ProcessingState&) {
    std::cout << "Elider: processing " << labeller()->NodeId(node) << "\n";
    DCHECK(node->index_input().node()->Is<Int32Constant>());
    ValueNode* base = ResolveBase(node->elements_input());
    std::cout << "Resolved base: " << labeller()->NodeId(base) << "\n";
    if (TryGetCandidateInlinedAllocation(base)) {
      return ProcessResult::kRemove;
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreFloat64* node, const ProcessingState&) {
    ValueNode* base = ResolveBase(node->object_input());
    if (TryGetCandidateInlinedAllocation(base)) {
      return ProcessResult::kRemove;
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreDoubleField* node,
                        const ProcessingState&) {
    ValueNode* base = ResolveBase(node->object_input());
    if (TryGetCandidateInlinedAllocation(base)) {
      return ProcessResult::kRemove;
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(CheckMaps* node,
                        const ProcessingState&) {
    ValueNode* base = ResolveBase(node->receiver_input());
    if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base)) {
      // TODO: we shouldn't be checking alloc_info but the map instead.
      CandidateInfo alloc_info = candidates().at(alloc);
      DCHECK(alloc_info.map.has_value());
      for (compiler::MapRef map : node->maps()) {
        if (map == alloc_info.map.value()) {
          return ProcessResult::kRemove;
        }
      }
      // TODO: actually, if the map now a Phi, this can happen.
      UNREACHABLE();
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
    std::cout << "Considering Load id=" << labeller()->NodeId(node) << "\n";
    node->Print();
    std::cout << "\n";
    ValueNode* base = ResolveBase(node->object_input());
    std::cout << "Resolved base: ";
    base->Print();
    std::cout << "\n";
    if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base)) {
      USE(alloc); // TODO: remove
      std::cout << "Remove node " << labeller()->NodeId(node) << "\n";
      MemoryAddress addr = MemoryAddress{alloc, node->offset()};
      std::cout << "Searching at address " << addr << "\n";
      DCHECK(keys_mappings().contains(addr));
      Key key = keys_mappings()[addr];
      ValueNode* replacement = memory().Get(key);

      // TODO: replace by Identity instead to make it easier in Process(NodeT)
      // to replace nodes?
      //return ProcessResult::kRemove;
      if (!IsStillInTheGraph(replacement)) {
        // TODO: maybe also kill?
        return ProcessResult::kRemove;
      }

      node->template OverwriteWith<Identity>();
      node->change_input(0, replacement);

      // // TODO: use kChange instead of kContinue.
      return ProcessResult::kContinue;
    }

    return ProcessResult::kContinue;
  }

  bool IsStillInTheGraph(ValueNode* node) {
    if (TryGetCandidateInlinedAllocation(node)) {
      return false;
    }
    // Is that really enough?
    return true;
  }

  template <class NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {
    // Updatind deopt state.
    if constexpr (NodeT::kProperties.can_eager_deopt()) {
      UpdateEagerDeoptInfo(node);
      return ProcessResult::kContinue;
    } else if constexpr (NodeT::kProperties.can_lazy_deopt()) {
      std::cout << "\n\nWill update LazyDeoptFrame for " << labeller()->NodeId(node)
                << "\n";
      UpdateLazyDeoptInfo(node);
      return ProcessResult::kContinue;
    }

    // Updating inputs (since we've removed some nodes, it's possible that one
    // of the input has been replaced).
    for (int i = 0; i < node->input_count(); i++) {

    }

    return ProcessResult::kContinue;
  }

  template <class NodeT>
  void UpdateEagerDeoptInfo(NodeT* node) {
    static_assert(NodeT::kProperties.can_eager_deopt());
    DeoptFrame* new_frame_state =
        DeepClone(node->eager_deopt_info()->top_frame(), zone());
    node->SetEagerDeoptInfo(
          zone(), *new_frame_state,
          node->eager_deopt_info()->feedback_to_update());
    UpdateDeoptFrame(new_frame_state);
  }

  template <class NodeT>
  void UpdateLazyDeoptInfo(NodeT* node) {
    static_assert(NodeT::kProperties.can_lazy_deopt());
    DeoptFrame* new_frame_state =
        DeepClone(node->lazy_deopt_info()->top_frame(), zone());
    node->SetLazyDeoptInfo(
          zone(), *new_frame_state,
          node->lazy_deopt_info()->result_location(),
          node->lazy_deopt_info()->result_size(),
          node->lazy_deopt_info()->feedback_to_update());
    UpdateDeoptFrame(new_frame_state);
  }

 private:
  // TODO: don't duplicate with other class (the following functions are
  // copy-paste from the analysis).
  ValueNode* ResolveBase(Input& input) {
    return ResolveBase(input.node());
  }
  ValueNode* ResolveBase(ValueNode* node) {
    std::cout << "ResolveBase(" << labeller()->NodeId(node) << ")\n";
    switch (node->opcode()) {
      case Opcode::kLoadTaggedField: {
        LoadTaggedField* load = node->Cast<LoadTaggedField>();
        ValueNode* base = ResolveBase(load->object_input());
        // TODO: actually, we should call ResolveBase on the object_input as well.
        if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base)) {
          // TODO: might need the loop? Not if we normalize before inserting
          // into the table though.
          MemoryAddress addr = MemoryAddress{alloc, load->offset()};
          if (Key key = TryGetKeyFor(addr); key.valid()) {
            if  (ValueNode* new_val = memory().Get(key)) {
              std::cout << " ==> new_base: " << labeller()->NodeId(new_val) << "\n";
              return new_val;
            } else {
            std::cout << "Cannot resolve: got nullptr for key\n";
            }
          } else {
            std::cout << "Cannot resolve: key not found\n";
          }
        } else {
          std::cout << "Cannot resolve: load base is not alloc\n";
        }
        return node;
      }

      case Opcode::kIdentity: {
        return ResolveBase(node->input(0));
      }

      default:
      std::cout << "Base is not LoadTaggedField; skipping\n";
        return node;
    }
  }
    Key TryGetKeyFor(MemoryAddress addr) {
    auto key_it = keys_mappings().find(addr);
    if (key_it != keys_mappings().end()) {
      return key_it->second;
    }
    return Key{};
  }
  InlinedAllocation* TryGetCandidateInlinedAllocation(Input& input) {
    return TryGetCandidateInlinedAllocation(input.node());
  }
  InlinedAllocation* TryGetCandidateInlinedAllocation(ValueNode* node) {
    if (InlinedAllocation* alloc = node->TryCast<InlinedAllocation>()) {
      if (candidates().contains(alloc)) {
        return alloc;
      }
    }
    return nullptr;
  }

  void UpdateDeoptFrame(DeoptFrame* frame) {
    // TODO: zone-allocate, don't re-compute everything.
    VirtualObject::List* virtual_objects = new VirtualObject::List();
    std::unordered_map<ValueNode*, VirtualObject*> vobj_map;

    // TODO: only use live objects.

    // Step 1: allocating the virtual object (needs to happen before setting the
    // fields to handle nested virtual objects).
    int next_id = 0;
    for (auto& [node, info] : candidates()) {
      VirtualObject::Type kind = node->object()->type();
      int field_count = static_cast<int>(
          FieldCountFromByteSizeAndKind(info.byte_size, kind));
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
    UpdateFrameState(frame, vobj_map);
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
  MaglevGraphLabeller* labeller() { return elider_base()->labeller();}
};

// TODO: this is not the base actually; swap the names.
class EliderBase : public Elider<EliderBase> {
  using Base = Elider<EliderBase>;

 public:
  EliderBase(Zone* zone, Candidates& candidates, MemoryContent& memory,
             ZoneAbslFlatHashMap<NodeBase*, Snapshot>& snapshots,
             ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings_,
             ZoneAbslFlatHashMap<BasicBlock*, ZoneVector<EscapeAnalysisPhi*>*>& new_phis,
             MaglevGraphLabeller* labeller)
      : zone_(zone),
        candidates_(candidates),
        memory_(memory),
        snapshots_(snapshots),
        keys_mappings_(keys_mappings_),
        new_phis_(new_phis),
        labeller_(labeller) {}

  void PostProcessBasicBlock(BasicBlock* block) {
    std::cout << "EliderBase::PostProcessBasicBlock b" << labeller()->BlockId(block) << "\n";
    if (new_phis_.contains(block)) {
      std::cout << "Yea, will insert some phis!\n";
      block->nodes().insert(block->nodes().begin(),
                            new_phis_.at(block)->begin(),
                            new_phis_.at(block)->end());
                            
      // TODO: do we need to register? Maybe register later? idk                      
      for (EscapeAnalysisPhi* phi : *new_phis_.at(block)) {
        labeller()->RegisterNode(phi);
      }
    } else {
      std::cout << "No phis register for block " << labeller()->BlockId(block) << "\n";
    }
  }

  template <class NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {

    // if constexpr (NodeT::kProperties.can_eager_deopt() ||
    //               NodeT::kProperties.can_lazy_deopt()) {
    if (snapshots_.contains(node)) {
      if (!memory_.IsSealed()) memory_.Seal();
      DCHECK(snapshots_.contains(node));
      Snapshot snapshot = snapshots_.at(node);
      std::cout << "Will process node " << node << " with snapshot "
                << snapshot.data() << "\n";
      memory_.StartNewSnapshot(snapshot);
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
  ZoneAbslFlatHashMap<BasicBlock*, ZoneVector<EscapeAnalysisPhi*>*>& new_phis() { return new_phis_; }
  MaglevGraphLabeller* labeller() { return labeller_; }

 private:
  Zone* zone_;
  Candidates& candidates_;
  MemoryContent& memory_;
  ZoneAbslFlatHashMap<NodeBase*, Snapshot>& snapshots_;
  ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings_;
  ZoneAbslFlatHashMap<BasicBlock*, ZoneVector<EscapeAnalysisPhi*>*>& new_phis_;
  MaglevGraphLabeller* labeller_;
};

void EscapeAnalysis::ElideCandidates() {
  GraphProcessor<EliderBase, /* visit_identity_nodes */ true> processor(
      zone_, candidates_, memory_, snapshots_, keys_mappings_, new_phis_, labeller());
  processor.ProcessGraph(graph_);
}

}  // namespace v8::internal::maglev