// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/maglev/turbolev-escape-analysis.h"

#include "src/base/container-utils.h"
#include "src/interpreter/bytecode-register.h"
#include "src/maglev/maglev-graph-labeller.h"
#include "src/maglev/maglev-graph-printer.h"
#include "src/maglev/maglev-graph-processor.h"
#include "src/maglev/maglev-graph.h"
#include "src/maglev/maglev-interpreter-frame-state.h"
#include "src/maglev/maglev-ir.h"

namespace v8::internal::maglev {

#ifdef DEBUG
#define TRACE(msg)                                 \
  do {                                             \
    if (v8_flags.trace_turbolev_escape_analysis) { \
      StdoutStream() << msg << std::endl;          \
    }                                              \
  } while (false)
#define PRINT_NODE(n) PrintNode(labeller(), n)
#define NODE_ID(n) labeller()->NodeId(n)
#define BLOCK_ID(b) labeller()->BlockId(b)
#else
#define TRACE(msg)
#define PRINT_NODE(n)
#define NODE_ID(n)
#define BLOCK_ID(b)
#endif
namespace {

// TODO: extend this list.
// bool IsLoad(Opcode opcode) { return opcode == Opcode::kLoadTaggedField; }

size_t FieldCountFromByteSizeAndKind(size_t byte_size, VirtualObject::Type kind) {
  // TODO: can't we get this from the initial VirtualObject from the ALlocation?
  switch (kind) {
    case VirtualObject::kDefault: {
     // In Maglev, the Map doesn't count as a field.
     constexpr int kMapField = 1;
     return byte_size / kTaggedSize - kMapField;
    }
    case VirtualObject::kHeapNumber:
      return 1;
    case VirtualObject::kFixedDoubleArray: {

     size_t r =  (byte_size - FixedArrayBase::kHeaderSize) / kDoubleSize;
      std::cout << "ççççççççççççççççççççççççççççççççççç I think that the size of this FixedDoubleArray is: " << r << "\n";
     return r;
    }
    case VirtualObject::kConsString:
      UNIMPLEMENTED();

    case VirtualObject::kNonConstFixedDoubleArray:
      UNREACHABLE();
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

    // OLD COMMENT (now fixed by cloning all frame states):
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
  analyzer.AnalyzeCandidates();
  analyzer.ElideCandidates();
}






























// TODO: in there, figure out which loop phis we need.
template <class MemoryManagerT>
class CandidateAnalyzer {
 public:
  CandidateAnalyzer(Zone* zone, Candidates& candidates)
      : zone_(zone),
        candidates_(candidates),
        virtuals_(zone),
        alloc_dependencies_(zone) {}

  void PreProcessGraph(Graph* graph) {}
  void PostProcessGraph(Graph* graph) {}
  BlockPreProcessResult PreProcessBasicBlock(BasicBlock* block) {
    return BlockPreProcessResult::kContinue;
  }
  BlockPostProcessResult PostProcessBasicBlock(BasicBlock* block) { return BlockPostProcessResult::kContinue; }
  void PostPhiProcessing() {}

  ProcessResult Process(InlinedAllocation* node, const ProcessingState&) {
    TRACE("Recording potential candidate " <<  PRINT_NODE(node));
    candidates_.insert({node, CandidateInfo{Vobj::Kind::kUnknown, node->size(),
                                            std::nullopt}});
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreMap* node, const ProcessingState&) {
    if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(node->object_input())) {
      TRACE("Recording map for candidate " << NODE_ID(alloc));
      candidates_.at(alloc).map = node->map();
      // TODO: figure out more precise type.
      candidates_.at(alloc).kind = Vobj::Kind::kDematerializedObj;
    }
    return ProcessResult::kContinue;
  }

  void ProcessFieldStore(ValueNode* base, int offset, ValueNode* value) {
    TRACE("ProcessFieldStore: base=" << NODE_ID(base)
                                     << " offset=" << offset
                                     << " value=" << NODE_ID(value));
    // TODO: also resolve {value}?
    // TODO: record "dependent" allocations (cf RecordDependendAllocation)
    base = ResolveBase(base);
    if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base)) {
      TRACE(" > base is actually candidate:" << NODE_ID(base) << " => recording");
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
        // TODO: what was the idea here? It's not working well because it leads
        // to inconsistent types: users were expecting tagged values but now get
        // untagged values...

        // TODO: we can call remove_use, because when we revisit a loop, this
        // would remove multiple times the same uses.
        // value->remove_use();
        // value = value->input(0).node();
        // value->add_use();
        // TRACE(" > unwrapping conversion on value. new value=" << NODE_ID(value));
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

      if (InlinedAllocation* value_alloc =
              TryGetCandidateInlinedAllocation(value)) {
        TRACE(" > Value is candidate:" << NODE_ID(value_alloc)
                                       << " => recording dependency");
        RecordDependentAllocation(alloc, value_alloc);
      }

      memory().Set(key, value);
    } else {
      // TODO: invalidate value!!!
      TRACE(" > base is not candidate; ignoring.");
    }
  }

  ProcessResult Process(StoreTaggedFieldNoWriteBarrier* node,
                        const ProcessingState&) {
    TRACE("Process " << PRINT_NODE(node));
    ProcessFieldStore(node->object_input().node(), node->offset(),
                      node->value_input().node());
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreTaggedFieldWithWriteBarrier* node,
                        const ProcessingState&) {
    TRACE("Process " << PRINT_NODE(node));
    ProcessFieldStore(node->object_input().node(), node->offset(),
                      node->value_input().node());
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreFixedArrayElementNoWriteBarrier* node,
                        const ProcessingState&) {
    TRACE("Process " <<PRINT_NODE(node));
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
    TRACE("Process " <<PRINT_NODE(node));
    ProcessFieldStore(node->object_input().node(), node->offset(),
                      node->value_input().node());
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreDoubleField* node,
                        const ProcessingState&) {
    TRACE("Process " <<PRINT_NODE(node));
    ProcessFieldStore(node->object_input().node(), node->offset(),
                      node->value_input().node());
    return ProcessResult::kContinue;
  }

  // ProcessResult Process(StoreFixedDoubleArrayElement* node,
  //                       const ProcessingState&) {
  //   // TODO: handle non-constant indices. This will require stack-allocating the
  //   // array.
  //   if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(ResolveBase(node->elements_input()))) {
  //     candidates_[alloc].kind = Vobj::Kind::kFixedDoubleArray;
  //   }
  //   DCHECK(node->index_input().node()->Is<Int32Constant>());
  //   int index = node->index_input().node()->Cast<Int32Constant>()->value();
  //   int offset = OFFSET_OF_DATA_START(FixedDoubleArray) + index * kDoubleSize;
  //   std::cout << "øøøøøøøøøøøøøøøøøøøøøøøøøøøøøøø Offset of store: " << offset << "\n";
  //   ProcessFieldStore(node->elements_input().node(), offset,
  //                     node->value_input().node());
  //   return ProcessResult::kContinue;
  // }


  ProcessResult Process(CheckMaps* node,
                        const ProcessingState&) {
    TRACE("Process " <<PRINT_NODE(node));
    ValueNode* base = ResolveBase(node->receiver_input());
    if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base)) {
      TRACE(" > receiver is candidate:" << NODE_ID(alloc));
      CandidateInfo alloc_info = candidates_.at(alloc);
      DCHECK(alloc_info.map.has_value());
      for (compiler::MapRef map : node->maps()) {
        if (map == alloc_info.map.value()) {
          TRACE(" > object has correct map.");
          // TODO: with loop phis, this may not be yet true. I think that it
          // might make sense to have this early check, because it allows to
          // prevent some lowering, but at the same time, we'll need to still
          // have some kind of CheckMaps at the end, but which will take a
          // single map as input rather than an object.
          return ProcessResult::kContinue;
        }
      }
      // No maps matched.
      // TODO: replace by unconditional deopt? Or just remove from candidate,
      // this there is a good chance that after the deopt, the object doesn't
      // have the expected shape, which will lead to surprising behavior in the
      // analysis?
      TRACE(" > object doesn't have the correct map. Removing from candidates");
      candidates_.erase(alloc);
    }
    return ProcessResult::kContinue;
  }


  ProcessResult Process(LoadTaggedField* node,
                        const ProcessingState&) {
    // Not marking base as escaping.
    return ProcessResult::kContinue;
  }

  ProcessResult Process(LoadTaggedFieldForProperty* node,
                        const ProcessingState&) {
    // Not marking base as escaping.
    return ProcessResult::kContinue;
  }

  ProcessResult Process(LoadFixedArrayElement* node,
                        const ProcessingState&) {
    // TODO: mark as escaping if index is not constant.
    return ProcessResult::kContinue;
  }

  ProcessResult Process(LoadFixedDoubleArrayElement* node,
                        const ProcessingState&) {
    ValueNode* base = ResolveBase(node->elements_input());
    if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base)) {
      if (!node->index_input().node()->Is<Int32Constant>()) {
        // TODO: consider allowing non-constant indices and stack-allocate the
        // array in that case.
        MarkAsEscaped(alloc);
      }
    }
    return ProcessResult::kContinue;
  }




  template <class NodeT>
    requires std::is_base_of_v<NodeBase, NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState&) {
    for (Input& input : *node) {
      ValueNode* input_node = ResolveBase(input);
      if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(input_node)) {
        MarkAsEscaped(alloc);
      }
    }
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
    // TODO: actually, call ResolveBase here, instead of in the callers, no?
    DCHECK_EQ(node, ResolveBase(node));
    if (InlinedAllocation* alloc = node->TryCast<InlinedAllocation>()) {
      if (candidates_.contains(alloc)) {
        return alloc;
      }
    }
    return nullptr;
  }

    // {value} is being stored into {base}. As a result, if {base} is not
  // escaped, then {value} cannot be escaped either.
  void RecordDependentAllocation(InlinedAllocation* base,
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
    TRACE("Marking candidate:" << NODE_ID(alloc) << " as escaping");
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
  MaglevGraphLabeller* labeller() { return  manager()->labeller(); }

  Zone* zone_;
  Candidates& candidates_;
  ZoneAbslFlatHashMap<Node*, Vobj*> virtuals_;

  ZoneUnorderedMap<InlinedAllocation*, ZoneUnorderedSet<InlinedAllocation*>*>
      alloc_dependencies_;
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
        labeller_(labeller),
        already_revisited_loops_(zone) {}

  BlockPreProcessResult PreProcessBasicBlock(BasicBlock* block) {
    TRACE("PreProcessBasicBlock " << BLOCK_ID(block));
    // TODO: clear new_phis() maybe? (for revisits for loops)
    // or, maybe we should reuse previously created phis?
    auto new_phis_it = new_phis().find(block);
    if (new_phis_it != new_phis().end()) {
      // We are revisiting this block because of a loop.
      TRACE("> clearing previous new Phis");
      new_phis_it->second->clear();
    }

    CreateSnapshotFor(block);

    // if (block->is_loop()) {
    //   Snapshot snapshot = memory_.Seal();
    //   loop_headers_start_snapshots_.insert({block, snapshot});
    //   memory_.StartNewSnapshot(snapshot);
    // }

    return BlockPreProcessResult::kContinue;
  }

  bool CreateSnapshotFor(BasicBlock* block) {
    TRACE("> CreateSnapshotFor " << BLOCK_ID(block));
    DCHECK(memory_.IsSealed());
    base::SmallVector<Snapshot, 4> predecessors_snapshots;
    block->ForEachPredecessor([&](BasicBlock* pred) {
      // TODO: this will break with loops.
      auto it = block_snapshots_.find(pred);
      DCHECK_IMPLIES(it == block_snapshots_.end(), block->is_loop());
      if (it != block_snapshots_.end()) {
        predecessors_snapshots.push_back(it->second);
      } else {
        // If we are visiting a loop header for the 1st time, then the backedge
        // predecessor won't have a value yet.
        DCHECK(block->is_loop() &&
               pred == block->predecessor_at(block->predecessor_count() - 1));
      }
      // DCHECK(block_snapshots_.contains(pred));
      // predecessors_snapshots_.push_back(block_snapshots_.at(pred));
      // std::cout << " > pred: " << labeller()->BlockId(pred) << " --
      // snapshot=" << block_snapshots_.at(pred).data() << "\n";
    });

    return CreateSnapshotFor(base::VectorOf(predecessors_snapshots), block);
  }

  bool CreateSnapshotFor(base::Vector<const Snapshot> predecessors_snapshots,
                         BasicBlock* block) {
    int predecessor_count = predecessors_snapshots.length();

    bool created_phi = false;
    auto merge_memory =
        [&](Key key,
            base::Vector<ValueNode* const> predecessors) -> ValueNode* {
      // TODO: handle loops with multiple forward edge
      // TODO: check if one is invalid or if they are all equal?
      if (block == nullptr) {
        // This function is being called to check if a loop needs to be
        // revisited. We are merged the old loop header entry snapshot with the
        // new loop header entry snapshot --> we don't need/want to create phis.
        created_phi = true;
        #ifdef DEBUG
        TRACE(">> Would need a phi (but not creating it). Predecessors:");
        for (auto pred : predecessors) {
          TRACE(">>> " << PRINT_NODE(pred));
        }
        #endif
        return nullptr;
      }
      // TODO: check same representation for all inputs; if not, remove
      // candidate.
      EscapeAnalysisPhi* phi =
          NodeBase::New<EscapeAnalysisPhi>(zone(), predecessor_count);
#ifdef DEBUG
      labeller()->RegisterNode(phi);
#endif
      for (int i = 0; i < predecessor_count; i++) {
        phi->set_input(i, predecessors[i]);
      }
      phi->change_representation(predecessors[0]->value_representation());
      TRACE(">> Created new phi: " << PRINT_NODE(phi));
      created_phi = true;
      RegisterNewPhi(phi, block);
      return phi;
    };

    memory_.ThisStartNewSnapshot(base::VectorOf(predecessors_snapshots),
                                 merge_memory);

    return created_phi;
  }

  BlockPostProcessResult PostProcessBasicBlock(BasicBlock* block) {
    DCHECK(!memory_.IsSealed());
    // TODO: avoid the erase+insert pattern by using a map of MaybeSnapshot so
    // that operator[] can be used instead.
    block_snapshots_.erase(block);
    block_snapshots_.insert({block, memory_.Seal()});
    TRACE("Sealing snapshot for block " << BLOCK_ID(block) << " snapshot:"
                                        << block_snapshots_.at(block).data());

    // TODO: aren't we creating way too many snapshots here??
    if (JumpLoop* jump_loop = block->control_node()->TryCast<JumpLoop>()) {
      BasicBlock* loop_header = jump_loop->target();
      if (!already_revisited_loops_.contains(loop_header)) {
        if (CreateSnapshotFor(loop_header)) {
          TRACE("> Will revisit loop");
          already_revisited_loops_.insert(loop_header);

          // TODO: save and reuse this snapshot?
          memory_.Seal();
           return BlockPostProcessResult::kRevisitLoop;

          // TODO: save this snapshot?

          // TODO: Save the snapshot to avoid duplicated work?
          // Snapshot old_header_snapshot =
          //     loop_headers_start_snapshots_.at(loop_header);

          // bool loop_has_phis = CreateSnapshotFor(loop_header);
          // if (!loop_has_phis) {
          //   // TODO: maybe we still need to revisit, because previous
          //   snapshots
          //   // could have become obsolete? Not sure.

          //   // Discarding snapshot.
          //   memory_.Seal();
          //   return BlockPostProcessResult::kContinue;
          // }

        //   Snapshot new_loop_start_snapshot = memory_.Seal();

        //   bool would_need_phi = CreateSnapshotFor(
        //       base::VectorOf<Snapshot>(
        //           {old_header_snapshot, new_loop_start_snapshot}),
        //       nullptr);
        //   // Discarding this snapshot
        //   memory_.Seal();

        //   if (would_need_phi) {
        //     // Yea, need to revisit loop.
        //     return BlockPostProcessResult::kRevisitLoop;
        //   }
        // } else {
        //   // Maybe we still need to revisit the loop no? Is the condition right?
        //   memory_.Seal();
        }
      }
    }

    return BlockPostProcessResult::kContinue;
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
      TRACE("Recording snapshot for node "
            << NODE_ID(node) << " -- snapshot:" << snapshot.data());
      // TODO: erase + insert feels like a weird pattern. Maybe, instead, use a
      // hash of MaybeSnapshot so that operator[] can be used?
      snapshots_.erase(node);
      snapshots_.insert({node, snapshot});

      // Continuing like nothing happened.
      memory_.StartNewSnapshot(snapshot);
    }

    return Base::Process(node, state);
  }

  void RegisterNewPhi(EscapeAnalysisPhi* phi, BasicBlock* block) {
    ZoneVector<EscapeAnalysisPhi*>* current_new_phis;
    if (new_phis().contains(block)) {
      current_new_phis = new_phis().at(block);
    } else {
       current_new_phis = zone_->New<ZoneVector<EscapeAnalysisPhi*>>(zone_);
       new_phis().insert({block, current_new_phis});
    }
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

  // TODO: this isn't enough for nested loops.
  ZoneAbslFlatHashSet<BasicBlock*> already_revisited_loops_;
};

void EscapeAnalysis::AnalyzeCandidates() {
  TRACE("EscapeAnalysis::AnalyzeCandidates");
  GraphProcessor<MemoryManager, /* visit_identity_nodes */ true> processor(
      zone_, candidates_, memory_, snapshots_, keys_mappings_, new_phis_,
      labeller());
  processor.ProcessGraph(graph_);

#ifdef DEBUG
  if (v8_flags.trace_turbolev_escape_analysis) {
    StdoutStream() << "\nAfter AnalyzeCandidates; candidates are:\n";
    for (auto candidate : candidates_) {
      StdoutStream() << "  - " << PRINT_NODE(candidate.first) << "\n";
    }
    StdoutStream() << "\n\n";
  }
#endif
}






























template <class EliderBaseT>
class Elider {
 public:
  void PreProcessGraph(Graph* graph) {}
  void PostProcessGraph(Graph* graph) {}
  BlockPreProcessResult PreProcessBasicBlock(BasicBlock* block) {
    return BlockPreProcessResult::kContinue;
  }
  BlockPostProcessResult PostProcessBasicBlock(BasicBlock* block) { return BlockPostProcessResult::kContinue; }
  void PostPhiProcessing() {}

  ProcessResult Process(InlinedAllocation* node, const ProcessingState&) {
    if (candidates().contains(node)) {
      TRACE("Eliding " <<PRINT_NODE(node));
      return ProcessResult::kRemove;
    } else {
      TRACE("NOT eliding " <<PRINT_NODE(node));
    }
    return ProcessResult::kContinue;
  }

  ProcessResult RemoveIfElidedBase(Input& base_input, Node* node) {
    TRACE("Process " << PRINT_NODE(node));
    ValueNode* base = ResolveBase(base_input);
    if (TryGetCandidateInlinedAllocation(base)) {
      TRACE("> Removing because base has been elided");
      return ProcessResult::kRemove;
    }
    TRACE("> Keeping");
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreMap* node, const ProcessingState&) {
    return RemoveIfElidedBase(node->object_input(), node);
  }

  ProcessResult Process(StoreTaggedFieldNoWriteBarrier* node,
                        const ProcessingState&) {
    return RemoveIfElidedBase(node->object_input(), node);
  }

  ProcessResult Process(StoreTaggedFieldWithWriteBarrier* node,
                        const ProcessingState&) {
    return RemoveIfElidedBase(node->object_input(), node);
  }

  ProcessResult Process(StoreFixedArrayElementNoWriteBarrier* node,
                        const ProcessingState&) {
    DCHECK(node->index_input().node()->Is<Int32Constant>());
    return RemoveIfElidedBase(node->elements_input(), node);
  }

  // ProcessResult Process(StoreFixedDoubleArrayElement* node,
  //                       const ProcessingState&) {
  //   std::cout << "Elider: processing " << NODE_ID(node) << "\n";
  //   DCHECK(node->index_input().node()->Is<Int32Constant>());
  //   ValueNode* base = ResolveBase(node->elements_input());
  //   std::cout << "Resolved base: " << NODE_ID(base) << "\n";
  //   if (TryGetCandidateInlinedAllocation(base)) {
  //     return ProcessResult::kRemove;
  //   }
  //   return ProcessResult::kContinue;
  // }

  ProcessResult Process(StoreFloat64* node, const ProcessingState&) {
    return RemoveIfElidedBase(node->object_input(), node);
  }

  ProcessResult Process(StoreDoubleField* node,
                        const ProcessingState&) {
    return RemoveIfElidedBase(node->object_input(), node);
  }

  ProcessResult Process(CheckMaps* node,
                        const ProcessingState&) {
    TRACE("Process " << PRINT_NODE(node));
    ValueNode* base = ResolveBase(node->receiver_input());
    if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base)) {
      // TODO: we shouldn't be checking alloc_info but the map instead.
      CandidateInfo alloc_info = candidates().at(alloc);
      DCHECK(alloc_info.map.has_value());
      for (compiler::MapRef map : node->maps()) {
        if (map == alloc_info.map.value()) {
          TRACE("> vobj has the right map");
          return ProcessResult::kRemove;
        }
      }
      // TODO: actually, if the map now a Phi, this can happen.
      UNREACHABLE();
    }
    TRACE("> base not elided");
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
    TRACE("ProcessTaggedFieldLoad for " << PRINT_NODE(node));
    ValueNode* base = ResolveBase(node->object_input());
    TRACE("> base= " << PRINT_NODE(base));
    if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base)) {
      TRACE("> will remove because base is candidate: " << PRINT_NODE(alloc));
      MemoryAddress addr = MemoryAddress{alloc, node->offset()};
      DCHECK(keys_mappings().contains(addr));
      Key key = keys_mappings()[addr];
      ValueNode* replacement = memory().Get(key);
      TRACE("> replacement: " << PRINT_NODE(replacement));
      std::cout << "Replacement: " << NODE_ID(replacement) << "\n";

      // TODO: replace by Identity instead to make it easier in Process(NodeT)
      // to replace nodes?
      //return ProcessResult::kRemove;
      if (!IsStillInTheGraph(replacement)) {
        TRACE("> Actually removing");
        // TODO: maybe also kill?
        return ProcessResult::kRemove;
      }

      TRACE("> overwriting with Identity");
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
    TRACE("Process regular node " << PRINT_NODE(node));
    // Updatind deopt state.
    if constexpr (NodeT::kProperties.can_eager_deopt()) {
      TRACE("> Will UpdateEagerDeoptInfo");
      UpdateEagerDeoptInfo(node);
      return ProcessResult::kContinue;
    } else if constexpr (NodeT::kProperties.can_lazy_deopt()) {
      TRACE("> Will UpdateLazyDeoptInfo");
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
    TRACE(">> ResolveBase(" << NODE_ID(node) << ")");
    switch (node->opcode()) {
      case Opcode::kLoadTaggedField: {
        LoadTaggedField* load = node->Cast<LoadTaggedField>();
        TRACE(">>> Base is load " << NODE_ID(load) << " ==> recursing");
        ValueNode* base = ResolveBase(load->object_input());
        // TODO: actually, we should call ResolveBase on the object_input as well.
        if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base)) {
          TRACE(">>>> Base is candidate:" << NODE_ID(alloc));
          // TODO: might need the loop? Not if we normalize before inserting
          // into the table though.
          MemoryAddress addr = MemoryAddress{alloc, load->offset()};
          if (Key key = TryGetKeyFor(addr); key.valid()) {
            if  (ValueNode* new_val = memory().Get(key)) {
              TRACE(">>>>> new base: " << NODE_ID(new_val));
              return new_val;
            } else {
              TRACE(">>>>> got nullptr for the key; not resolving base");
            }
          } else {
            TRACE(">>>> key not found; not resolving base");
          }
        } else {
          TRACE(">>>> Base is not candidate");
        }
        return node;
      }

      case Opcode::kIdentity: {
        TRACE(">>> Bypassing Identity");
        return ResolveBase(node->input(0));
      }

      default:
        TRACE("Base is not LoadTaggedField; not resolving");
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
    TRACE("> UpdateDeoptFrame. Step 1, allocating Vobjs");
    int next_id = 0;
    for (auto& [node, info] : candidates()) {
      TRACE(">> id=" << next_id << " candidate=" << PRINT_NODE(node));
      DCHECK_NE(info.kind, Vobj::Kind::kFixedDoubleArray);
      bool is_fixed_double = false;
      VirtualObject::Type kind = node->object()->type();
      int field_count = static_cast<int>(
          FieldCountFromByteSizeAndKind(info.byte_size, kind));
      TRACE(">>> field_count=" << field_count << " (byte_size=" << info.byte_size << ")");
      ValueNode** slots =
          zone()->template AllocateArray<ValueNode*>(field_count);
      VirtualObject* vobj = NodeBase::New<VirtualObject>(
          zone(), 0, *info.map, next_id, field_count, slots, is_fixed_double);
      // switch (kind) {
      //   case VirtualObject::kDefault:
      //    vobj = NodeBase::New<VirtualObject>(
      //     zone(), 0, *info.map, next_id, field_count, slots);
      //     break;
      //   case VirtualObject::kHeapNumber:
      //    // TODO: figure this out.
      //    UNREACHABLE();
      //   case VirtualObject::kFixedDoubleArray:
      //    vobj = NodeBase::New<VirtualObject>(
      //     zone(), 0, *info.map, next_id, field_count, slots);
      //     break;
      //   case VirtualObject::kConsString:
      //     UNIMPLEMENTED();
      // }

#ifdef DEBUG
      // Registering the node to make debuging easier.
      labeller()->RegisterNode(vobj);
#endif

      TRACE(">>> new Vobj: " << vobj);
      virtual_objects->Add(vobj);
      next_id++;
      vobj_map.insert({node, vobj});
    }

    // Step 2: setting the field values.
    TRACE("> UpdateDeoptFrame. Step 2: initializing Vobjs");
    for (auto& [node, info] : candidates()) {
      TRACE(">> id=" << next_id << " candidate=" << PRINT_NODE(node));
      DCHECK_NE(info.kind, Vobj::Kind::kFixedDoubleArray);
      bool is_fixed_double = false;
      VirtualObject* vobj = vobj_map.at(node);
      TRACE(">>> vobj id:" << NODE_ID(vobj));
      int field_count = vobj->slot_count();
      TRACE(">>> field_count=" << field_count << " (byte_size=" << info.byte_size << ")");
      bool continue_outer = false;
      for (int i = 0; i < field_count; i++) {
        TRACE(">>> On field " << i);
        int header_skip = info.kind == Vobj::Kind::kFixedDoubleArray
                              ? FixedArrayBase::kHeaderSize
                              : /* only map */ kTaggedSize;
        int element_size = info.kind == Vobj::Kind::kFixedDoubleArray
                               ? kDoubleSize
                               : kTaggedSize;
        int offset = header_skip + i * element_size;
        MemoryAddress addr = MemoryAddress{node, offset};
        Key key = keys_mappings().at(addr);
        ValueNode* field_value = memory().Get(key);
        if (field_value == nullptr) {
          // TODO: this means that the object isn't live. It's a bit weird to do
          // it like that though.
          TRACE(">>>> Skipping this vobj: currently not live");
          continue_outer = true;
          break;
        }
        TRACE(">>>> field value: " << NODE_ID(field_value));

        if (InlinedAllocation* alloc_value =
                field_value->TryCast<InlinedAllocation>();
            alloc_value && candidates().contains(alloc_value)) {
          field_value = vobj_map.at(alloc_value);
          TRACE(">>>> field is also candidate: actual value is " << NODE_ID(field_value));
        }

        TRACE(">>>> vobj_id=" << NODE_ID(vobj) << " offset=" << i
                              << " value=" << NODE_ID(field_value));

        if (is_fixed_double) {
          vobj->set_for_double_array(offset, field_value);
        } else {
          vobj->set(offset, field_value);
        }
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

  BlockPostProcessResult PostProcessBasicBlock(BasicBlock* block) {
    TRACE("PostProcessBasicBlock " << BLOCK_ID(block));
    if (new_phis_.contains(block)) {
      TRACE("> Inserting new phis");
      block->nodes().insert(block->nodes().begin(),
                            new_phis_.at(block)->begin(),
                            new_phis_.at(block)->end());

      // TODO: do we need to register? Maybe register later? idk
      // for (EscapeAnalysisPhi* phi : *new_phis_.at(block)) {
      //   labeller()->RegisterNode(phi);
      // }
    }

    return BlockPostProcessResult::kContinue;
  }

  template <class NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {

    // if constexpr (NodeT::kProperties.can_eager_deopt() ||
    //               NodeT::kProperties.can_lazy_deopt()) {
    if (snapshots_.contains(node)) {
      if (!memory_.IsSealed()) memory_.Seal();
      DCHECK(snapshots_.contains(node));
      Snapshot snapshot = snapshots_.at(node);
      TRACE("Process node " << NODE_ID(node) << " ==> opening snapshot "
                            << snapshot.data());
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
  TRACE("\n\nEscapeAnalysis::ElideCandidates");
  GraphProcessor<EliderBase, /* visit_identity_nodes */ true> processor(
      zone_, candidates_, memory_, snapshots_, keys_mappings_, new_phis_, labeller());
  processor.ProcessGraph(graph_);
}

}  // namespace v8::internal::maglev