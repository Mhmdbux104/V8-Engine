// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_REVECTORIZER_H_
#define V8_COMPILER_REVECTORIZER_H_

#include <vector>

#include "src/base/small-vector.h"
#include "src/compiler/graph.h"
#include "src/compiler/machine-graph.h"
#include "src/compiler/machine-operator.h"
#include "src/compiler/node-marker.h"
#include "src/compiler/node-properties.h"
#include "src/compiler/node.h"
#include "src/compiler/schedule.h"
#include "src/compiler/simd256-operator.h"
#include "src/zone/zone-containers.h"

namespace v8 {
namespace internal {
namespace compiler {

struct V8_EXPORT_PRIVATE StoreOffsetComparer {
  bool operator()(const Node* lhs, const Node* rhs) const;
};

using StoreNodeSet = ZoneSet<Node*, StoreOffsetComparer>;

class SLPTree;

class SLPScheduler {
 public:
  explicit SLPScheduler(SLPTree* slp);

  using NodeSet = std::unordered_set<Node*>;
  bool IsScheduleabelLeaves(Node* node_a, Node* node_b, NodeSet& reachable_a,
                            NodeSet& reachable_b);
  bool NoExternalIndirectDependency(Node* node_a, Node* node_b);
  void GetIntersection(Node* node, NodeSet& reachable_set,
                       bool skip_effect_input = false);

  bool SameBasicBlock(Node* node_a, Node* node_b);

 private:
  SLPTree* slp_;
};

class SLPTree : public NON_EXPORTED_BASE(ZoneObject) {
 public:
  struct PackNode;

  explicit SLPTree(Zone* zone, MachineGraph* mcgraph, Graph* graph)
      : zone_(zone), mcgraph_(mcgraph), graph_(graph), root_(nullptr) {
    scheduler_ = new SLPScheduler(this);
  }

  PackNode* BuildTree(const std::vector<Node*>& Roots);

  bool EstimateTreeCost();

  void SetEffectInput(PackNode* E, int index, Node*& nput);
  void SetMemoryOpInputs(base::SmallVector<Node*, 2>& inputs, PackNode* E,
                         int index);
  Node* VectorizeTree(PackNode* E);
  void UpdateShuffleDeps();

  void DeleteTree();

  enum { RecursionMaxDepth = 1000, SLPCostThreshold = 2000, LoopFactor = 2 };

  void DumpPackNodes();
  void DumpTreeRec(PackNode* root, std::set<PackNode*>& visited);

  using NodeSet = std::unordered_set<Node*>;

 public:
  // Main data required for vectorization of nodes.
  struct NodesState {
    Node* MainNode_ = nullptr;
    IrOpcode::Value MainOp_ = IrOpcode::kLast;

    IrOpcode::Value GetOpcode() const { return MainOp_; }
    Node* GetMainNode() { return MainNode_; }

    NodesState() = delete;
    NodesState(Node* MainNode, IrOpcode::Value MainOp)
        : MainNode_(MainNode), MainOp_(MainOp) {}
  };

  struct PackNode {
    std::vector<Node*> Nodes;
    Node* RevectorizedNode = nullptr;
    std::vector<PackNode*> Operands;
    int branch_freq_ = 1;

    bool IsSame(const std::vector<Node*>& node_group) const {
      if (node_group.size() == Nodes.size()) {
        return std::equal(node_group.begin(), node_group.end(), Nodes.begin());
      }
      return false;
    }

    // returns the OpIdx operand of this PackNode.
    PackNode* GetOperand(unsigned OpIdx) {
      assert(OpIdx < Operands.size() && "Off bounds");
      return Operands[OpIdx];
    }

    // returns the number of operands.
    std::vector<PackNode*>::size_type GetNumOperands() const {
      return Operands.size();
    }

    void SetOperand(unsigned OpIdx, PackNode* Op) {
      if (Operands.size() < OpIdx + 1) Operands.resize(OpIdx + 1);
      Operands[OpIdx] = Op;
    }

    int GetBranchFreq() const { return branch_freq_; }
    void SetBranchFreq(int freq) { branch_freq_ = freq; }
  };

 private:
  friend class SLPScheduler;

  // This is the recursive part of buildTree.
  PackNode* BuildTreeRec(const std::vector<Node*>& node_group, unsigned Depth,
                         NodeSet& a, NodeSet& b);
  PackNode* NewPackNode(const std::vector<Node*> node_group,
                        const NodesState& S);
  PackNode* GetPackNode(Node* V);

  Graph* graph() const { return graph_; }
  MachineGraph* mcgraph() const { return mcgraph_; }

  Zone* zone_;
  // Maps a specific scalar to its tree entry.
  std::unordered_map<Node*, PackNode*> NodeToPackNode;
  MachineGraph* mcgraph_;
  Graph* graph_;
  PackNode* root_;
  std::unordered_map<Node*, std::unordered_set<Node*>> reachable_;
  SLPScheduler* scheduler_;
};

class V8_EXPORT_PRIVATE Revectorizer final
    : public NON_EXPORTED_BASE(ZoneObject) {
 public:
  Revectorizer(Zone* zone, Graph* graph, MachineGraph* mcgraph)
      : zone_(zone),
        graph_(graph),
        mcgraph_(mcgraph),
        Addr2Stores_(zone),
        Block2Stores_(zone),
        has_avx_(false),
        has_avx2_(false) {
    DetectCPUFeatures();
    R = zone_->New<SLPTree>(zone_, mcgraph_, graph);
  }

  void DetectCPUFeatures();
  void TryRevectorize(const char* name);

 private:
  void GroupStores();

  bool CollectSeedInstructions(const ZoneVector<Node*>& it);

  bool vectorizeStoreChains();
  bool vectorizeStoreChain(const std::vector<Node*>& Stores);

  void PrintStores();
  Zone* zone() const { return zone_; }

  Zone* const zone_;
  Graph* const graph_;
  MachineGraph* const mcgraph_;
  ZoneMap<Node*, StoreNodeSet> Addr2Stores_;  // addr->Store
  ZoneMap<Node*, ZoneVector<Node*>> Block2Stores_;
  SLPTree* R;

  bool has_avx_;
  bool has_avx2_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_REVECTORIZER_H_
