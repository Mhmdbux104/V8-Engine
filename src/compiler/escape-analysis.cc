// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/escape-analysis.h"

#include "src/bootstrapper.h"
#include "src/compiler/linkage.h"
#include "src/compiler/node-matchers.h"
#include "src/compiler/operator-properties.h"
#include "src/compiler/simplified-operator.h"
#include "src/zone/zone-list-inl.h"  // TODO(mstarzinger): Fix zone-handle-set.h instead!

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

// Keeps track of the changes to the current node during reduction.
// Encapsulates the current state of the IR graph and the reducer state like
// side-tables. All access to the IR and the reducer state should happen through
// a ReduceScope to ensure that changes and dependencies are tracked and all
// necessary node revisitations happen.
class ReduceScope {
 public:
  typedef EffectGraphReducer::Reduction Reduction;
  explicit ReduceScope(Node* node, Reduction* reduction)
      : current_node_(node), reduction_(reduction) {}

 protected:
  Node* current_node() const { return current_node_; }
  Reduction* reduction() { return reduction_; }

 private:
  Node* current_node_;
  Reduction* reduction_;
};

// A VariableTracker object keeps track of the values of variables at all points
// of the effect chain and introduces new phi nodes when necessary.
// Initially and by default, variables are mapped to nullptr, which means that
// the variable allocation point does not dominate the current point on the
// effect chain. We map variables that represent uninitialized memory to the
// Dead node to ensure it is not read.
// Unmapped values are impossible by construction, it is indistinguishable if a
// PersistentMap does not contain an element or maps it to the default element.
class VariableTracker {
 private:
  // The state of all variables at one point in the effect chain.
  class State {
    typedef PersistentMap<Variable, FieldState> Map;

   public:
    explicit State(Zone* zone) : map_(zone) {}
    FieldState Get(Variable var) const {
      CHECK(var != Variable::Invalid());
      return map_.Get(var);
    }
    void Set(Variable var, Node* node, MachineType machine_type) {
      CHECK(var != Variable::Invalid());
      return map_.Set(var, FieldState(node, machine_type));
    }
    Map::iterator begin() const { return map_.begin(); }
    Map::iterator end() const { return map_.end(); }
    bool operator!=(const State& other) const { return map_ != other.map_; }
    bool IdenticalHistory(const State& other) const {
      return map_.IdenticalHistory(other.map_);
    }

   private:
    Map map_;
  };

 public:
  VariableTracker(JSGraph* graph, EffectGraphReducer* reducer, Zone* zone);
  Variable NewVariable() { return Variable(next_variable_++); }
  FieldState Get(Variable var, Node* effect) const {
    return table_.Get(effect).Get(var);
  }
  Zone* zone() { return zone_; }

  class Scope : public ReduceScope {
   public:
    Scope(VariableTracker* tracker, Node* node, Reduction* reduction);
    ~Scope();
    Maybe<FieldState> Get(Variable var) {
      FieldState value = current_state_.Get(var);
      if (value.node && value.node->opcode() == IrOpcode::kDead) {
        // TODO(tebbi): We use {Dead} as a sentinel for uninitialized memory.
        // Reading uninitialized memory can only happen in unreachable code. In
        // this case, we have to mark the object as escaping to avoid dead nodes
        // in the graph. This is a workaround that should be removed once we can
        // handle dead nodes everywhere.
        return Nothing<FieldState>();
      }
      return Just(value);
    }
    void Set(Variable var, Node* node, MachineType machine_type) {
      current_state_.Set(var, node, machine_type);
    }

   private:
    VariableTracker* states_;
    State current_state_;
  };

 private:
  State MergeInputs(Node* effect_phi);
  Zone* zone_;
  JSGraph* graph_;
  SparseSidetable<State> table_;
  ZoneVector<Node*> buffer_;
  EffectGraphReducer* reducer_;
  int next_variable_ = 0;

  DISALLOW_COPY_AND_ASSIGN(VariableTracker);
};

// Encapsulates the current state of the escape analysis reducer to preserve
// invariants regarding changes and re-visitation.
class EscapeAnalysisTracker : public ZoneObject {
 private:
  using MaterializationState = PersistentMap<VirtualObject*, Materialization>;

 public:
  EscapeAnalysisTracker(JSGraph* jsgraph, EffectGraphReducer* reducer,
                        Zone* zone)
      : virtual_objects_(zone),
        replacements_(zone),
        variable_states_(jsgraph, reducer, zone),
        materialized_(zone, MaterializationState(zone)),
        untrackable_allocations_(zone),
        original_effect_input_(zone),
        jsgraph_(jsgraph),
        zone_(zone) {}

  class Scope : public VariableTracker::Scope {
   public:
    Scope(EffectGraphReducer* reducer, EscapeAnalysisTracker* tracker,
          Node* node, Reduction* reduction)
        : VariableTracker::Scope(&tracker->variable_states_, node, reduction),
          tracker_(tracker),
          reducer_(reducer),
          currently_materialzied_(tracker->zone_) {
      int effect_inputs = current_node()->op()->EffectInputCount();
      if (effect_inputs > 0) {
        for (int i = 0; i < effect_inputs; ++i) {
          tracker->original_effect_input_[std::make_pair(node, i)] =
              NodeProperties::GetEffectInput(node, i);
        }

        currently_materialzied_ = tracker_->materialized_.Get(
            NodeProperties::GetEffectInput(current_node(), 0));
      }
      if (effect_inputs > 1) {
        DCHECK_EQ(IrOpcode::kEffectPhi, node->opcode());
        MaterializationState first_input_state = tracker_->materialized_.Get(
            NodeProperties::GetEffectInput(current_node(), 0));
        currently_materialzied_ = first_input_state;
        bool is_loop_phi =
            effect_inputs == 2 &&
            NodeProperties::GetControlInput(current_node(), 0)->opcode() ==
                IrOpcode::kLoop;
        DCHECK_IMPLIES(
            NodeProperties::GetControlInput(current_node(), 0)->opcode() ==
                IrOpcode::kLoop,
            effect_inputs == 2);
        for (auto pair : first_input_state) {
          VirtualObject* vobject = pair.first;
          Materialization materialized = pair.second;

          DCHECK_NE(Materialization::Inaccessible(), materialized);

          TRACE("VirtualObject %i:\n", vobject->id());
          TRACE("  input 0: %s\n", AsString(materialized).c_str());

          if (is_loop_phi) {
            Materialization backedge_materialization =
                tracker_->materialized_
                    .Get(NodeProperties::GetEffectInput(current_node(), 1))
                    .Get(vobject);
            TRACE("  input 1 (backedge): %s\n",
                  AsString(backedge_materialization).c_str());
            materialized = materialized.MergeBackedge(backedge_materialization,
                                                      current_node());
          } else {
            for (int i = 1; i < effect_inputs; ++i) {
              Materialization input_materialization =
                  tracker_->materialized_
                      .Get(NodeProperties::GetEffectInput(current_node(), i))
                      .Get(vobject);
              TRACE("  input %i: %s\n", i,
                    AsString(input_materialization).c_str());
              materialized =
                  materialized.Merge(input_materialization, current_node());
            }
          }

          // Check for inconsistent representations.
          for (Variable var : *vobject) {
            FieldState field;
            if (Get(var).To(&field) && field.node &&
                field.machine_type == MachineType::None()) {
              materialized = Materialization::Materialized(current_node());
              TRACE("  fields have inconsistent representation\n");
              break;
            }
          }

          TRACE("  result:  %s\n", AsString(materialized).c_str());
          currently_materialzied_.Set(vobject, materialized);
        }

        for (auto pair : currently_materialzied_) {
          VirtualObject* vobject = pair.first;
          Materialization materialized = pair.second;
          if (materialized == Materialization::Materialized(current_node())) {
            for (Variable var : *vobject) {
              FieldState value;
              if (Get(var).To(&value) && value.node) {
                RequestMaterialization(value.node);
              }
            }
          }
        }
      }
      if (current_node()->opcode() == IrOpcode::kPhi) {
        Node* control = NodeProperties::GetControlInput(current_node());
        Node* effect_phi = nullptr;
        bool effect_phi_searched = false;
        int value_input_count = current_node()->op()->ValueInputCount();
        for (int i = 0; i < value_input_count; ++i) {
          Node* value_input = NodeProperties::GetValueInput(current_node(), i);
          if (tracker_->virtual_objects_.Get(value_input)) {
            if (!effect_phi_searched) {
              for (Node* use : control->uses()) {
                if (use->opcode() == IrOpcode::kEffectPhi) {
                  DCHECK_NULL(effect_phi);
                  effect_phi = use;
#ifdef DEBUG
                  break;
#endif
                }
              }
              effect_phi_searched = true;
            }
            if (effect_phi) {
              Node* effect_predecessor =
                  NodeProperties::GetEffectInput(effect_phi, i);
              Node* control_predecessor =
                  NodeProperties::GetControlInput(control, i);
              Node* force_materialization =
                  NewNode(tracker_->jsgraph_->common()->ForceMaterialization(),
                          value_input, effect_predecessor, control_predecessor);
              NodeProperties::SetType(force_materialization,
                                      NodeProperties::GetType(value_input));
              NodeProperties::ReplaceEffectInput(effect_phi,
                                                 force_materialization, i);
              NodeProperties::ReplaceValueInput(current_node(),
                                                force_materialization, i);
            }
          }
        }
      }
    }

    VirtualObject* GetVirtualObject(Node* node) {
      if (VirtualObject* vobject = tracker_->virtual_objects_.Get(node)) {
        if (current_node()->op()->EffectInputCount() == 0 ||
            currently_materialzied_.Get(vobject) ==
                Materialization::Dematerialized()) {
          return vobject;
        }
      }
      return nullptr;
    }

    // Create or retrieve a virtual object for the current node.
    VirtualObject* InitVirtualObject(int size) {
      DCHECK_EQ(IrOpcode::kAllocate, current_node()->opcode());
      VirtualObject* vobject = tracker_->virtual_objects_.Get(current_node());
      if (tracker_->untrackable_allocations_[current_node()] ||
          PretenureFlagOf(current_node()->op()) != PretenureFlag::NOT_TENURED) {
        // Partial escape analysis does not support pre-tenured objects because
        // object materialization relies on allocation folding to materialize
        // cycles in one atomic step.
        return nullptr;
      }
      if (vobject) {
        CHECK(vobject->size() == size);
      } else {
        vobject = tracker_->NewVirtualObject(current_node(), size);
      }
      if (vobject) {
        currently_materialzied_.Set(vobject, Materialization::Dematerialized());
      }
      vobject_ = vobject;
      return vobject;
    }

    void SetVirtualObject(Node* object) { vobject_ = GetVirtualObject(object); }

    void RequestMaterialization(Node* node) {
      if (VirtualObject* vobject = tracker_->virtual_objects_.Get(node)) {
        if (current_node()->op()->EffectInputCount() > 0 &&
            vobject->RequirePartiallyMaterialized()) {
          if (!currently_materialzied_.Get(vobject).IsMaterialized()) {
            TRACE("Requesting materialization of VirtualObject %i\n",
                  vobject->id());
            currently_materialzied_.Set(
                vobject, Materialization::Materialized(current_node()));
            for (Variable var : *vobject) {
              FieldState value;
              if (Get(var).To(&value) && value.node)
                RequestMaterialization(value.node);
            }
          }
        } else {
          TRACE(
              "Enforcing global materialization of virtual object %i due to "
              "use by %s\n",
              vobject->id(), AsString(current_node()).c_str());
          Node* allocation = vobject->allocation();
          tracker_->untrackable_allocations_[allocation] = true;
          reducer_->Revisit(allocation);
        }
      }
    }

    void RequestMaterializationAllInputs() {
      int value_input_count = current_node()->op()->ValueInputCount();
      for (int i = 0; i < value_input_count; ++i) {
        Node* input = NodeProperties::GetValueInput(current_node(), i);
        RequestMaterialization(input);
      }
      if (OperatorProperties::HasContextInput(current_node()->op())) {
        Node* context = NodeProperties::GetContextInput(current_node());
        RequestMaterialization(context);
      }
    }

    // The inputs of the current node have to be accessed through the scope to
    // ensure that they respect the node replacements.
    Node* ValueInput(int i) {
      return tracker_->ResolveReplacement(
          NodeProperties::GetValueInput(current_node(), i));
    }
    Node* ContextInput() {
      return tracker_->ResolveReplacement(
          NodeProperties::GetContextInput(current_node()));
    }

    void SetReplacement(Node* replacement) {
      replacement_ = replacement;
      vobject_ = replacement ? GetVirtualObject(replacement) : nullptr;
      TRACE("Set %s as replacement.\n", AsString(replacement).c_str());
    }

    void MarkForDeletion() { SetReplacement(tracker_->jsgraph_->Dead()); }

    template <typename... Args>
    Node* NewNode(Args&&... args) {
      return reducer_->NewNode(std::forward<Args>(args)...);
    }

    ~Scope() {
      if (replacement_ != tracker_->replacements_[current_node()] ||
          vobject_ != tracker_->virtual_objects_.Get(current_node())) {
        reduction()->set_value_changed();
      }
      if (currently_materialzied_ !=
          tracker_->materialized_.Get(current_node())) {
        reduction()->set_effect_changed();
      }
      tracker_->replacements_[current_node()] = replacement_;
      tracker_->virtual_objects_.Set(current_node(), vobject_);
      tracker_->materialized_.Set(current_node(), currently_materialzied_);
    }

   private:
    EscapeAnalysisTracker* tracker_;
    EffectGraphReducer* reducer_;
    VirtualObject* vobject_ = nullptr;
    Node* replacement_ = nullptr;
    MaterializationState currently_materialzied_;
  };

  Node* GetReplacementOf(Node* node) const { return replacements_[node]; }
  Node* ResolveReplacement(Node* node) {
    if (Node* replacement = GetReplacementOf(node)) {
      // Replacements cannot have replacements. This is important to ensure
      // re-visitation: If a replacement is replaced, then all nodes accessing
      // the replacement have to be updated.
      DCHECK_NULL(GetReplacementOf(replacement));
      return replacement;
    }
    return node;
  }

 private:
  friend class EscapeAnalysisResult;
  static const size_t kMaxTrackedObjects = 100;

  VirtualObject* NewVirtualObject(Node* allocation, int size) {
    if (next_object_id_ >= kMaxTrackedObjects) return nullptr;
    int id = next_object_id_++;
    return new (zone_) VirtualObject(&variable_states_, allocation, id, size);
  }

  SparseSidetable<VirtualObject*> virtual_objects_;
  Sidetable<Node*> replacements_;
  VariableTracker variable_states_;
  SparseSidetable<MaterializationState> materialized_;
  Sidetable<bool> untrackable_allocations_;
  ZoneUnorderedMap<std::pair<Node*, int>, Node*> original_effect_input_;
  VirtualObject::Id next_object_id_ = 0;
  JSGraph* const jsgraph_;
  Zone* const zone_;

  DISALLOW_COPY_AND_ASSIGN(EscapeAnalysisTracker);
};

EffectGraphReducer::EffectGraphReducer(
    Graph* graph, std::function<void(Node*, Reduction*)> reduce, Zone* zone)
    : graph_(graph),
      state_(graph, kNumStates),
      revisit_(zone),
      revisit_phis_(zone),
      stack_(zone),
      reduce_(reduce),
      reduced_once_(zone) {}

bool EffectGraphReducer::HasReducedInputs(Node* node) {
  if (reduced_once_[node]) return true;
  if (node->opcode() == IrOpcode::kLoop ||
      (NodeProperties::IsPhi(node) &&
       NodeProperties::GetControlInput(node)->opcode() == IrOpcode::kLoop)) {
    return reduced_once_[node->InputAt(0)];
  }
  for (Node* input : node->inputs()) {
    if (!reduced_once_[input]) return false;
  }
  return true;
}

void EffectGraphReducer::ReduceFrom(Node* node) {
  // Perform DFS and eagerly trigger revisitation as soon as possible.
  // A stack element {node, i} indicates that input i of node should be visited
  // next.
  DCHECK(stack_.empty());
  stack_.push({node, 0});
  while (!stack_.empty()) {
    Node* current = stack_.top().node;
    int& input_index = stack_.top().input_index;
    if (input_index < current->InputCount()) {
      Node* input = current->InputAt(input_index);
      input_index++;
      switch (state_.Get(input)) {
        case State::kVisited:
          // The input is already reduced.
          break;
        case State::kOnStack:
          // The input is on the DFS stack right now, so it will be revisited
          // later anyway.
          break;
        case State::kUnvisited:
        case State::kRevisit: {
          state_.Set(input, State::kOnStack);
          stack_.push({input, 0});
          break;
        }
      }
    } else {
      stack_.pop();
      if (HasReducedInputs(current)) {
        bool was_reduced_once = reduced_once_[current];
        reduced_once_[current] = true;
        Reduction reduction;
        reduce_(current, &reduction);

        for (Edge edge : current->use_edges()) {
          // Mark uses for revisitation.
          if (!was_reduced_once || (NodeProperties::IsEffectEdge(edge)
                                        ? reduction.effect_changed()
                                        : reduction.value_changed())) {
            Revisit(edge.from());
          }
        }
      }
      state_.Set(current, State::kVisited);
      // Process the revisitation buffer immediately. This improves performance
      // of escape analysis. Using a stack for {revisit_} reverses the order in
      // which the revisitation happens. This also seems to improve performance.
      while (!revisit_.empty()) {
        Node* revisit = revisit_.top();
        if (state_.Get(revisit) == State::kRevisit) {
          state_.Set(revisit, State::kOnStack);
          stack_.push({revisit, 0});
        }
        revisit_.pop();
      }
      while (stack_.empty() && !revisit_phis_.empty()) {
        Node* revisit = revisit_phis_.top();
        if (state_.Get(revisit) == State::kRevisit) {
          state_.Set(revisit, State::kOnStack);
          stack_.push({revisit, 0});
        }
        revisit_phis_.pop();
      }
    }
  }
}

void EffectGraphReducer::Revisit(Node* node) {
  if (state_.Get(node) == State::kVisited) {
    TRACE("  Queueing for revisit: %s\n", AsString(node).c_str());
    state_.Set(node, State::kRevisit);
    if (node->opcode() == IrOpcode::kEffectPhi) {
      revisit_phis_.push(node);
    } else {
      revisit_.push(node);
    }
  }
}

VariableTracker::VariableTracker(JSGraph* graph, EffectGraphReducer* reducer,
                                 Zone* zone)
    : zone_(zone),
      graph_(graph),
      table_(zone, State(zone)),
      buffer_(zone),
      reducer_(reducer) {}

VariableTracker::Scope::Scope(VariableTracker* tracker, Node* node,
                              Reduction* reduction)
    : ReduceScope(node, reduction),
      states_(tracker),
      current_state_(tracker->zone_) {
  switch (node->opcode()) {
    case IrOpcode::kEffectPhi:
      current_state_ = states_->MergeInputs(node);
      break;
    default:
      int effect_inputs = node->op()->EffectInputCount();
      if (effect_inputs == 1) {
        current_state_ =
            states_->table_.Get(NodeProperties::GetEffectInput(node, 0));
      } else {
        DCHECK_EQ(0, effect_inputs);
      }
  }
}

VariableTracker::Scope::~Scope() {
  if (!reduction()->effect_changed() &&
      states_->table_.Get(current_node()) != current_state_) {
    reduction()->set_effect_changed();
  }
  states_->table_.Set(current_node(), current_state_);
}

VariableTracker::State VariableTracker::MergeInputs(Node* effect_phi) {
  // A variable that is mapped to [nullptr] was not assigned a value on every
  // execution path to the current effect phi. Relying on the invariant that
  // every variable is initialized (at least with a sentinel like the Dead
  // node), this means that the variable initialization does not dominate the
  // current point. So for loop effect phis, we can keep nullptr for a variable
  // as long as the first input of the loop has nullptr for this variable. For
  // non-loop effect phis, we can even keep it nullptr as long as any input has
  // nullptr.
  DCHECK_EQ(IrOpcode::kEffectPhi, effect_phi->opcode());
  int arity = effect_phi->op()->EffectInputCount();
  Node* control = NodeProperties::GetControlInput(effect_phi, 0);
  TRACE("control: %s\n", AsString(control).c_str());
  bool is_loop = control->opcode() == IrOpcode::kLoop;
  buffer_.reserve(arity + 1);

  State old_state = table_.Get(effect_phi);
  State first_input = table_.Get(NodeProperties::GetEffectInput(effect_phi, 0));
  if (old_state.IdenticalHistory(table_.Default())) {
    bool identical_inputs = true;
    for (int i = 1; i < arity; ++i) {
      State input = table_.Get(NodeProperties::GetEffectInput(effect_phi, i));
      if (is_loop && input.IdenticalHistory(table_.Default())) {
        TRACE("  initial loop visit\n");
        return first_input;
      }
      if (!input.IdenticalHistory(first_input)) {
        identical_inputs = false;
        break;
      }
    }
    if (identical_inputs) {
      TRACE("  identical inputs\n");
      return first_input;
    }
  }
  State result = first_input;
  for (std::pair<Variable, FieldState> var_value : first_input) {
    if (FieldState value = var_value.second) {
      Variable var = var_value.first;
      TRACE("var %i:\n", var.id_);
      buffer_.clear();
      buffer_.push_back(value.node);
      MachineType machine_type = value.machine_type;
      bool identical_inputs = true;
      int num_defined_inputs = 1;
      TRACE("  input 0: %s\n", AsString(value.node).c_str());
      for (int i = 1; i < arity; ++i) {
        FieldState next_value =
            table_.Get(NodeProperties::GetEffectInput(effect_phi, i)).Get(var);
        if (next_value != value) identical_inputs = false;
        if (next_value.node != nullptr) {
          num_defined_inputs++;
          TRACE("  input %i: %s\n", i, AsString(next_value.node).c_str());
        } else {
          TRACE("  input %i: nullptr\n", i);
        }
        buffer_.push_back(next_value.node);
        if (next_value && next_value.machine_type != machine_type)
          machine_type = MachineType::None();
      }

      Node* old_value = old_state.Get(var).node;
      if (old_value) {
        TRACE("  old: %s\n", AsString(old_value).c_str());
      } else {
        TRACE("  old: nullptr\n");
      }
      // Reuse a previously created phi node if possible.
      if (old_value && old_value->opcode() == IrOpcode::kPhi &&
          NodeProperties::GetControlInput(old_value, 0) == control) {
        // Since a phi node can never dominate its control node,
        // [old_value] cannot originate from the inputs. Thus [old_value]
        // must have been created by a previous reduction of this [effect_phi].
        for (int i = 0; i < arity; ++i) {
          Node* old_input = NodeProperties::GetValueInput(old_value, i);
          if (old_input == buffer_[i] ||
              (old_input->opcode() == IrOpcode::kForceMaterialization &&
               NodeProperties::GetValueInput(old_input, 0) == buffer_[i])) {
            continue;
          }
          NodeProperties::ReplaceValueInput(
              old_value, buffer_[i] ? buffer_[i] : graph_->Dead(), i);
          reducer_->Revisit(old_value);
        }
        result.Set(var, old_value, machine_type);
      } else {
        if (num_defined_inputs == 1 && is_loop) {
          // For loop effect phis, the variable initialization dominates iff it
          // dominates the first input.
          DCHECK_EQ(2, arity);
          DCHECK_EQ(value.node, buffer_[0]);
          result.Set(var, value.node, machine_type);
        } else if (num_defined_inputs < arity) {
          // If the variable is undefined on some input of this non-loop effect
          // phi, then its initialization does not dominate this point.
          result.Set(var, nullptr, MachineType::None());
        } else {
          DCHECK_EQ(num_defined_inputs, arity);
          // We only create a phi if the values are different.
          if (identical_inputs) {
            result.Set(var, value.node, machine_type);
          } else {
            TRACE("Creating new phi\n");
            buffer_.push_back(control);
            Node* phi = reducer_->NewNode(
                graph_->common()->Phi(MachineRepresentation::kTagged, arity),
                arity + 1, &buffer_.front());
            // TODO(tebbi): Computing precise types here is tricky, because of
            // the necessary revisitations. If we really need this, we should
            // probably do it afterwards.
            NodeProperties::SetType(phi, Type::Any());
            result.Set(var, phi, machine_type);
          }
        }
      }
#ifdef DEBUG
      if (Node* result_node = result.Get(var).node) {
        TRACE("  result: %s\n", AsString(result_node).c_str());
      } else {
        TRACE("  result: nullptr\n");
      }
#endif
    }
  }
  return result;
}

namespace {

int OffsetOfFieldAccess(const Operator* op) {
  DCHECK(op->opcode() == IrOpcode::kLoadField ||
         op->opcode() == IrOpcode::kStoreField);
  FieldAccess access = FieldAccessOf(op);
  return access.offset;
}

Maybe<int> OffsetOfElementsAccess(const Operator* op, Node* index_node) {
  DCHECK(op->opcode() == IrOpcode::kLoadElement ||
         op->opcode() == IrOpcode::kStoreElement);
  Type* index_type = NodeProperties::GetType(index_node);
  if (!index_type->Is(Type::OrderedNumber())) return Nothing<int>();
  double max = index_type->Max();
  double min = index_type->Min();
  int index = static_cast<int>(min);
  if (!(index == min && index == max)) return Nothing<int>();
  ElementAccess access = ElementAccessOf(op);
  DCHECK_GE(ElementSizeLog2Of(access.machine_type.representation()),
            kPointerSizeLog2);
  return Just(access.header_size + (index << ElementSizeLog2Of(
                                        access.machine_type.representation())));
}

Node* LowerCompareMapsWithoutLoad(Node* checked_map,
                                  ZoneHandleSet<Map> const& checked_against,
                                  JSGraph* jsgraph) {
  Node* true_node = jsgraph->TrueConstant();
  Node* false_node = jsgraph->FalseConstant();
  Node* replacement = false_node;
  for (Handle<Map> map : checked_against) {
    Node* map_node = jsgraph->HeapConstant(map);
    // We cannot create a HeapConstant type here as we are off-thread.
    NodeProperties::SetType(map_node, Type::Internal());
    Node* comparison = jsgraph->graph()->NewNode(
        jsgraph->simplified()->ReferenceEqual(), checked_map, map_node);
    NodeProperties::SetType(comparison, Type::Boolean());
    if (replacement == false_node) {
      replacement = comparison;
    } else {
      replacement = jsgraph->graph()->NewNode(
          jsgraph->common()->Select(MachineRepresentation::kTaggedPointer),
          comparison, true_node, replacement);
      NodeProperties::SetType(replacement, Type::Boolean());
    }
  }
  return replacement;
}

void ReduceNode(const Operator* op, EscapeAnalysisTracker::Scope* current,
                JSGraph* jsgraph) {
  switch (op->opcode()) {
    case IrOpcode::kAllocate: {
      NumberMatcher size(current->ValueInput(0));
      if (!size.HasValue()) break;
      int size_int = static_cast<int>(size.Value());
      if (size_int != size.Value()) break;
      if (VirtualObject* vobject = current->InitVirtualObject(size_int)) {
        // Initialize with dead nodes as a sentinel for uninitialized memory.
        for (Variable field : *vobject) {
          current->Set(field, jsgraph->Dead(), MachineType::None());
        }
      }
      break;
    }
    case IrOpcode::kFinishRegion:
      current->SetVirtualObject(current->ValueInput(0));
      break;
    case IrOpcode::kStoreField: {
      Node* object = current->ValueInput(0);
      Node* value = current->ValueInput(1);
      VirtualObject* vobject = current->GetVirtualObject(object);
      Variable var;
      if (vobject && vobject->FieldAt(OffsetOfFieldAccess(op)).To(&var)) {
        current->Set(var, value, FieldAccessOf(op).machine_type);
        current->MarkForDeletion();
      } else {
        current->RequestMaterialization(object);
        current->RequestMaterialization(value);
      }
      break;
    }
    case IrOpcode::kStoreElement: {
      Node* object = current->ValueInput(0);
      Node* index = current->ValueInput(1);
      Node* value = current->ValueInput(2);
      VirtualObject* vobject = current->GetVirtualObject(object);
      int offset;
      Variable var;
      if (vobject && OffsetOfElementsAccess(op, index).To(&offset) &&
          vobject->FieldAt(offset).To(&var)) {
        current->Set(var, value, ElementAccessOf(op).machine_type);
        current->MarkForDeletion();
      } else {
        current->RequestMaterialization(value);
        current->RequestMaterialization(object);
      }
      break;
    }
    case IrOpcode::kLoadField: {
      Node* object = current->ValueInput(0);
      VirtualObject* vobject = current->GetVirtualObject(object);
      Variable var;
      FieldState value;
      if (vobject && vobject->FieldAt(OffsetOfFieldAccess(op)).To(&var) &&
          current->Get(var).To(&value)) {
        current->SetReplacement(value.node);
      } else {
        current->RequestMaterialization(object);
      }
      break;
    }
    case IrOpcode::kLoadElement: {
      Node* object = current->ValueInput(0);
      Node* index = current->ValueInput(1);
      VirtualObject* vobject = current->GetVirtualObject(object);
      int offset;
      Variable var;
      FieldState value;
      if (vobject && OffsetOfElementsAccess(op, index).To(&offset) &&
          vobject->FieldAt(offset).To(&var) && current->Get(var).To(&value)) {
        current->SetReplacement(value.node);
      } else {
        current->RequestMaterialization(object);
      }
      break;
    }
    case IrOpcode::kTypeGuard: {
      // The type-guard is re-introduced in the final reducer if the types
      // don't match.
      current->SetReplacement(current->ValueInput(0));
      break;
    }
    case IrOpcode::kReferenceEqual: {
      Node* left = current->ValueInput(0);
      Node* right = current->ValueInput(1);
      VirtualObject* left_object = current->GetVirtualObject(left);
      VirtualObject* right_object = current->GetVirtualObject(right);
      Node* replacement = nullptr;
      if (left_object && left_object->RequireAlwaysDematerialized()) {
        if (right_object && left_object->id() == right_object->id()) {
          replacement = jsgraph->TrueConstant();
        } else {
          replacement = jsgraph->FalseConstant();
        }
      } else if (right_object && right_object->RequireAlwaysDematerialized()) {
        replacement = jsgraph->FalseConstant();
      }
      if (replacement) {
        // TODO(tebbi) This is a workaround for uninhabited types. If we
        // replaced a value of uninhabited type with a constant, we would
        // widen the type of the node. This could produce inconsistent
        // types (which might confuse representation selection). We get
        // around this by refusing to constant-fold and escape-analyze
        // if the type is not inhabited.
        if (!NodeProperties::GetType(left)->IsNone() &&
            !NodeProperties::GetType(right)->IsNone()) {
          current->SetReplacement(replacement);
          break;
        }
      }
      current->RequestMaterialization(left);
      current->RequestMaterialization(right);
      break;
    }
    case IrOpcode::kCheckMaps: {
      CheckMapsParameters params = CheckMapsParametersOf(op);
      Node* checked = current->ValueInput(0);
      VirtualObject* vobject = current->GetVirtualObject(checked);
      Variable map_field;
      FieldState map_value;
      if (vobject && vobject->FieldAt(HeapObject::kMapOffset).To(&map_field) &&
          current->Get(map_field).To(&map_value)) {
        if (map_value.node) {
          Type* const map_type = NodeProperties::GetType(map_value.node);
          if (map_type->IsHeapConstant() &&
              params.maps().contains(
                  bit_cast<Handle<Map>>(map_type->AsHeapConstant()->Value()))) {
            current->MarkForDeletion();
            break;
          }
        } else {
          // If the variable has no value, we have not reached the fixed-point
          // yet.
          break;
        }
      }
      current->RequestMaterialization(checked);
      break;
    }
    case IrOpcode::kCompareMaps: {
      Node* object = current->ValueInput(0);
      VirtualObject* vobject = current->GetVirtualObject(object);
      Variable map_field;
      FieldState map_value;
      if (vobject && vobject->FieldAt(HeapObject::kMapOffset).To(&map_field) &&
          current->Get(map_field).To(&map_value)) {
        if (map_value.node) {
          current->SetReplacement(LowerCompareMapsWithoutLoad(
              map_value.node, CompareMapsParametersOf(op).maps(), jsgraph));
          break;
        } else {
          // If the variable has no value, we have not reached the fixed-point
          // yet.
          break;
        }
      }
      current->RequestMaterialization(object);
      break;
    }
    case IrOpcode::kCheckHeapObject: {
      Node* checked = current->ValueInput(0);
      switch (checked->opcode()) {
        case IrOpcode::kAllocate:
        case IrOpcode::kFinishRegion:
        case IrOpcode::kHeapConstant:
          current->SetReplacement(checked);
          break;
        default:
          current->RequestMaterialization(checked);
          break;
      }
      break;
    }
    case IrOpcode::kMapGuard: {
      Node* object = current->ValueInput(0);
      if (current->GetVirtualObject(object)) {
        current->MarkForDeletion();
      }
      break;
    }
    case IrOpcode::kStateValues:
    case IrOpcode::kFrameState:
      // These uses are always safe.
      break;
    case IrOpcode::kForceMaterialization: {
      Node* input = current->ValueInput(0);
      current->RequestMaterialization(input);
      current->SetReplacement(input);
      break;
    }
    default: {
      // For unknown nodes, treat all value inputs as escaping.
      current->RequestMaterializationAllInputs();
      break;
    }
  }
}

}  // namespace

void EscapeAnalysis::Reduce(Node* node, Reduction* reduction) {
  const Operator* op = node->op();
  TRACE("Reducing %s#%d\n", op->mnemonic(), node->id());

  EscapeAnalysisTracker::Scope current(this, tracker_, node, reduction);
  ReduceNode(op, &current, jsgraph());
}

EscapeAnalysis::EscapeAnalysis(JSGraph* jsgraph, Zone* zone)
    : EffectGraphReducer(
          jsgraph->graph(),
          [this](Node* node, Reduction* reduction) { Reduce(node, reduction); },
          zone),
      tracker_(new (zone) EscapeAnalysisTracker(jsgraph, this, zone)),
      jsgraph_(jsgraph) {}

Node* EscapeAnalysisResult::GetReplacementOf(Node* node) {
  return tracker_->GetReplacementOf(node);
}

Materialization EscapeAnalysisResult::MaterializationOf(VirtualObject* vobject,
                                                        Node* location) {
  return tracker_->materialized_.Get(location).Get(vobject);
}

std::vector<VirtualObject*> EscapeAnalysisResult::MaterializedOnEffectEdge(
    Node* node, int effect_input) {
  Node* predecessor = OriginalEffectInput(node, effect_input);
  std::vector<VirtualObject*> result;
  for (const std::tuple<VirtualObject*, Materialization, Materialization>& t :
       tracker_->materialized_.Get(predecessor)
           .Zip(tracker_->materialized_.Get(node))) {
    VirtualObject* vobject = std::get<0>(t);
    Materialization before = std::get<1>(t);
    Materialization after = std::get<2>(t);
    Node* location;
    if (before == Materialization::Dematerialized() &&
        after.IsMaterialized(&location)) {
      DCHECK_EQ(location, node);
      result.push_back(vobject);
    }
  }
  return result;
}

Node* EscapeAnalysisResult::OriginalEffectInput(Node* node, int effect_input) {
  auto it =
      tracker_->original_effect_input_.find(std::make_pair(node, effect_input));
  if (it != tracker_->original_effect_input_.end()) {
    return it->second;
  }
  return nullptr;
}

FieldState EscapeAnalysisResult::GetVirtualObjectField(VirtualObject* vobject,
                                                       int offset,
                                                       Node* effect) {
  return tracker_->variable_states_.Get(vobject->FieldAt(offset).FromJust(),
                                        effect);
}

VirtualObject* EscapeAnalysisResult::GetVirtualObject(Node* node) {
  return tracker_->virtual_objects_.Get(node);
}

template <class F>
static ZoneVector<decltype(std::declval<F>()())> tabulate(Zone* zone, int size,
                                                          F f) {
  using T = decltype(std::declval<F>()());
  ZoneVector<T> result(zone);
  result.reserve(size);
  for (int i = 0; i < size; ++i) {
    result.push_back(f());
  }
  return result;
}

VirtualObject::VirtualObject(VariableTracker* var_states, Node* allocation,
                             VirtualObject::Id id, int size)
    : allocation_(allocation),
      id_(id),
      fields_(tabulate(var_states->zone(), size / kPointerSize,
                       [&]() { return var_states->NewVariable(); })) {
  DCHECK_EQ(0, size % kPointerSize);
  DCHECK_EQ(IrOpcode::kAllocate, allocation->opcode());
  TRACE("Creating VirtualObject id:%d size:%d\n", id, size);
}

#undef TRACE

}  // namespace compiler
}  // namespace internal
}  // namespace v8
