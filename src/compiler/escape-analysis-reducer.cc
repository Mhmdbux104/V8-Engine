// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/escape-analysis-reducer.h"

#include "src/compiler/all-nodes.h"
#include "src/compiler/simplified-operator.h"
#include "src/compiler/type-cache.h"
#include "src/frame-constants.h"

namespace v8 {
namespace internal {
namespace compiler {

#ifdef DEBUG
#define TRACE(...)                                    \
  do {                                                \
    if (FLAG_trace_turbo_escape) PrintF(__VA_ARGS__); \
  } while (false)
#else
#define TRACE(...)
#endif
EscapeAnalysisReducer::EscapeAnalysisReducer(
    Editor* editor, JSGraph* jsgraph, EscapeAnalysisResult analysis_result,
    Zone* zone)
    : AdvancedReducer(editor),
      jsgraph_(jsgraph),
      analysis_result_(analysis_result),
      object_id_cache_(zone),
      node_cache_(jsgraph->graph(), zone),
      arguments_elements_(zone),
      object_allocations_(zone),
      object_phis_(zone),
      zone_(zone) {}

Node* EscapeAnalysisReducer::MaybeGuard(Node* original, Node* replacement) {
  // We might need to guard the replacement if the type of the {replacement}
  // node is not in a sub-type relation to the type of the the {original} node.
  Type* const replacement_type = NodeProperties::GetType(replacement);
  Type* const original_type = NodeProperties::GetType(original);
  if (!replacement_type->Is(original_type)) {
    Node* const control = NodeProperties::GetControlInput(original);
    replacement = jsgraph()->graph()->NewNode(
        jsgraph()->common()->TypeGuard(original_type), replacement, control);
    NodeProperties::SetType(replacement, original_type);
  }
  return replacement;
}

namespace {

Node* SkipTypeGuards(Node* node) {
  while (node->opcode() == IrOpcode::kTypeGuard) {
    node = NodeProperties::GetValueInput(node, 0);
  }
  return node;
}

FieldAccess FieldAccessFor(int offset, MachineType machine_type) {
  return {kTaggedBase, offset,       MaybeHandle<Name>(), MaybeHandle<Map>(),
          Type::Any(), machine_type, kFullWriteBarrier};
}

// If {node} is inside of an effect chain region, return the corresponding
// {BeginRegion}. Otherwise return {node}. Assumes {node} is on the effect
// chain.
Node* TryExitRegion(Node* node) {
  DCHECK_GE(node->op()->EffectInputCount(), 1);
  Node* position = node;
  while (true) {
    switch (position->opcode()) {
      case IrOpcode::kBeginRegion:
        return position;
      case IrOpcode::kFinishRegion:
      case IrOpcode::kEffectPhi:
      case IrOpcode::kStart:
        return node;
      default:
        DCHECK_GE(position->op()->EffectInputCount(), 1);
        position = NodeProperties::GetEffectInput(position);
    }
  }
}

template <class A>
intptr_t IndexOf(const std::vector<A>& v, const A& value) {
  intptr_t result =
      std::distance(v.begin(), std::find(v.begin(), v.end(), value));
  if (static_cast<size_t>(result) < v.size()) return result;
  return -1;
}

}  // namespace

Node* EscapeAnalysisReducer::ObjectIdNode(VirtualObject* vobject) {
  VirtualObject::Id id = vobject->id();
  if (id >= object_id_cache_.size()) object_id_cache_.resize(id + 1);
  if (!object_id_cache_[id]) {
    Node* node = jsgraph()->graph()->NewNode(jsgraph()->common()->ObjectId(id));
    NodeProperties::SetType(node, Type::Object());
    object_id_cache_[id] = node;
  }
  return object_id_cache_[id];
}

// Get a node representing the materialized object for the specified effect
// input edge of {location}.
Node* EscapeAnalysisReducer::MaterializedObjectForEffectEdge(
    VirtualObject* vobject_requested, EffectEdge edge) {
  Materialization materialzed_at_input =
      analysis_result().MaterializationOf(vobject_requested, edge.before);
  if (materialzed_at_input != Materialization::Dematerialized()) {
    Node* materialization_location;
    bool success =
        materialzed_at_input.IsMaterialized(&materialization_location);
    CHECK(success);
    return MaterializedObjectAfterNode(vobject_requested,
                                       materialization_location);
  }
  DCHECK_EQ(Materialization::Materialized(edge.after),
            analysis_result().MaterializationOf(vobject_requested, edge.after));
  Node*& result = object_allocations_[std::make_tuple(
      vobject_requested, edge.after, edge.effect_input)];
  if (result) return result;

  std::vector<VirtualObject*> to_materialize =
      analysis_result().MaterializedOnEffectEdge(edge.after, edge.effect_input);
  DCHECK_GT(to_materialize.size(), 0);
  intptr_t index_requested = IndexOf(to_materialize, vobject_requested);
  DCHECK_NE(-1, index_requested);

  Graph* graph = jsgraph()->graph();
  CommonOperatorBuilder* common = jsgraph()->common();

  Node* insert_position = TryExitRegion(edge.after);
  int insert_position_predecessor_index =
      insert_position == edge.after ? edge.effect_input : 0;
  Node* effect = NodeProperties::GetEffectInput(
      insert_position, insert_position_predecessor_index);
  Node* control = NodeProperties::GetControlInput(edge.after);
  if (edge.after->opcode() == IrOpcode::kEffectPhi)
    control = NodeProperties::GetControlInput(control, edge.effect_input);
  effect = graph->NewNode(
      common->BeginRegion(RegionObservability::kNotObservable), effect);

  std::vector<Node*> allocate_nodes;
  std::vector<Node*> finish_region_nodes;
  allocate_nodes.reserve(to_materialize.size());
  finish_region_nodes.reserve(to_materialize.size());

  for (VirtualObject* vobject : to_materialize) {
    Node* original_allocate = vobject->allocation();
    Node* allocate = effect =
        graph->NewNode(original_allocate->op(), original_allocate->InputAt(0),
                       effect, control);
    NodeProperties::SetType(allocate,
                            NodeProperties::GetType(original_allocate));
    allocate_nodes.push_back(allocate);
  }
  Node* init_position = effect;
  // Generate the {FinishRegion} nodes first to break DFS cycles.
  for (size_t i = 0; i < to_materialize.size(); ++i) {
    VirtualObject* vobject = to_materialize[i];
    Node* allocate = allocate_nodes[i];
    Node* finish_region = effect =
        graph->NewNode(common->FinishRegion(), allocate, effect);
    NodeProperties::SetType(finish_region, NodeProperties::GetType(allocate));
    finish_region_nodes.push_back(finish_region);
    object_allocations_[std::make_tuple(vobject, edge.after,
                                        edge.effect_input)] = finish_region;
  }
  NodeProperties::ReplaceEffectInput(insert_position,
                                     finish_region_nodes.back(),
                                     insert_position_predecessor_index);

  // Then initialize all objects, the nodes are inserted before the
  // {FinishRegion} nodes.
  effect = init_position;
  for (size_t i = 0; i < to_materialize.size(); ++i) {
    VirtualObject* vobject = to_materialize[i];
    Node* allocate = allocate_nodes[i];
    for (int offset = 0; offset < vobject->size(); offset += kPointerSize) {
      if (FieldState field = analysis_result().GetVirtualObjectField(
              vobject, offset, edge.before)) {
        if (field.node->opcode() != IrOpcode::kDead) {
          DCHECK_NE(field.machine_type, MachineType::None());
          Node* value = field.node;
          bool value_allocated_here = false;
          if (VirtualObject* vobject_value =
                  analysis_result().GetVirtualObject(value)) {
            intptr_t index = IndexOf(to_materialize, vobject_value);
            if (index != -1) {
              value = allocate_nodes[index];
              value_allocated_here = true;
            }
          }
          effect =
              graph->NewNode(jsgraph()->simplified()->StoreField(
                                 FieldAccessFor(offset, field.machine_type)),
                             allocate, value, effect, control);
          if (!value_allocated_here) ReplaceInputs(effect, edge);
        }
      }
    }
  }
  NodeProperties::ReplaceEffectInput(finish_region_nodes[0], effect);
  return finish_region_nodes[index_requested];
}

Node* EscapeAnalysisReducer::MaterializedObjectAfterNode(VirtualObject* vobject,
                                                         Node* node) {
  int effect_inputs = node->op()->EffectInputCount();
  DCHECK_GE(effect_inputs, 1);
  if (effect_inputs == 1) {
    return MaterializedObjectForEffectEdge(
        vobject,
        EffectEdge{analysis_result().OriginalEffectInput(node, 0), 0, node});
  }
  DCHECK_EQ(IrOpcode::kEffectPhi, node->opcode());
  Node*& phi = object_phis_[std::make_pair(vobject, node)];
  if (phi) return phi;
  // A sentinel node to make the recursion terminate.
  phi = jsgraph()->graph()->NewNode(jsgraph()->common()->Dead());
  for (int i = 0; i < effect_inputs; ++i) {
    phi->AppendInput(
        jsgraph()->zone(),
        MaterializedObjectForEffectEdge(
            vobject, EffectEdge{analysis_result().OriginalEffectInput(node, i),
                                i, node}));
  }
  phi->AppendInput(jsgraph()->zone(), NodeProperties::GetControlInput(node));
  NodeProperties::SetType(phi, Type::Any());
  NodeProperties::ChangeOp(
      phi, jsgraph()->common()->Phi(MachineRepresentation::kTaggedPointer,
                                    effect_inputs));
  return phi;
}

Reduction EscapeAnalysisReducer::Reduce(Node* node) {
  if (Node* replacement = analysis_result().GetReplacementOf(node)) {
    DCHECK(node->opcode() != IrOpcode::kAllocate &&
           node->opcode() != IrOpcode::kFinishRegion);
    DCHECK_NE(replacement, node);
    if (node->op()->EffectInputCount() == 1) {
      if (VirtualObject* vobject =
              analysis_result().GetVirtualObject(SkipTypeGuards(replacement))) {
        Node* materialization_location;
        if (analysis_result()
                .MaterializationOf(vobject, node)
                .IsMaterialized(&materialization_location)) {
          replacement =
              MaterializedObjectAfterNode(vobject, materialization_location);
        }
      }
    }
    if (replacement != jsgraph()->Dead()) {
      replacement = MaybeGuard(node, replacement);
    }
    RelaxEffectsAndControls(node);
    TRACE("replace %s with %s\n", AsString(node).c_str(),
          AsString(replacement).c_str());
    return Replace(replacement);
  }
  switch (node->opcode()) {
    case IrOpcode::kAllocate: {
      if (VirtualObject* vobject = analysis_result().GetVirtualObject(node)) {
        RelaxEffectsAndControls(node);
      }
      return NoChange();
    }
    case IrOpcode::kFinishRegion: {
      Node* effect = NodeProperties::GetEffectInput(node, 0);
      if (effect->opcode() == IrOpcode::kBeginRegion) {
        RelaxEffectsAndControls(effect);
        RelaxEffectsAndControls(node);
      }
      return NoChange();
    }
    case IrOpcode::kNewArgumentsElements:
      arguments_elements_.insert(node);
      return NoChange();
    default:
      if (node->op()->EffectInputCount() == 1) {
        if (Node* input = analysis_result().OriginalEffectInput(node, 0)) {
          ReplaceInputs(node, EffectEdge{input, 0, node});
        }
      }
      return NoChange();
  }
}

// While doing DFS on the FrameState tree, we have to recognize duplicate
// occurrences of virtual objects.
class Deduplicator {
 public:
  explicit Deduplicator(Zone* zone) : is_duplicate_(zone) {}
  bool SeenBefore(VirtualObject* vobject) {
    VirtualObject::Id id = vobject->id();
    if (id >= is_duplicate_.size()) {
      is_duplicate_.resize(id + 1);
    }
    bool is_duplicate = is_duplicate_[id];
    is_duplicate_[id] = true;
    return is_duplicate;
  }

 private:
  ZoneVector<bool> is_duplicate_;
};

void EscapeAnalysisReducer::ReplaceInputs(Node* node, EffectEdge effect_edge) {
  TRACE("ReplaceInputs(%s#%d)\n", node->op()->mnemonic(), node->id());
  for (Edge edge : node->input_edges()) {
    Node* input = edge.to();
    if (input->opcode() == IrOpcode::kFrameState) {
      Deduplicator deduplicator(zone());
      if (Node* ret = ReduceDeoptState(input, effect_edge, &deduplicator)) {
        node->ReplaceInput(edge.index(), ret);
      }
    } else if (NodeProperties::IsValueEdge(edge) ||
               NodeProperties::IsContextEdge(edge)) {
      if (VirtualObject* vobject =
              analysis_result().GetVirtualObject(SkipTypeGuards(input))) {
        node->ReplaceInput(edge.index(), MaterializedObjectForEffectEdge(
                                             vobject, effect_edge));
      }
    }
  }
}

Node* EscapeAnalysisReducer::ReduceDeoptState(Node* node,
                                              EffectEdge effect_edge,
                                              Deduplicator* deduplicator) {
  if (node->opcode() == IrOpcode::kFrameState) {
    NodeHashCache::Constructor new_node(&node_cache_, node);
    // This input order is important to match the DFS traversal used in the
    // instruction selector. Otherwise, the instruction selector might find a
    // duplicate node before the original one.
    for (int input_id : {kFrameStateOuterStateInput, kFrameStateFunctionInput,
                         kFrameStateParametersInput, kFrameStateContextInput,
                         kFrameStateLocalsInput, kFrameStateStackInput}) {
      Node* input = node->InputAt(input_id);
      new_node.ReplaceInput(ReduceDeoptState(input, effect_edge, deduplicator),
                            input_id);
    }
    return new_node.Get();
  } else if (node->opcode() == IrOpcode::kStateValues) {
    NodeHashCache::Constructor new_node(&node_cache_, node);
    for (int i = 0; i < node->op()->ValueInputCount(); ++i) {
      Node* input = NodeProperties::GetValueInput(node, i);
      new_node.ReplaceValueInput(
          ReduceDeoptState(input, effect_edge, deduplicator), i);
    }
    return new_node.Get();
  } else if (VirtualObject* vobject =
                 analysis_result().GetVirtualObject(SkipTypeGuards(node))) {
    if (analysis_result().MaterializationOf(vobject, effect_edge.after) ==
        Materialization::Dematerialized()) {
      if (deduplicator->SeenBefore(vobject)) {
        return ObjectIdNode(vobject);
      } else {
        std::vector<Node*> inputs;
        for (int offset = 0; offset < vobject->size(); offset += kPointerSize) {
          Node* field =
              analysis_result()
                  .GetVirtualObjectField(vobject, offset, effect_edge.before)
                  .node;
          CHECK_NOT_NULL(field);
          if (field != jsgraph()->Dead()) {
            inputs.push_back(
                ReduceDeoptState(field, effect_edge, deduplicator));
          }
        }
        int num_inputs = static_cast<int>(inputs.size());
        NodeHashCache::Constructor new_node(
            &node_cache_,
            jsgraph()->common()->ObjectState(vobject->id(), num_inputs),
            num_inputs, &inputs.front(), NodeProperties::GetType(node));
        return new_node.Get();
      }
    } else {
      return MaterializedObjectForEffectEdge(vobject, effect_edge);
    }
  } else {
    return node;
  }
}

void EscapeAnalysisReducer::VerifyReplacement() const {
  AllNodes all(zone(), jsgraph()->graph());
  for (Node* node : all.reachable) {
    if (node->opcode() == IrOpcode::kAllocate) {
      if (analysis_result().GetVirtualObject(node)) {
        for (Node* use : node->uses()) {
          if (all.IsLive(use)) {
            use->Print();
            for (Node* use_use : use->uses()) {
              if (all.IsLive(use_use)) {
                use_use->Print();
                for (Node* use_use_use : use_use->uses()) {
                  if (all.IsLive(use_use_use)) use_use_use->Print();
                }
              }
            }
          }
        }
        V8_Fatal(__FILE__, __LINE__,
                 //        PrintF(
                 "Escape analysis failed to remove node %s#%d\n",
                 node->op()->mnemonic(), node->id());
      }
    }
  }
}

void EscapeAnalysisReducer::Finalize() {
  for (Node* node : arguments_elements_) {
    DCHECK_EQ(IrOpcode::kNewArgumentsElements, node->opcode());
    int mapped_count = OpParameter<int>(node);

    Node* arguments_frame = NodeProperties::GetValueInput(node, 0);
    if (arguments_frame->opcode() != IrOpcode::kArgumentsFrame) continue;
    Node* arguments_length = NodeProperties::GetValueInput(node, 1);
    if (arguments_length->opcode() != IrOpcode::kArgumentsLength) continue;

    // If mapped arguments are specified, then their number is always equal to
    // the number of formal parameters. This allows to use just the three-value
    // {ArgumentsStateType} enum because the deoptimizer can reconstruct the
    // value of {mapped_count} from the number of formal parameters.
    DCHECK_IMPLIES(
        mapped_count != 0,
        mapped_count == FormalParameterCountOf(arguments_length->op()));
    ArgumentsStateType type = IsRestLengthOf(arguments_length->op())
                                  ? ArgumentsStateType::kRestParameter
                                  : (mapped_count == 0)
                                        ? ArgumentsStateType::kUnmappedArguments
                                        : ArgumentsStateType::kMappedArguments;

    Node* arguments_length_state = nullptr;
    for (Edge edge : arguments_length->use_edges()) {
      Node* use = edge.from();
      switch (use->opcode()) {
        case IrOpcode::kObjectState:
        case IrOpcode::kTypedObjectState:
        case IrOpcode::kStateValues:
        case IrOpcode::kTypedStateValues:
          if (!arguments_length_state) {
            arguments_length_state = jsgraph()->graph()->NewNode(
                jsgraph()->common()->ArgumentsLengthState(type));
            NodeProperties::SetType(arguments_length_state,
                                    Type::OtherInternal());
          }
          edge.UpdateTo(arguments_length_state);
          break;
        default:
          break;
      }
    }

    bool escaping_use = false;
    ZoneVector<Node*> loads(zone());
    for (Edge edge : node->use_edges()) {
      Node* use = edge.from();
      if (!NodeProperties::IsValueEdge(edge)) continue;
      if (use->use_edges().empty()) {
        // A node without uses is dead, so we don't have to care about it.
        continue;
      }
      switch (use->opcode()) {
        case IrOpcode::kStateValues:
        case IrOpcode::kTypedStateValues:
        case IrOpcode::kObjectState:
        case IrOpcode::kTypedObjectState:
          break;
        case IrOpcode::kLoadElement:
          if (mapped_count == 0) {
            loads.push_back(use);
          } else {
            escaping_use = true;
          }
          break;
        case IrOpcode::kLoadField:
          if (FieldAccessOf(use->op()).offset == FixedArray::kLengthOffset) {
            loads.push_back(use);
          } else {
            escaping_use = true;
          }
          break;
        default:
          // If the arguments elements node node is used by an unhandled node,
          // then we cannot remove this allocation.
          escaping_use = true;
          break;
      }
      if (escaping_use) break;
    }
    if (!escaping_use) {
      Node* arguments_elements_state = jsgraph()->graph()->NewNode(
          jsgraph()->common()->ArgumentsElementsState(type));
      NodeProperties::SetType(arguments_elements_state, Type::OtherInternal());
      ReplaceWithValue(node, arguments_elements_state);

      ElementAccess stack_access;
      stack_access.base_is_tagged = BaseTaggedness::kUntaggedBase;
      // Reduce base address by {kPointerSize} such that (length - index)
      // resolves to the right position.
      stack_access.header_size =
          CommonFrameConstants::kFixedFrameSizeAboveFp - kPointerSize;
      stack_access.type = Type::NonInternal();
      stack_access.machine_type = MachineType::AnyTagged();
      stack_access.write_barrier_kind = WriteBarrierKind::kNoWriteBarrier;
      const Operator* load_stack_op =
          jsgraph()->simplified()->LoadElement(stack_access);

      for (Node* load : loads) {
        switch (load->opcode()) {
          case IrOpcode::kLoadElement: {
            Node* index = NodeProperties::GetValueInput(load, 1);
            // {offset} is a reverted index starting from 1. The base address is
            // adapted to allow offsets starting from 1.
            Node* offset = jsgraph()->graph()->NewNode(
                jsgraph()->simplified()->NumberSubtract(), arguments_length,
                index);
            NodeProperties::SetType(offset,
                                    TypeCache::Get().kArgumentsLengthType);
            NodeProperties::ReplaceValueInput(load, arguments_frame, 0);
            NodeProperties::ReplaceValueInput(load, offset, 1);
            NodeProperties::ChangeOp(load, load_stack_op);
            break;
          }
          case IrOpcode::kLoadField: {
            DCHECK_EQ(FieldAccessOf(load->op()).offset,
                      FixedArray::kLengthOffset);
            Node* length = NodeProperties::GetValueInput(node, 1);
            ReplaceWithValue(load, length);
            break;
          }
          default:
            UNREACHABLE();
        }
      }
    }
  }
}

Node* NodeHashCache::Query(Node* node) {
  auto it = cache_.find(node);
  if (it != cache_.end()) {
    return *it;
  } else {
    return nullptr;
  }
}

NodeHashCache::Constructor::Constructor(NodeHashCache* cache,
                                        const Operator* op, int input_count,
                                        Node** inputs, Type* type)
    : node_cache_(cache), from_(nullptr) {
  if (node_cache_->temp_nodes_.size() > 0) {
    tmp_ = node_cache_->temp_nodes_.back();
    node_cache_->temp_nodes_.pop_back();
    int tmp_input_count = tmp_->InputCount();
    if (input_count <= tmp_input_count) {
      tmp_->TrimInputCount(input_count);
    }
    for (int i = 0; i < input_count; ++i) {
      if (i < tmp_input_count) {
        tmp_->ReplaceInput(i, inputs[i]);
      } else {
        tmp_->AppendInput(node_cache_->graph_->zone(), inputs[i]);
      }
    }
    NodeProperties::ChangeOp(tmp_, op);
  } else {
    tmp_ = node_cache_->graph_->NewNode(op, input_count, inputs);
  }
  NodeProperties::SetType(tmp_, type);
}

Node* NodeHashCache::Constructor::Get() {
  DCHECK(tmp_ || from_);
  Node* node;
  if (!tmp_) {
    node = node_cache_->Query(from_);
    if (!node) node = from_;
  } else {
    node = node_cache_->Query(tmp_);
    if (node) {
      node_cache_->temp_nodes_.push_back(tmp_);
    } else {
      node = tmp_;
      node_cache_->Insert(node);
    }
  }
  tmp_ = from_ = nullptr;
  return node;
}

Node* NodeHashCache::Constructor::MutableNode() {
  DCHECK(tmp_ || from_);
  if (!tmp_) {
    if (node_cache_->temp_nodes_.empty()) {
      tmp_ = node_cache_->graph_->CloneNode(from_);
    } else {
      tmp_ = node_cache_->temp_nodes_.back();
      node_cache_->temp_nodes_.pop_back();
      int from_input_count = from_->InputCount();
      int tmp_input_count = tmp_->InputCount();
      if (from_input_count <= tmp_input_count) {
        tmp_->TrimInputCount(from_input_count);
      }
      for (int i = 0; i < from_input_count; ++i) {
        if (i < tmp_input_count) {
          tmp_->ReplaceInput(i, from_->InputAt(i));
        } else {
          tmp_->AppendInput(node_cache_->graph_->zone(), from_->InputAt(i));
        }
      }
      NodeProperties::SetType(tmp_, NodeProperties::GetType(from_));
      NodeProperties::ChangeOp(tmp_, from_->op());
    }
  }
  return tmp_;
}

#undef TRACE

}  // namespace compiler
}  // namespace internal
}  // namespace v8
