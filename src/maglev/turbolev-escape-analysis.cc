// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/maglev/turbolev-escape-analysis.h"

#include "src/base/container-utils.h"
#include "src/interpreter/bytecode-register.h"
#include "src/maglev/maglev-basic-block.h"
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
#define NODE_ID(n) labeller()->NodeId(n)
#define BLOCK_ID(b) b->id()
#define PRINT_NODE(n) "n" << NODE_ID(n) << ": " << PrintNode(n)
#else
#define TRACE(msg)
#define PRINT_NODE(n)
#define NODE_ID(n)
#define BLOCK_ID(b)
#endif

bool IsUnusedAndCanBeRemoved(ValueNode* node) {
  if (node->properties().is_required_when_unused()) return false;
  if (node->Is<ArgumentsElements>()) return false;  // why?
  return !node->is_used();
}

ValueNode* EscapeAnalysisData::ResolveBase(ValueNode* node) {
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
      return ResolveBase(node->input(0));

      // TODO: probably other loads also need to be supported?

    default:
      return node;
  }
}

ValueNode* EscapeAnalysisData::ResolveLoadBase(ValueNode* base, int offset,
                                               ValueNode* fallback) {
  if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base)) {
    MemoryAddress addr = MemoryAddress{alloc, offset};
    Key key = TryGetKeyFor(addr);
    DCHECK(key.valid());
    return memory.Get(key);
  }
  return fallback;
}

Key EscapeAnalysisData::TryGetKeyFor(MemoryAddress addr) {
  auto key_it = keys_mappings.find(addr);
  if (key_it != keys_mappings.end()) {
    return key_it->second;
  }
  return Key{};
}

InlinedAllocation* EscapeAnalysisData::TryGetCandidateInlinedAllocation(
    ValueNode* node) {
  node = ResolveBase(node);
  if (InlinedAllocation* alloc = node->TryCast<InlinedAllocation>()) {
    if (candidates.contains(alloc) &&
        candidates.at(alloc).status != CandidateStatus::kCannotElide) {
      return alloc;
    }
  }
  return nullptr;
}

void EscapeAnalysisData::RecordDependentAllocation(InlinedAllocation* base,
                                                   InlinedAllocation* value) {
  if (!(candidates.contains(base) &&
        candidates.at(base).status != CandidateStatus::kCannotElide)) {
    MarkAsEscaped(value);
    return;
  }

  DCHECK(candidates.contains(base));
  if (!alloc_dependencies.contains(base)) {
    alloc_dependencies.insert(
        {base, zone->template New<ZoneUnorderedSet<InlinedAllocation*>>(zone)});
  }
  alloc_dependencies.at(base)->insert(value);
}

void EscapeAnalysisData::MarkAsEscapedIfCandidate(ValueNode* node) {
  if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(node)) {
    MarkAsEscaped(alloc);
  }
}

void EscapeAnalysisData::MarkAsEscaped(InlinedAllocation* alloc) {
  TRACE("Marking candidate:" << NODE_ID(alloc) << " as escaping");
  if (!(alloc->HasBeenAnalysed() && alloc->HasEscaped())) alloc->SetEscaped();
  candidates.at(alloc).status = CandidateStatus::kCannotElide;
  if (alloc_dependencies.contains(alloc)) {
    for (InlinedAllocation* other : *alloc_dependencies.at(alloc)) {
      if (candidates.contains(other) &&
          candidates.at(other).status != CandidateStatus::kCannotElide) {
        MarkAsEscaped(other);
      }
    }
  }
}

namespace {

// TODO: extend this list.
// bool IsLoad(Opcode opcode) { return opcode == Opcode::kLoadTaggedField; }

size_t FieldCountFromByteSizeAndKind(size_t byte_size,
                                     VirtualObject::Type kind) {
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
      size_t r = (byte_size - FixedArrayBase::kHeaderSize) / kDoubleSize;
      std::cout << "ççççççççççççççççççççççççççççççççççç I think that the size "
                   "of this FixedDoubleArray is: "
                << r << "\n";
      return r;
    }
    case VirtualObject::kConsString:
      UNIMPLEMENTED();

    case VirtualObject::kNonConstFixedDoubleArray:
      UNREACHABLE();
  }
}

void UpdateVirtualObjects(DeoptFrame* deopt_frame,
                          VirtualObjectList& virtual_objects) {
  if (deopt_frame->type() == DeoptFrame::FrameType::kInterpretedFrame) {
    // deopt_frame->as_interpreted().mutable_frame_state()->set_virtual_objects(
    //     virtual_objects);
    // TODO: is this really equivalent to what we had before??
    deopt_frame->as_interpreted().set_last_virtual_object(virtual_objects.head());
    return;
  }
  DCHECK_NOT_NULL(deopt_frame->parent());
  return UpdateVirtualObjects(deopt_frame->parent(), virtual_objects);
}

// TODO: this AddUsesToInputs feels like a bad hack; not sure about this one...
void AddUsesToInputs(VirtualObject* vobj) {
  switch (vobj->type()) {
    case VirtualObject::kDefault: {
      for (uint32_t i = 0; i < vobj->slot_count(); i++) {
        ValueNode* input = vobj->get_by_index(i);
        input->add_use();
        // Meh, the recursion here looks questionable (because the input vobj
        // could already be part of the frame state, and also vobjs could be
        // recursive, so we'd be recursing for ever here).
        // if (VirtualObject* vobj_input = input->TryCast<VirtualObject>()) {
        //   AddUsesToInputs(vobj_input);
        // }
      }
      break;
    }
    case VirtualObject::kHeapNumber:
    case VirtualObject::kFixedDoubleArray:
    case VirtualObject::kNonConstFixedDoubleArray:
    case VirtualObject::kConsString:
      UNIMPLEMENTED();
  }
}

ValueNode* ResolveLoad(ValueNode* base, int offset, ValueNode* node,
                       EscapeAnalysisData& data) {
  if (InlinedAllocation* alloc = data.TryGetCandidateInlinedAllocation(base)) {
    MemoryAddress addr = MemoryAddress{alloc, offset};
    DCHECK(data.keys_mappings.contains(addr));
    Key key = data.keys_mappings[addr];
    ValueNode* replacement = data.memory.Get(key);
    replacement->add_use();
    return replacement;
  }
  return node;
}

// TODO: better naming with GetUpdatedValue.
ValueNode* UpdateValue(
    ValueNode* node, std::unordered_map<ValueNode*, VirtualObject*> vobj_map) {
  auto it = vobj_map.find(node);
  if (it != vobj_map.end()) {
    // std::cout << "> Updating " << node << " ==> now becomes " << it->second
    // << "\n";

    // Adding uses to all of the inputs of the vobj. This might add too many
    // uses because the same parent framestate can be used for multiple children
    // framestates. And also, an object can appear multiple times in the same
    // framestate.
    AddUsesToInputs(it->second);

    return it->second;
  } else {
    return node;
  }
}

ValueNode* GetUpdatedValue(
    ValueNode* value, std::unordered_map<ValueNode*, VirtualObject*> vobj_map,
    EscapeAnalysisData& data) {
  // TODO: de-duplicate switch with Elider.
  switch (value->opcode()) {
    case Opcode::kLoadTaggedField: {
      LoadTaggedField* load = value->Cast<LoadTaggedField>();
      value =
          ResolveLoad(load->object_input().node(), load->offset(), load, data);
      break;
    }
    case Opcode::kLoadTaggedFieldForProperty: {
      LoadTaggedFieldForProperty* load =
          value->Cast<LoadTaggedFieldForProperty>();
      value =
          ResolveLoad(load->object_input().node(), load->offset(), load, data);
      break;
    }
    default:
      break;
  }

  return UpdateValue(value, vobj_map);
}

void UpdateInterpretedFrame(
    InterpretedDeoptFrame& frame,
    std::unordered_map<ValueNode*, VirtualObject*> vobj_map,
    EscapeAnalysisData& data) {
  frame.closure() = UpdateValue(frame.closure(), vobj_map);

  frame.frame_state()->ForEachValue(
      frame.unit(),
      [&vobj_map, &data](ValueNode*& value, interpreter::Register owner) {
        value = GetUpdatedValue(value, vobj_map, data);
      });
}

void UpdateInlinedArgumentsFrame(
    InlinedArgumentsDeoptFrame& frame,
    std::unordered_map<ValueNode*, VirtualObject*> vobj_map,
    EscapeAnalysisData& data) {
  frame.closure() = UpdateValue(frame.closure(), vobj_map);

  for (ValueNode*& value : frame.arguments()) {
    value = GetUpdatedValue(value, vobj_map, data);
  }
}

void UpdateConstructInvokeStubFrame(
    ConstructInvokeStubDeoptFrame& frame,
    std::unordered_map<ValueNode*, VirtualObject*> vobj_map,
    EscapeAnalysisData& data) {
  // TODO: receiver can't actually be elided, so simplify.
  frame.receiver() = UpdateValue(frame.receiver(), vobj_map);
  frame.context() = UpdateValue(frame.context(), vobj_map);
}

void UpdateBuiltinContinuationFrame(
    BuiltinContinuationDeoptFrame& frame,
    std::unordered_map<ValueNode*, VirtualObject*> vobj_map,
    EscapeAnalysisData& data) {
  frame.context() = UpdateValue(frame.context(), vobj_map);

  for (ValueNode*& value : frame.parameters()) {
    value = GetUpdatedValue(value, vobj_map, data);
  }
}

void UpdateFrameState(DeoptFrame* frame_state,
                      std::unordered_map<ValueNode*, VirtualObject*> vobj_map,
                      EscapeAnalysisData& data) {
  if (frame_state->parent() != nullptr) {
    // OLD COMMENT (now fixed by cloning all frame states):
    // The current bug: the parent frame state may already have been updated
    // somewhere else, in which case it will contain its own VirtualObject, and
    // because we recreate VirtualObjects everytime, there will be no
    // correspondance between these and the ones in the current frame state.

    // One fix would be to never update frame states in place, but always clone
    // them and modify the clone. Another fix could be to not create new Vobj
    // everywhere? Not sure about that though.

    UpdateFrameState(frame_state->parent(), vobj_map, data);
  }

  switch (frame_state->type()) {
    case DeoptFrame::FrameType::kInterpretedFrame:
      UpdateInterpretedFrame(frame_state->as_interpreted(), vobj_map, data);
      return;
    case DeoptFrame::FrameType::kInlinedArgumentsFrame:
      UpdateInlinedArgumentsFrame(frame_state->as_inlined_arguments(), vobj_map,
                                  data);
      return;
    case DeoptFrame::FrameType::kConstructInvokeStubFrame:
      UpdateConstructInvokeStubFrame(frame_state->as_construct_stub(), vobj_map,
                                     data);
      return;
    case DeoptFrame::FrameType::kBuiltinContinuationFrame:
      UpdateBuiltinContinuationFrame(frame_state->as_builtin_continuation(),
                                     vobj_map, data);
      return;
  }
}

CompactInterpreterFrameState* CloneCompactInterpreterFrameState(
    const CompactInterpreterFrameState* input_frame_state,
    const MaglevCompilationUnit& info, Zone* zone) {
  CompactInterpreterFrameState* new_frame_state =
      zone->New<CompactInterpreterFrameState>(info,
                                              input_frame_state->liveness());

  new_frame_state->ForEachValue(
      info, [&](ValueNode*& entry, interpreter::Register reg) {
        entry = input_frame_state->GetValueOf(reg, info);
      });

  return new_frame_state;
}

InterpretedDeoptFrame* CloneInterpretedFrame(
    const InterpretedDeoptFrame& input_frame, DeoptFrame* parent, Zone* zone) {
  CompactInterpreterFrameState* frame_state = CloneCompactInterpreterFrameState(
      input_frame.frame_state(), input_frame.unit(), zone);

  return zone->New<InterpretedDeoptFrame>(
      input_frame.unit(), frame_state, input_frame.closure(),
      input_frame.last_virtual_object(), input_frame.bytecode_position(),
      input_frame.source_position(), parent);
}

InlinedArgumentsDeoptFrame* CloneInlinedArgumentsFrame(
    const InlinedArgumentsDeoptFrame& input_frame, DeoptFrame* parent,
    Zone* zone) {
  return zone->New<InlinedArgumentsDeoptFrame>(
      input_frame.unit(), input_frame.bytecode_position(),
      input_frame.closure(), zone->CloneVector(input_frame.arguments()),
      parent);
}

ConstructInvokeStubDeoptFrame* CloneConstructInvokeStubFrame(
    const ConstructInvokeStubDeoptFrame& input_frame, DeoptFrame* parent,
    Zone* zone) {
  return zone->New<ConstructInvokeStubDeoptFrame>(
      input_frame.unit(), input_frame.source_position(), input_frame.receiver(),
      input_frame.context(), parent);
}

BuiltinContinuationDeoptFrame* CloneBuiltinContinuationFrame(
    const BuiltinContinuationDeoptFrame& input_frame, DeoptFrame* parent,
    Zone* zone) {
  return zone->New<BuiltinContinuationDeoptFrame>(
      input_frame.builtin_id(), zone->CloneVector(input_frame.parameters()),
      input_frame.context(),
      input_frame.is_javascript() ? input_frame.javascript_target()
                                  : compiler::OptionalJSFunctionRef(),
      parent);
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
      return CloneInlinedArgumentsFrame(input_frame.as_inlined_arguments(),
                                        parent, zone);
    case DeoptFrame::FrameType::kConstructInvokeStubFrame:
      return CloneConstructInvokeStubFrame(input_frame.as_construct_stub(),
                                           parent, zone);
    case DeoptFrame::FrameType::kBuiltinContinuationFrame:
      return CloneBuiltinContinuationFrame(
          input_frame.as_builtin_continuation(), parent, zone);
  }
}

}  // namespace

void EscapeAnalysis::Run(Graph* graph, MaglevCompilationInfo* compilation_info,
                         Zone* phase_zone) {
  EscapeAnalysis analyzer(graph, compilation_info, phase_zone);
  analyzer.AnalyzeCandidates();
  analyzer.ElideCandidates();
}

class CandidateAnalyzer {
 public:
  explicit CandidateAnalyzer(EscapeAnalysisData& data) : data_(data) {}

  void PreProcessGraph(Graph* graph) {}
  void PostProcessGraph(Graph* graph) {}
  BlockPreProcessResult PreProcessBasicBlock(BasicBlock* block) {
    return BlockPreProcessResult::kContinue;
  }
  BlockPostProcessResult PostProcessBasicBlock(BasicBlock* block) {
    return BlockPostProcessResult::kContinue;
  }
  void PostPhiProcessing() {}

  ProcessResult Process(InlinedAllocation* node, const ProcessingState&) {
    if (candidates().contains(node) &&
        candidates().at(node).status == CandidateStatus::kCannotElide) {
      TRACE("Not recording already-blocked candidate");
      return ProcessResult::kContinue;
      ;
    }
    // TODO: in loops, we're potentially re-inserting the same candidate. Figure
    // out if that's fine.
    TRACE("Recording potential candidate " << PRINT_NODE(node));
    VirtualObject* existing_vobj = node->object();
    // TODO: support other types than just Default.
    if (existing_vobj->type() == VirtualObject::Type::kDefault) {
      candidates().insert(
          {node, CandidateInfo{Vobj::Kind::kUnknown, node->size(), std::nullopt,
                               CandidateStatus::kCanElide}});
    } else if (!node->HasBeenAnalysed()) {  // TODO: get rid of this "if" and
                                            // just do node->SetEscaped.
      node->SetEscaped();
    }
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreMap* node, const ProcessingState&) {
    if (InlinedAllocation* alloc =
            data_.TryGetCandidateInlinedAllocation(node->object_input())) {
      TRACE("Process(StoreMap) for candidate "
            << NODE_ID(alloc) << " (StoreMap id=" << NODE_ID(node) << ")");
      CandidateInfo& info = candidates().at(alloc);
      if (info.map.has_value()) {
        // TODO(dmercadier): support map transitions.
        TRACE("> Candidate already has a map; transitions not supported");
        data_.MarkAsEscaped(alloc);
      } else {
        TRACE("> Recording map");
        info.map = node->map();
        // TODO: figure out more precise type.
        candidates().at(alloc).kind = Vobj::Kind::kDematerializedObj;
      }
      return ProcessResult::kContinue;
    }
    return ProcessResult::kContinue;
  }

  void ProcessFieldStore(NodeBase* node, ValueNode* base, int offset,
                         ValueNode* value) {
    TRACE("ProcessFieldStore: base=" << NODE_ID(base) << " offset=" << offset
                                     << " value=" << NODE_ID(value));
    value = data_.ResolveBase(value);
    if (InlinedAllocation* alloc =
            data_.TryGetCandidateInlinedAllocation(base)) {
      TRACE(" > base is actually candidate:" << NODE_ID(base)
                                             << " => recording");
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
        // TRACE(" > unwrapping conversion on value. new value=" <<
        // NODE_ID(value));
      }

      if (InlinedAllocation* value_alloc =
              data_.TryGetCandidateInlinedAllocation(value)) {
        TRACE(" > Value is candidate:" << NODE_ID(value_alloc)
                                       << " => recording dependency");
        data_.RecordDependentAllocation(alloc, value_alloc);
      }

      memory().Set(key, value);
    } else {
      TRACE(
          " > base is not candidate; checking if value needs to be marked as "
          "escaping.");
      data_.MarkAsEscapedIfCandidate(value);
    }
  }

  ProcessResult Process(StoreTaggedFieldNoWriteBarrier* node,
                        const ProcessingState&) {
    TRACE("Process " << PRINT_NODE(node));
    ProcessFieldStore(node, node->object_input().node(), node->offset(),
                      node->value_input().node());
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreTaggedFieldWithWriteBarrier* node,
                        const ProcessingState&) {
    TRACE("Process " << PRINT_NODE(node));
    ProcessFieldStore(node, node->object_input().node(), node->offset(),
                      node->value_input().node());
    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreFixedArrayElementNoWriteBarrier* node,
                        const ProcessingState&) {
    TRACE("Process " << PRINT_NODE(node));
    if (Int32Constant* index_node =
            node->index_input().node()->TryCast<Int32Constant>()) {
      int index = index_node->value();
      int offset = OFFSET_OF_DATA_START(FixedArray) + index * kTaggedSize;
      ProcessFieldStore(node, node->elements_input().node(), offset,
                        node->value_input().node());
    } else {
      // TODO(dmercadier): handle non-constant indices. This will require
      // stack-allocating the array.
      data_.MarkAsEscapedIfCandidate(node->elements_input().node());
    }

    return ProcessResult::kContinue;
  }

  ProcessResult Process(StoreFloat64* node, const ProcessingState&) {
    TRACE("Process " << PRINT_NODE(node));
    ProcessFieldStore(node, node->object_input().node(), node->offset(),
                      node->value_input().node());
    return ProcessResult::kContinue;
  }

  // TODO: this is a now a LoadTaggedField + StoreFloat64; make sure this is OK.
  // ProcessResult Process(StoreDoubleField* node, const ProcessingState&) {
  //   TRACE("Process " << PRINT_NODE(node));
  //   ProcessFieldStore(node, node->object_input().node(), node->offset(),
  //                     node->value_input().node());
  //   return ProcessResult::kContinue;
  // }

  // ProcessResult Process(StoreFixedDoubleArrayElement* node,
  //                       const ProcessingState&) {
  //   // TODO: handle non-constant indices. This will require stack-allocating
  //   the
  //   // array.
  //   if (InlinedAllocation* alloc =
  //   TryGetCandidateInlinedAllocation(ResolveBase(node->elements_input()))) {
  //     candidates_[alloc].kind = Vobj::Kind::kFixedDoubleArray;
  //   }
  //   DCHECK(node->index_input().node()->Is<Int32Constant>());
  //   int index = node->index_input().node()->Cast<Int32Constant>()->value();
  //   int offset = OFFSET_OF_DATA_START(FixedDoubleArray) + index *
  //   kDoubleSize; std::cout << "øøøøøøøøøøøøøøøøøøøøøøøøøøøøøøø Offset of
  //   store: " << offset << "\n";
  //   ProcessFieldStore(node->elements_input().node(), offset,
  //                     node->value_input().node());
  //   return ProcessResult::kContinue;
  // }

  ProcessResult Process(CheckMaps* node, const ProcessingState&) {
    TRACE("Process " << PRINT_NODE(node));
    if (InlinedAllocation* alloc =
            data_.TryGetCandidateInlinedAllocation(node->receiver_input())) {
      TRACE(" > receiver is candidate:" << NODE_ID(alloc));
      CandidateInfo alloc_info = candidates().at(alloc);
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
      candidates().erase(alloc);
    }
    return ProcessResult::kContinue;
  }

  template <typename T>
  maglev::ProcessResult ProcessTaggedFieldLoad(
      maglev::AbstractLoadTaggedField<T>* node) {
    TRACE("ProcessTaggedFieldLoad for " << PRINT_NODE(node));
    if (InlinedAllocation* alloc =
            data_.TryGetCandidateInlinedAllocation(node->object_input())) {
      TRACE("> will remove because base is candidate: " << PRINT_NODE(alloc));
      MemoryAddress addr = MemoryAddress{alloc, node->offset()};
      if (node->offset() == 0) {
        // TODO: this is loading the map, which isn't a ValueNode in the initial
        // graph, so we'd need to create it when processing StoreMap, which
        // feels a bit sad, because in a bunch of cases this node won't have any
        // uses.
        data_.MarkAsEscaped(alloc);
        return ProcessResult::kContinue;
      }
      DCHECK(keys_mappings().contains(addr));
      Key key = keys_mappings()[addr];
      ValueNode* replacement = memory().Get(key);
      TRACE("> replacement: " << PRINT_NODE(replacement));
      DCHECK(!data_.replacement_table.contains(replacement));
      data_.replacement_table[node] = replacement;
      return ProcessResult::kContinue;
    }

    data_.replacement_table.erase(node);

    return ProcessResult::kContinue;
  }

  ProcessResult Process(LoadTaggedField* node, const ProcessingState&) {
    ProcessTaggedFieldLoad(node);
    return ProcessResult::kContinue;
  }

  ProcessResult Process(LoadTaggedFieldForProperty* node,
                        const ProcessingState&) {
    ProcessTaggedFieldLoad(node);
    return ProcessResult::kContinue;
  }

  ProcessResult Process(LoadFixedArrayElement* node, const ProcessingState&) {
    // LoadFixedArrayElement should never be used for Int32Constant index, and
    // thus should never be elided (for now).
    DCHECK(!node->index_input().node()->Is<Int32Constant>());
    // TODO(dmercadier): handle non-constant indices. This will require
    // stack-allocating the array.
    data_.MarkAsEscapedIfCandidate(node->elements_input().node());
    return ProcessResult::kContinue;
  }

  // ProcessResult Process(LoadFixedDoubleArrayElement* node,
  //                       const ProcessingState&) {
  //   UNIMPLEMENTED();
  //   // ValueNode* base = ResolveBase(node->elements_input());
  //   // if (InlinedAllocation* alloc = TryGetCandidateInlinedAllocation(base))
  //   {
  //   //   if (!node->index_input().node()->Is<Int32Constant>()) {
  //   //     // TODO: consider allowing non-constant indices and stack-allocate
  //   the
  //   //     // array in that case.
  //   //     MarkAsEscaped(alloc);
  //   //   }
  //   // }
  //   // return ProcessResult::kContinue;
  // }

  ProcessResult Process(BranchIfReferenceEqual* node, const ProcessingState&) {
    // No need to invalidate: if either {left_input} or {right_input} can be
    // elided but not the other one, then they are not the same object. And if
    // they both can be elided, then we can check if they are the same object or
    // not.
    return ProcessResult::kContinue;
  }

  template <class NodeT>
    requires std::is_base_of_v<NodeBase, NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState&) {
    if constexpr (std::is_base_of_v<ValueNode, NodeT>) {
      if (IsUnusedAndCanBeRemoved(static_cast<ValueNode*>(node))) {
        // TODO(dmercadier): consider running proper DCE before escape analysis
        // to not block escape analysis on dead nodes.
        return ProcessResult::kContinue;
      }
    }

    for (Input input : node->inputs()) {
      ValueNode* input_node = data_.ResolveBase(input);
      data_.MarkAsEscapedIfCandidate(input_node);
    }

    if constexpr (NodeT::kProperties.can_lazy_deopt()) {
      // Because lazy frame states can generate state trace, we must prevent
      // eliding their "receiver" and "function" fields.
      CheckFrameStateReceiverAndFunction(node->lazy_deopt_info()->top_frame());
    }

    return ProcessResult::kContinue;
  }

  void CheckFrameStateReceiverAndFunction(const DeoptFrame& frame) {
    // TODO: cache results?
    if (frame.parent() != nullptr) {
      CheckFrameStateReceiverAndFunction(*frame.parent());
    }

    switch (frame.type()) {
      case DeoptFrame::FrameType::kInterpretedFrame: {
        const InterpretedDeoptFrame& interpreted_frame = frame.as_interpreted();
        data_.MarkAsEscapedIfCandidate(interpreted_frame.closure());
        interpreted_frame.frame_state()->ForEachValue(
            interpreted_frame.unit(),
            [&](ValueNode* node, interpreter::Register reg) {
              // TODO: maglev checks function_closure here, but I don't think
              // that's possible right? Or, if it is, it should be a duplicate
              // with interprete_frame.closure, no?
              DCHECK_NE(reg, interpreter::Register::function_closure());
              if (reg == interpreter::Register::receiver() ||
                  reg == interpreter::Register::function_closure()) {
                data_.MarkAsEscapedIfCandidate(node);
              }
            });
        break;
      }

      case DeoptFrame::FrameType::kBuiltinContinuationFrame: {
        const BuiltinContinuationDeoptFrame& continuation_frame =
            frame.as_builtin_continuation();
        if (!continuation_frame.parameters().empty()) {
          data_.MarkAsEscapedIfCandidate(
              continuation_frame.parameters().first());
        }
        break;
      }

      case DeoptFrame::FrameType::kInlinedArgumentsFrame:
      case DeoptFrame::FrameType::kConstructInvokeStubFrame:
        break;
    }
  }

 private:
  // We need a SnapshotTable mapping Base+offset to value. Value is always a
  // Node I guess.

  Zone* zone() { return data_.zone; }
  MemoryContent& memory() { return data_.memory; }
  ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings() {
    return data_.keys_mappings;
  }
  ZoneAbslFlatHashMap<BasicBlock*, ZoneVector<EscapeAnalysisPhi*>*>&
  new_phis() {
    return data_.new_phis;
  }
  MaglevGraphLabeller* labeller() { return data_.labeller(); }
  Candidates& candidates() { return data_.candidates; }

  EscapeAnalysisData& data_;
};

class MemoryManager : public CandidateAnalyzer {
 public:
  MemoryManager(EscapeAnalysisData& data)
      : CandidateAnalyzer(data),
        data_(data),
        block_snapshots_(data.zone),
        already_revisited_loops_(data.zone) {}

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

    if (block->is_exception_handler_block()) {
      // TODO(dmercadier): we would need to compute the state from the
      // predecessors, but predecessors are not available. For now, we're just
      // nuking everything.
      base::SmallVector<InlinedAllocation*, 8> to_mark_as_escaped;
      for (auto candidate : data_.candidates) {
        to_mark_as_escaped.push_back(candidate.first);
      }
      for (InlinedAllocation* alloc : to_mark_as_escaped) {
        data_.MarkAsEscaped(alloc);
      }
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
    DCHECK(memory().IsSealed());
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
      for (ValueNode* pred : predecessors) {
        if (pred == nullptr) {
          // This means that the allocation is not available on all predecessor
          // paths. This is not an issue: either it will flow into a phi, in
          // which case it will be invalidated, or it doesn't, in which case
          // it's not "available" anymore and thus doesn't escape some subgraph
          // (like a loop body for instance).
          return nullptr;
        }
      }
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

    memory().ThisStartNewSnapshot(base::VectorOf(predecessors_snapshots),
                                  merge_memory);

    return created_phi;
  }

  BlockPostProcessResult PostProcessBasicBlock(BasicBlock* block) {
    DCHECK(!memory().IsSealed());
    // TODO: avoid the erase+insert pattern by using a map of MaybeSnapshot so
    // that operator[] can be used instead.
    bool already_had_snapshot = block_snapshots_.contains(block);
    block_snapshots_.erase(block);
    block_snapshots_.insert({block, memory().Seal()});
    TRACE("Sealing snapshot for block " << BLOCK_ID(block) << " snapshot:"
                                        << block_snapshots_.at(block).data());

    // TODO: aren't we creating way too many snapshots here??
    if (JumpLoop* jump_loop = block->control_node()->TryCast<JumpLoop>()) {
      BasicBlock* loop_header = jump_loop->target();
      if (!already_had_snapshot) {
        // We only consider revisiting the loop once, ie, if the backedge didn't
        // already have a snapshot.
        bool loop_phis_invalidate_ = CheckLoopPhiInvalidation(loop_header);
        if (loop_phis_invalidate_ || CreateSnapshotFor(loop_header)) {
          TRACE("> Will revisit loop");
          already_revisited_loops_.insert(loop_header);

          // TODO: save and reuse this snapshot?
          if (!memory().IsSealed()) memory().Seal();
          return BlockPostProcessResult::kRevisitLoop;
        } else {
          // Discarding snapshot.
          if (!memory().IsSealed()) memory().Seal();
          // Discarding the backedge's snapshot, so that if we're currently in a
          // nested loop, we can still revisit it if we revisit the outer loop.
          block_snapshots_.erase(block);
        }
      }
    }

    return BlockPostProcessResult::kContinue;
  }

  bool CheckLoopPhiInvalidation(BasicBlock* loop_header) {
    TRACE("CheckLoopPhiInvalidation");
    // TODO: try to merge objects on instead of invalidating.
    if (!loop_header->has_phi()) {
      TRACE("> no phis");
      return false;
    }

    bool invalidated = false;
    for (Phi* phi : *loop_header->phis()) {
      if (InlinedAllocation* alloc =
              data_.TryGetCandidateInlinedAllocation(phi->backedge_input())) {
        TRACE("> Marking " << NODE_ID(alloc) << " as escaping, will revisit");
        data_.MarkAsEscaped(alloc);
        invalidated = true;
      }
    }
    return invalidated;
  }

  template <class NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {
    // TODO: maybe we don't need to record for every node? However, currently,
    // we need to record for:
    //
    //  - deopting node, to be able to patch the deopt state.
    //
    //  - elided node to be able to ResolveBase. But this might be simplified by
    //    keeping a "replacement table" on the side, rather than creating
    //    snapshots.
    if (!memory().IsSealed()) {
      DCHECK(!memory().IsSealed());
      Snapshot snapshot = memory().Seal();
      TRACE("Recording snapshot for node "
            << NODE_ID(node) << " -- snapshot:" << snapshot.data());
      // TODO: erase + insert feels like a weird pattern. Maybe, instead, use a
      // hash of MaybeSnapshot so that operator[] can be used?
      snapshots().erase(node);
      snapshots().insert({node, snapshot});

      // Continuing like nothing happened.
      memory().StartNewSnapshot(snapshot);
    }

    return CandidateAnalyzer::Process(node, state);
  }

  void RegisterNewPhi(EscapeAnalysisPhi* phi, BasicBlock* block) {
    ZoneVector<EscapeAnalysisPhi*>* current_new_phis;
    if (new_phis().contains(block)) {
      current_new_phis = new_phis().at(block);
    } else {
      current_new_phis = zone()->New<ZoneVector<EscapeAnalysisPhi*>>(zone());
      new_phis().insert({block, current_new_phis});
    }
    current_new_phis->push_back(phi);
  }

  Zone* zone() { return data_.zone; }
  MemoryContent& memory() { return data_.memory; }
  ZoneAbslFlatHashMap<NodeBase*, Snapshot>& snapshots() {
    return data_.snapshots;
  }
  ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings() {
    return data_.keys_mappings;
  }
  ZoneAbslFlatHashMap<BasicBlock*, ZoneVector<EscapeAnalysisPhi*>*>&
  new_phis() {
    return data_.new_phis;
  }
  MaglevGraphLabeller* labeller() { return data_.labeller(); }

 private:
  EscapeAnalysisData& data_;
  ZoneAbslFlatHashMap<BasicBlock*, Snapshot> block_snapshots_;

  // TODO: this isn't enough for nested loops.
  ZoneAbslFlatHashSet<BasicBlock*> already_revisited_loops_;
};

void EscapeAnalysis::AnalyzeCandidates() {
  TRACE("EscapeAnalysis::AnalyzeCandidates");
  GraphProcessor<MemoryManager> processor(
      data_);
  processor.ProcessGraph(data_.graph);

#ifdef DEBUG
  if (v8_flags.trace_turbolev_escape_analysis) {
    StdoutStream() << "\nAfter AnalyzeCandidates; candidates are:\n";
    for (auto candidate : data_.candidates) {
      if (candidate.second.status != CandidateStatus::kCannotElide) {
        StdoutStream() << "  - " << PRINT_NODE(candidate.first) << "\n";
      }
    }
    StdoutStream() << "\n\n";
  }
#endif
}

class Elider {
 public:
  explicit Elider(EscapeAnalysisData& data) : data_(data) {}

  void PreProcessGraph(Graph* graph) {}
  void PostProcessGraph(Graph* graph) {}
  BlockPreProcessResult PreProcessBasicBlock(BasicBlock* block) {
    return BlockPreProcessResult::kContinue;
  }
  BlockPostProcessResult PostProcessBasicBlock(BasicBlock* block) {
    return BlockPostProcessResult::kContinue;
  }
  void PostPhiProcessing() {}

  ProcessResult Process(InlinedAllocation* node, const ProcessingState&) {
    if (candidates().contains(node) &&
        candidates().at(node).status != CandidateStatus::kCannotElide) {
      TRACE("Eliding " << PRINT_NODE(node));
      node->SetElided();
      return ProcessResult::kRemove;
    } else {
      TRACE("NOT eliding " << PRINT_NODE(node));
    }
    return ProcessResult::kContinue;
  }

  ProcessResult RemoveIfElidedBase(Input base_input, Node* node) {
    TRACE("Process " << PRINT_NODE(node));
    if (data_.TryGetCandidateInlinedAllocation(base_input)) {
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

  // TODO: this is a now a LoadTaggedField + StoreFloat64; make sure this is OK.
  // ProcessResult Process(StoreDoubleField* node, const ProcessingState&) {
  //   return RemoveIfElidedBase(node->object_input(), node);
  // }

  ProcessResult Process(CheckMaps* node, const ProcessingState&) {
    TRACE("Process " << PRINT_NODE(node));
    if (InlinedAllocation* alloc =
            data_.TryGetCandidateInlinedAllocation(node->receiver_input())) {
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
    if (InlinedAllocation* alloc =
            data_.TryGetCandidateInlinedAllocation(node->object_input())) {
      TRACE("> will remove because base is candidate: " << PRINT_NODE(alloc));
      MemoryAddress addr = MemoryAddress{alloc, node->offset()};
      DCHECK(keys_mappings().contains(addr));
      Key key = keys_mappings()[addr];
      ValueNode* replacement = memory().Get(key);
      TRACE("> replacement: " << PRINT_NODE(replacement));

      //   // TODO: replace by Identity instead to make it easier in
      //   Process(NodeT)
      //   // to replace nodes?
      //   //return ProcessResult::kRemove;
      if (!IsStillInTheGraph(replacement)) {
        TRACE("> Actually removing");
        // TODO: maybe also kill?
        return ProcessResult::kRemove;
      }

      TRACE("> overwriting with Identity");
      node->template OverwriteWith<Identity>();
      node->change_input(0, replacement);

      // TODO: use kChange instead of kContinue.
      return ProcessResult::kContinue;
    }

    return ProcessResult::kContinue;
  }

  bool IsStillInTheGraph(ValueNode* node) {
    if (data_.TryGetCandidateInlinedAllocation(node)) {
      return false;
    }
    // Is that really enough?
    return true;
  }

  ProcessResult Process(BranchIfReferenceEqual* node, const ProcessingState&) {
    if (InlinedAllocation* left_alloc =
            data_.TryGetCandidateInlinedAllocation(node->left_input())) {
      if (InlinedAllocation* right_alloc =
              data_.TryGetCandidateInlinedAllocation(node->right_input())) {
        BasicBlock* target =
            left_alloc == right_alloc ? node->if_true() : node->if_false();
        node->OverwriteWith<Jump>();
        node->Cast<Jump>()->set_target(target);
      } else {
        BasicBlock* target = node->if_false();
        node->OverwriteWith<Jump>();
        node->Cast<Jump>()->set_target(target);
      }
      // TODO: return kChanged.
    } else if (data_.TryGetCandidateInlinedAllocation(node->right_input())) {
      BasicBlock* target = node->if_false();
      node->OverwriteWith<Jump>();
      node->Cast<Jump>()->set_target(target);
      // TODO: return kChanged.
    }
    return ProcessResult::kContinue;
  }

  template <class NodeT>
  ProcessResult Process(NodeT* node, const ProcessingState& state) {
    TRACE("Process regular node " << PRINT_NODE(node));

    if constexpr (std::is_base_of_v<ValueNode, NodeT>) {
      if constexpr (std::is_base_of_v<ValueNode, NodeT>) {
        if (IsUnusedAndCanBeRemoved(static_cast<ValueNode*>(node))) {
          // TODO(dmercadier): consider running proper DCE before escape
          // analysis to not block escape analysis on dead nodes.
          return ProcessResult::kRemove;
        }
      }

      if (data_.replacement_table.contains(node)) {
        TRACE("> Removing (will be replaced)");
        // Decrementing inputs uses.
        for (Input input : node->inputs()) {
          input.node()->remove_use();
        }
        return ProcessResult::kRemove;
      }
    }

    // Updating inputs  (since we've removed some nodes, it's possible that one
    // of the input has been replaced).
    int index = 0;  // TODO: iterate over index rather than with iterator? Do we
                    // even need this? Can we use input.index_ instead of this?
    for (Input input : node->inputs()) {
      ValueNode* input_node = input.node();
      if (data_.replacement_table.contains(input_node)) {
        ValueNode* replacement = data_.replacement_table.at(input_node);
        //replacement->add_use();
        //input.set_node(replacement);
        node->change_input(index, replacement);
      }
      index++;
    }

    // Updating deopt state.
    if constexpr (NodeT::kProperties.can_eager_deopt()) {
      TRACE("> Will UpdateEagerDeoptInfo");
      UpdateEagerDeoptInfo(node);
      return ProcessResult::kContinue;
    } else if constexpr (NodeT::kProperties.can_lazy_deopt()) {
      TRACE("> Will UpdateLazyDeoptInfo");
      UpdateLazyDeoptInfo(node);
      return ProcessResult::kContinue;
    }

    return ProcessResult::kContinue;
  }

  template <class NodeT>
  void UpdateEagerDeoptInfo(NodeT* node) {
    static_assert(NodeT::kProperties.can_eager_deopt());
    DeoptFrame* new_frame_state =
        DeepClone(node->eager_deopt_info()->top_frame(), zone());
    node->SetEagerDeoptInfo(zone(), new_frame_state,
                            node->eager_deopt_info()->feedback_to_update());
    UpdateDeoptFrame(new_frame_state);
  }

  template <class NodeT>
  void UpdateLazyDeoptInfo(NodeT* node) {
    static_assert(NodeT::kProperties.can_lazy_deopt());
    DeoptFrame* new_frame_state =
        DeepClone(node->lazy_deopt_info()->top_frame(), zone());

    interpreter::Register result_location =
        interpreter::Register::virtual_accumulator();
    int result_size = 1;
    switch (node->lazy_deopt_info()->top_frame().type()) {
      case DeoptFrame::FrameType::kInterpretedFrame:
        // Interpreted frames obviously need a result location.
        result_location = node->lazy_deopt_info()->result_location();
        result_size = node->lazy_deopt_info()->result_size();
        break;
      case DeoptFrame::FrameType::kInlinedArgumentsFrame:
      case DeoptFrame::FrameType::kConstructInvokeStubFrame:
        break;
      case DeoptFrame::FrameType::kBuiltinContinuationFrame:
        // Normally if the function is going to be deoptimized then the top
        // frame should be an interpreted one, except for LazyDeoptContinuation
        // builtin.
        switch (node->lazy_deopt_info()
                    ->top_frame()
                    .as_builtin_continuation()
                    .builtin_id()) {
          case Builtin::kGenericLazyDeoptContinuation:
          case Builtin::kGetIteratorWithFeedbackLazyDeoptContinuation:
          case Builtin::kCallIteratorWithFeedbackLazyDeoptContinuation:
            result_location = node->lazy_deopt_info()->result_location();
            result_size = node->lazy_deopt_info()->result_size();
            break;
          default:
            break;
        }
    }

    node->SetLazyDeoptInfo(zone(), new_frame_state, result_location,
                           result_size,
                           node->lazy_deopt_info()->feedback_to_update());
    UpdateDeoptFrame(new_frame_state);
  }

 private:
  void UpdateDeoptFrame(DeoptFrame* frame) {
    // TODO: zone-allocate, don't re-compute everything.
    VirtualObjectList* virtual_objects = new VirtualObjectList();
    std::unordered_map<ValueNode*, VirtualObject*> vobj_map;

    // TODO: only use live objects.

    // Step 1: allocating the virtual object (needs to happen before setting the
    // fields to handle nested virtual objects).
    TRACE("> UpdateDeoptFrame. Step 1, allocating Vobjs");
    int next_id = 0;
    for (auto& [node, info] : candidates()) {
      if (info.status == CandidateStatus::kCannotElide) continue;
      TRACE(">> id=" << next_id << " candidate=" << PRINT_NODE(node));
      DCHECK_NE(info.kind, Vobj::Kind::kFixedDoubleArray);
      bool is_fixed_double = false;
      VirtualObject::Type kind = node->object()->type();
      int field_count =
          static_cast<int>(FieldCountFromByteSizeAndKind(info.byte_size, kind));
      TRACE(">>> field_count=" << field_count
                               << " (byte_size=" << info.byte_size << ")");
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
      if (info.status == CandidateStatus::kCannotElide) continue;
      TRACE(">> id=" << next_id << " candidate=" << PRINT_NODE(node));
      DCHECK_NE(info.kind, Vobj::Kind::kFixedDoubleArray);
      bool is_fixed_double = false;
      VirtualObject* vobj = vobj_map.at(node);
      TRACE(">>> vobj id:" << NODE_ID(vobj));
      int field_count = vobj->slot_count();
      TRACE(">>> field_count=" << field_count
                               << " (byte_size=" << info.byte_size << ")");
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
            alloc_value && candidates().contains(alloc_value) &&
            candidates().at(alloc_value).status !=
                CandidateStatus::kCannotElide) {
          field_value = vobj_map.at(alloc_value);
          TRACE(">>>> field is also candidate: actual value is "
                << NODE_ID(field_value));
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

      vobj->set_allocation(node);
    }

    UpdateVirtualObjects(frame, *virtual_objects);

    // TODO: actually, we don't really need to call UpdateFrameState and just
    // update the Vobjs and that should be enough no??? To continue: comment the
    // UpdateFrameState, and look into the failing test when running: for
    // filename in test/mjsunit/turbolev/*.js; do out/x64.debug/d8
    // --allow-natives-syntax --turbolev test/mjsunit/mjsunit.js
    // --no-maglev-object-tracking --turbolev-escape-analysis
    // --no-trace-turbolev-escape-analysis $filename; done

    UpdateFrameState(frame, vobj_map, data_);
  }

  Zone* zone() { return data_.zone; }
  Candidates& candidates() { return data_.candidates; }
  MemoryContent& memory() { return data_.memory; }
  ZoneAbslFlatHashMap<NodeBase*, Snapshot>& snapshots() {
    return data_.snapshots;
  }
  ZoneAbslFlatHashMap<MemoryAddress, Key>& keys_mappings() {
    return data_.keys_mappings;
  }
  MaglevGraphLabeller* labeller() { return data_.labeller(); }

  EscapeAnalysisData& data_;
};

// TODO: this is not the base actually; swap the names.
class EliderBase : public Elider {
 public:
  EliderBase(EscapeAnalysisData& data) : Elider(data), data_(data) {}

  BlockPostProcessResult PostProcessBasicBlock(BasicBlock* block) {
    TRACE("PostProcessBasicBlock " << BLOCK_ID(block));
    if (new_phis().contains(block)) {
      TRACE("> Inserting new phis");
      block->nodes().insert(block->nodes().begin(),
                            new_phis().at(block)->begin(),
                            new_phis().at(block)->end());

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
    if (snapshots().contains(node)) {
      if (!memory().IsSealed()) memory().Seal();
      DCHECK(snapshots().contains(node));
      Snapshot snapshot = snapshots().at(node);
      TRACE("Process node " << NODE_ID(node) << " ==> opening snapshot "
                            << snapshot.data());
      memory().StartNewSnapshot(snapshot);
    }

    return Elider::Process(node, state);
  }

  MemoryContent& memory() { return data_.memory; }
  ZoneAbslFlatHashMap<NodeBase*, Snapshot>& snapshots() {
    return data_.snapshots;
  }
  ZoneAbslFlatHashMap<BasicBlock*, ZoneVector<EscapeAnalysisPhi*>*>&
  new_phis() {
    return data_.new_phis;
  }
  MaglevGraphLabeller* labeller() { return data_.labeller(); }

 private:
  EscapeAnalysisData& data_;
};

void EscapeAnalysis::ElideCandidates() {
  TRACE("\n\nEscapeAnalysis::ElideCandidates");
  GraphProcessor<EliderBase> processor(data_);
  processor.ProcessGraph(data_.graph);
}

}  // namespace v8::internal::maglev