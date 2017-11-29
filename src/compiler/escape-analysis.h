// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_ESCAPE_ANALYSIS_H_
#define V8_COMPILER_ESCAPE_ANALYSIS_H_

#include "src/base/functional.h"
#include "src/compiler/graph-reducer.h"
#include "src/compiler/js-graph.h"
#include "src/compiler/persistent-map.h"
#include "src/globals.h"
#include "src/objects/name.h"

namespace v8 {
namespace internal {
namespace compiler {

class CommonOperatorBuilder;
class VariableTracker;
class EscapeAnalysisTracker;

template <class T>
std::string AsString(const T& x) {
  std::stringstream stream;
  stream << x;
  return stream.str();
}

template <>
inline std::string AsString<Node*>(Node* const& node) {
  std::stringstream stream;
  stream << node->op()->mnemonic() << "#" << node->id();
  return stream.str();
}

template <class T>
class Sidetable {
 public:
  explicit Sidetable(Zone* zone) : map_(zone), default_value_() {}
  typename ZoneVector<T>::reference operator[](const Node* node) {
    NodeId id = node->id();
    if (id >= map_.size()) {
      map_.resize(id + 1);
    }
    return map_[id];
  }
  const T& operator[](const Node* node) const {
    NodeId id = node->id();
    if (id >= map_.size()) {
      return default_value_;
    }
    return map_[id];
  }

 private:
  ZoneVector<T> map_;
  T default_value_;
};

template <class T>
class SparseSidetable {
 public:
  explicit SparseSidetable(Zone* zone, T def_value = T())
      : def_value_(std::move(def_value)), map_(zone) {}
  void Set(const Node* node, T value) {
    auto iter = map_.find(node->id());
    if (iter != map_.end()) {
      iter->second = std::move(value);
    } else if (value != def_value_) {
      map_.insert(iter, std::make_pair(node->id(), std::move(value)));
    }
  }
  const T& Get(const Node* node) const {
    auto iter = map_.find(node->id());
    return iter != map_.end() ? iter->second : def_value_;
  }
  const T& Default() const { return def_value_; }

 private:
  T def_value_;
  ZoneUnorderedMap<NodeId, T> map_;
};

// {EffectGraphReducer} reduces up to a fixed point. It distinguishes changes to
// the effect output of a node from changes to the value output to reduce the
// number of revisitations.
class EffectGraphReducer {
 public:
  class Reduction {
   public:
    bool value_changed() const { return value_changed_; }
    void set_value_changed() { value_changed_ = true; }
    bool effect_changed() const { return effect_changed_; }
    void set_effect_changed() { effect_changed_ = true; }

   private:
    bool value_changed_ = false;
    bool effect_changed_ = false;
  };

  EffectGraphReducer(Graph* graph,
                     std::function<void(Node*, Reduction*)> reduce, Zone* zone);

  void ReduceGraph() { ReduceFrom(graph_->end()); }

  // Mark node for revisitation.
  void Revisit(Node* node);

  // Add a new root node to start reduction from. This is useful if the reducer
  // adds nodes that are not yet reachable, but should already be considered
  // part of the graph.
  template <typename... Args>
  Node* NewNode(Args&&... args) {
    Node* node = graph_->NewNode(std::forward<Args>(args)...);
    AddRoot(node);
    return node;
  }

  bool Complete() {
    return stack_.empty() && revisit_.empty() && revisit_phis_.empty();
  }

 private:
  void AddRoot(Node* node) {
    DCHECK_EQ(State::kUnvisited, state_.Get(node));
    state_.Set(node, State::kRevisit);
    revisit_.push(node);
  }

  struct NodeState {
    Node* node;
    int input_index;
  };
  void ReduceFrom(Node* node);
  bool HasReducedInputs(Node* node);
  enum class State : uint8_t { kUnvisited = 0, kRevisit, kOnStack, kVisited };
  const uint8_t kNumStates = static_cast<uint8_t>(State::kVisited) + 1;
  Graph* graph_;
  NodeMarker<State> state_;
  ZoneStack<Node*> revisit_;
  ZoneStack<Node*> revisit_phis_;
  ZoneStack<NodeState> stack_;
  std::function<void(Node*, Reduction*)> reduce_;
  Sidetable<bool> reduced_once_;
};

// A variable is an abstract storage location, which is lowered to SSA values
// and phi nodes by {VariableTracker}.
class Variable {
 public:
  Variable() : id_(kInvalid) {}
  bool operator==(Variable other) const { return id_ == other.id_; }
  bool operator!=(Variable other) const { return id_ != other.id_; }
  bool operator<(Variable other) const { return id_ < other.id_; }
  static Variable Invalid() { return Variable(kInvalid); }
  friend V8_INLINE size_t hash_value(Variable v) {
    return base::hash_value(v.id_);
  }
  friend std::ostream& operator<<(std::ostream& os, Variable var) {
    return os << var.id_;
  }

 private:
  typedef int Id;
  explicit Variable(Id id) : id_(id) {}
  Id id_;
  static const Id kInvalid = -1;

  friend class VariableTracker;
};

// A virtual object represents an allocation site and tracks the Variables
// associated with its fields as well as its global escape status.
class VirtualObject : public ZoneObject {
 public:
  typedef uint32_t Id;
  typedef ZoneVector<Variable>::const_iterator const_iterator;
  VirtualObject(VariableTracker* var_states, Node* allocation, Id id, int size);
  Maybe<Variable> FieldAt(int offset) const {
    if (offset % kPointerSize != 0) {
      // We do not support fields that are not word-aligned. Bail out by
      // treating the object as escaping. This can only happen for
      // {Name::kHashFieldOffset} on 64bit big endian architectures.
      DCHECK_EQ(Name::kHashFieldOffset, offset);
      return Nothing<Variable>();
    }
    if (offset >= size()) {
      // TODO(tebbi): Reading out-of-bounds can only happen in unreachable
      // code. In this case, we have to mark the object as escaping to avoid
      // dead nodes in the graph. This is a workaround that should be removed
      // once we can handle dead nodes everywhere.
      return Nothing<Variable>();
    }
    return Just(fields_.at(offset / kPointerSize));
  }
  Id id() const { return id_; }
  int size() const { return static_cast<int>(kPointerSize * fields_.size()); }
  const_iterator begin() const { return fields_.begin(); }
  const_iterator end() const { return fields_.end(); }
  Node* allocation() const { return allocation_; }

  enum class MaterializationRequirement {
    kNone,
    kAlwaysDematerialized,
    kPartiallyMaterialized
  };

  bool RequireAlwaysDematerialized() {
    if (requirement_ == MaterializationRequirement::kNone ||
        requirement_ == MaterializationRequirement::kAlwaysDematerialized) {
      requirement_ = MaterializationRequirement::kAlwaysDematerialized;
      return true;
    }
    return false;
  }

  bool RequirePartiallyMaterialized() {
    if (requirement_ == MaterializationRequirement::kNone ||
        requirement_ == MaterializationRequirement::kPartiallyMaterialized) {
      requirement_ = MaterializationRequirement::kPartiallyMaterialized;
      return true;
    }
    return false;
  }

 private:
  Node* const allocation_;
  Id const id_;
  ZoneVector<Variable> const fields_;
  MaterializationRequirement requirement_ = MaterializationRequirement::kNone;
};

struct FieldState {
  static FieldState Undetermined() { return FieldState(); }
  FieldState() : node(nullptr), machine_type(MachineType::None()) {}
  FieldState(Node* n, MachineType m) : node(n), machine_type(m) {}
  explicit operator bool() { return node != nullptr; }
  bool operator!=(const FieldState& other) const {
    return node != other.node || machine_type != other.machine_type;
  }
  Node* node;
  MachineType machine_type;
};

// Lattice of materialization state.
class Materialization {
 public:
  Materialization() : Materialization(State::kInaccessible, nullptr) {}
  static Materialization Inaccessible() {
    return Materialization(State::kInaccessible, nullptr);
  }
  static Materialization Undetermined() {
    return Materialization(State::kUndetermined, nullptr);
  }
  static Materialization Dematerialized() {
    return Materialization(State::kDematerialized, nullptr);
  }
  static Materialization Materialized(Node* location) {
    return Materialization(State::kMaterialized, location);
  }
  bool operator==(const Materialization& other) const {
    return state_ == other.state_ && location_ == other.location_;
  }
  bool operator!=(const Materialization& other) const {
    return !(*this == other);
  }
  bool IsMaterialized(Node** location = nullptr) const {
    if (state_ == State::kMaterialized) {
      if (location) *location = location_;
      return true;
    }
    return false;
  }
  friend size_t hash_value(const Materialization& m) {
    return base::hash_combine(m.state_, m.location_);
  }
  Materialization Merge(const Materialization& other, Node* at) const {
    if (state_ == kMaterialized && other.state_ == kMaterialized)
      return Materialized(at);
    if (*this == other) return *this;
    if (kDematerialized <= std::min(state_, other.state_) &&
        std::max(state_, other.state_) <= kMaterialized) {
      return Materialized(at);
    }
    if (state_ < other.state_) return other;
    if (state_ > other.state_) return *this;
    UNREACHABLE();
  }
  Materialization MergeBackedge(Materialization other, Node* at) const {
    if (state_ == State::kMaterialized || state_ == State::kInaccessible)
      return *this;
    if (other.state_ == State::kInaccessible)
      other = Materialization::Undetermined();
    return Merge(other, at);
  }
  friend std::ostream& operator<<(std::ostream& out, Materialization m) {
    switch (m.state_) {
      case State::kUndetermined:
        return out << "Undetermined";
      case State::kDematerialized:
        return out << "Dematerialized";
      case State::kInaccessible:
        return out << "Inaccessible";
      case State::kMaterialized:
        return out << "Materialized(" << m.location_->op()->mnemonic() << "#"
                   << m.location_->id() << ")";
    }
  }

 private:
  enum State { kUndetermined, kDematerialized, kMaterialized, kInaccessible };
  Materialization(State state, Node* location)
      : state_(state), location_(location) {}

  State state_;
  Node* location_;
};

class EscapeAnalysisResult {
 public:
  explicit EscapeAnalysisResult(EscapeAnalysisTracker* tracker)
      : tracker_(tracker) {}

  VirtualObject* GetVirtualObject(Node* node);
  FieldState GetVirtualObjectField(VirtualObject* vobject, int offset,
                                   Node* effect);
  Node* GetReplacementOf(Node* node);
  Materialization MaterializationOf(VirtualObject* vobject, Node* location);
  std::vector<VirtualObject*> MaterializedOnEffectEdge(Node* effect_node,
                                                       int effect_input);
  Node* OriginalEffectInput(Node* node, int effect_input);

 private:
  const EscapeAnalysisTracker* tracker_;
};

class V8_EXPORT_PRIVATE EscapeAnalysis final
    : public NON_EXPORTED_BASE(EffectGraphReducer) {
 public:
  EscapeAnalysis(JSGraph* jsgraph, Zone* zone);

  EscapeAnalysisResult analysis_result() {
    DCHECK(Complete());
    return EscapeAnalysisResult(tracker_);
  }

 private:
  void Reduce(Node* node, Reduction* reduction);
  JSGraph* jsgraph() { return jsgraph_; }
  EscapeAnalysisTracker* tracker_;
  JSGraph* jsgraph_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_ESCAPE_ANALYSIS_H_
