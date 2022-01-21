// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/revectorizer.h"

#include "src/base/cpu.h"
#include "src/base/logging.h"
#include "src/compiler/all-nodes.h"
#include "src/compiler/machine-operator.h"
#include "src/compiler/verifier.h"

namespace v8 {
namespace internal {
namespace compiler {

#ifdef DEBUG

#define TRACE(...)         \
  do {                     \
    if (1) {               \
      PrintF("SLP: ");     \
      PrintF(__VA_ARGS__); \
    }                      \
  } while (false)

#else

#define TRACE(...)

#endif
///////////// static method

static bool IsLoad(Node* node) {
  if (node->opcode() == IrOpcode::kProtectedLoad ||
      node->opcode() == IrOpcode::kLoad ||
      node->opcode() == IrOpcode::kLoadTransform) {
    return true;
  }
  return false;
}

static int64_t GetConstantValue(Node* node) {
  int64_t value = -1;
  if (node->opcode() == IrOpcode::kInt64Constant) {
    value = OpParameter<int64_t>(node->op());
  }
  return value;
}

static int64_t GetMemoryOffsetValue(const Node* node) {
  DCHECK(node->opcode() == IrOpcode::kProtectedLoad ||
         node->opcode() == IrOpcode::kStore ||
         node->opcode() == IrOpcode::kProtectedStore);

  Node* offset = node->InputAt(0);
  if (offset->opcode() == IrOpcode::kLoadFromObject ||
      offset->opcode() == IrOpcode::kLoad) {
    return 0;
  }

  int64_t offval = -1;
  if (offset->opcode() == IrOpcode::kInt64Add) {
    if (NodeProperties::IsConstant(offset->InputAt(0))) {
      offval = GetConstantValue(offset->InputAt(0));
    } else if (NodeProperties::IsConstant(offset->InputAt(1))) {
      offval = GetConstantValue(offset->InputAt(1));
    }
  }
  return offval;
}

static Node* GetNodeAddr(Node* node) {
  Node* addr = node->InputAt(1);
  if (addr->opcode() == IrOpcode::kChangeUint32ToUint64) {
    addr = addr->InputAt(0);
  }

  return addr;
}

static int GetNodeNumOperands(Node* node) {
  return node->op()->ValueInputCount();
}

static bool IsContinuousAccess(const std::vector<Node*>& node_group) {
  DCHECK_GT(node_group.size(), 0);
  int64_t offpre = GetMemoryOffsetValue(node_group[0]);
  for (size_t i = 1; i < node_group.size(); ++i) {
    int64_t offcurr = GetMemoryOffsetValue(node_group[i]);
    int64_t diff = offcurr - offpre;
    if (diff != 16) {
      TRACE("non-continuous store!!!");
      return false;
    }
    offpre = offcurr;
  }
  return true;
}

// returns True if all of the values in node_group are constants.
static bool AllConstant(const std::vector<Node*>& node_group) {
  for (Node* node : node_group)
    if (!NodeProperties::IsConstant(node)) return false;
  return true;
}

static bool AllSameAddr(const std::vector<Node*>& nodes) {
  Node* addr = GetNodeAddr(nodes[0]);
  for (size_t i = 1, e = nodes.size(); i < e; i++) {
    if (GetNodeAddr(nodes[i]) != addr) {
      TRACE("diff #%d,#%d\n", addr->id(), GetNodeAddr(nodes[i])->id());
      return false;
    }
  }

  return true;
}

// returns True if all of the values in node_group are identical.
static bool IsSplat(const std::vector<Node*>& node_group) {
  for (std::vector<Node*>::size_type i = 1, e = node_group.size(); i < e; ++i)
    if (node_group[i] != node_group[0]) return false;
  return true;
}

// returns true if all of the values in node_group have the same type or false
// otherwise.
static bool AllSameType(const std::vector<Node*>& node_group) {
  IrOpcode::Value op = node_group[0]->opcode();
  for (std::vector<Node*>::size_type i = 1, e = node_group.size(); i < e; i++)
    if (node_group[i]->opcode() != op) return false;

  return true;
}

// For Load/Store only??
static bool SameControl(const std::vector<Node*>& node_group) {
  assert(node_group.size() == 2);
  Node* left = node_group[0];
  Node* right = node_group[1];
  // Assert();
  // Skip if no control
  if (!left->op()->ControlInputCount()) return true;
  if ((left->op()->ControlInputCount() != 1) ||
      (right->op()->ControlInputCount() != 1)) {
    return false;
  }

  if (NodeProperties::GetControlInput(left, 0) !=
      NodeProperties::GetControlInput(right, 0)) {
    return false;
  }

  return true;
}

// sort by offset
bool StoreOffsetComparer::operator()(const Node* lhs, const Node* rhs) const {
  return GetMemoryOffsetValue(lhs) < GetMemoryOffsetValue(rhs);
}

//////////////////////////////////

static SLPTree::NodesState GetNodesState(const std::vector<Node*>& node_group,
                                         unsigned BaseIndex = 0) {
  IrOpcode::Value op = IrOpcode::kLast;

  if (!AllSameType(node_group))
    return SLPTree::NodesState(node_group[BaseIndex], op);

  for (Node* node : node_group) {
    if (node->opcode() == IrOpcode::kStore ||
        node->opcode() == IrOpcode::kProtectedStore ||
        node->opcode() == IrOpcode::kLoad ||
        node->opcode() == IrOpcode::kProtectedLoad ||
        node->opcode() == IrOpcode::kPhi ||
        node->opcode() == IrOpcode::kLoopExitValue) {
      // TODO(JiePan): Need verify machine representation.
      continue;
    }

    if (!NodeProperties::IsSimd(node) &&
        node->opcode() != IrOpcode::kExtractF128) {
      TRACE("non simd type #%d:%s!!!\n", node->id(), node->op()->mnemonic());
      return SLPTree::NodesState(node_group[BaseIndex], op);
    }
  }

  op = node_group[BaseIndex]->opcode();
  return SLPTree::NodesState(node_group[BaseIndex], op);
}

// Create a new PackNode.
SLPTree::PackNode* SLPTree::NewPackNode(const std::vector<Node*> node_group,
                                        const NodesState& S) {
  TRACE("PackNode (#%d:%s, #%d)\n", node_group[0]->id(),
        node_group[0]->op()->mnemonic(), node_group[1]->id());
  PackNode* Last = new PackNode();
  Last->Nodes.insert(Last->Nodes.begin(), node_group.begin(), node_group.end());
  for (Node* V : node_group) {
    // assert(!GetPackNode(V) && "Scalar already in tree!");

    if (GetPackNode(V) && (V->opcode() != IrOpcode::kProtectedLoad &&
                           V->opcode() != IrOpcode::kLoadTransform &&
                           V->opcode() != IrOpcode::kExtractF128)) {
      TRACE("WARN Scalar already in tree, #%d:%s\n", V->id(),
            V->op()->mnemonic());
    }
    NodeToPackNode[V] = Last;
  }
  return Last;
}

SLPTree::PackNode* SLPTree::GetPackNode(Node* V) {
  auto I = NodeToPackNode.find(V);
  if (I != NodeToPackNode.end()) {
    return I->second;
  }
  return nullptr;
}

SLPTree::PackNode* SLPTree::BuildTree(const std::vector<Node*>& Roots) {
  TRACE("enter %s\n", __func__);

  DeleteTree();
  if (!AllSameType(Roots)) return nullptr;

  NodeSet a, b;
  root_ = BuildTreeRec(Roots, 0, a, b);
  return root_;
}

SLPTree::PackNode* SLPTree::BuildTreeRec(const std::vector<Node*>& node_group,
                                         unsigned Depth, NodeSet& reach_a,
                                         NodeSet& reach_b) {
  TRACE("enter %s\n", __func__);
  assert((AllConstant(node_group) || AllSameType(node_group)) &&
         "Invalid types!");

  NodesState S = GetNodesState(node_group);
  IrOpcode::Value opcode = S.GetOpcode();
  if (opcode == IrOpcode::kLast) {
    TRACE("can't get opcode");
    return nullptr;  // Todo avoid missing dep check for leaves
  }

  Node* node_group0 = S.GetMainNode();

  // Check if this is a duplicate of another entry.
  if (PackNode* p = GetPackNode(node_group0)) {
    TRACE("Checking bundle: #%d,%s\n", S.GetMainNode()->id(),
          S.GetMainNode()->op()->mnemonic());
    if (!p->IsSame(node_group)) {
      // TODO(JiePan): Gathering due to partial overlap
      TRACE("Revisit node with unmatched tree entry!\n");
      return nullptr;
    }

    // We reach a common node, try to recollect intersections since tree grows.
    scheduler_->GetIntersection(node_group[0], reach_a);
    scheduler_->GetIntersection(node_group[1], reach_b);
    TRACE("Perfect diamond merge at #%d,%s\n", S.GetMainNode()->id(),
          S.GetMainNode()->op()->mnemonic());
    return p;
  }

  // If all of the operands are identical or constant we have a simple solution.
  if (AllConstant(node_group) || !SameControl(node_group)) {
    TRACE("Failed due to C,S,B,O. \n");
    TRACE("Checking bundle: #%d(%s, %d)\n", node_group[0]->id(),
          node_group[0]->op()->mnemonic(), node_group[1]->id());
    return nullptr;
  }

  if (node_group0->opcode() == IrOpcode::kExtractF128) {
    TRACE("Extract leaf node\n");
    // For 256 only, check whether they are from the same source
    if (node_group[0]->InputAt(0) == node_group[1]->InputAt(0) &&
        ((node_group[0] == node_group[1] &&
          node_group[0]->InputAt(0)->opcode() == IrOpcode::kLoadTransform) ||
         OpParameter<int32_t>(node_group[0]->op()) + 1 ==
             OpParameter<int32_t>(node_group[1]->op()))) {
      TRACE("added a vector of Extract.\n");
      PackNode* TE = NewPackNode(node_group, S);
      // The input of extract nodes is already vectorized, no need to grow
      // anymore
      scheduler_->GetIntersection(node_group0->InputAt(0), reach_a);
      reach_b.insert(reach_a.begin(), reach_a.end());
      return TE;
    }
    return nullptr;
  }

  // Go post-order dependence check
  if (node_group.size() != 2) {
    TRACE("Cannot vectorize nodes\n");
    return nullptr;
  }

  if (node_group0->opcode() == IrOpcode::kProtectedLoad ||
      node_group0->opcode() == IrOpcode::kLoadTransform) {
    TRACE("load leaf node!!!\n");
    if (!AllSameAddr(node_group)) {
      TRACE("different load addr!!!\n");
      return nullptr;
    }
    // sort loads by offset
    if (node_group0->opcode() == IrOpcode::kProtectedLoad) {
      std::vector<Node*> Sortednode_group(node_group.size());
      partial_sort_copy(begin(node_group), end(node_group),
                        begin(Sortednode_group), end(Sortednode_group),
                        StoreOffsetComparer());
      if (!IsContinuousAccess(Sortednode_group)) {
        TRACE("non-continuous load!!!\n");
        return nullptr;
      }
    }

    if (node_group0->opcode() == IrOpcode::kLoadTransform) {
      if (!IsSplat(node_group)) {
        TRACE("LoadTransform failed due to IsSplat\n");
        return nullptr;
      }
      LoadTransformParameters params =
          LoadTransformParametersOf(node_group0->op());
      /*TODO
      case LoadTransformation::kS128Load8Splat:
      case LoadTransformation::kS128Load16Splat:
      case LoadTransformation::kS128Load8x8S:
      case LoadTransformation::kS128Load8x8U:
      case LoadTransformation::kS128Load16x4S:
      case LoadTransformation::kS128Load16x4U:
      case LoadTransformation::kS128Load32Zero:
      case LoadTransformation::kS128Load64Splat:
      case LoadTransformation::kS128Load32x2S:
      case LoadTransformation::kS128Load32x2U:
      case LoadTransformation::kS128Load64Zero:*/
      if (params.transformation != LoadTransformation::kS128Load32Splat) {
        TRACE("LoadTransform failed due to unsupported type\n");
        return nullptr;
      }
    }

    if (!scheduler_->IsScheduleabelLeaves(node_group[0], node_group[1], reach_a,
                                          reach_b)) {
      TRACE("Cannot vectorize leaves\n");
      return nullptr;
    }
    PackNode* p = NewPackNode(node_group, S);
    if (NodeProperties::GetControlInput(node_group[0], 0)->opcode() ==
        IrOpcode::kLoop)
      p->SetBranchFreq(LoopFactor);
    return p;
  }

  if (Depth == RecursionMaxDepth) {
    TRACE("Failed due to max recursion depth\n");
    return nullptr;
  }

  // Check that none of the instructions in the bundle are already in the tree.
  for (Node* node : node_group) {
    if (GetPackNode(node)) {
      TRACE("The node #%d,%s is already in tree.\n", node->id(),
            node->op()->mnemonic());
      return nullptr;
    }
  }

  IrOpcode::Value op = S.GetOpcode();
  switch (op) {
    case IrOpcode::kPhi: {
      MachineRepresentation rep = PhiRepresentationOf(S.GetMainNode()->op());
      if (rep != MachineRepresentation::kSimd128) {
        return nullptr;
      }
      int value_in_count = S.GetMainNode()->op()->ValueInputCount();
      // TODO(JiePan): value inputs can be more than 2
      if (value_in_count != 2) {
        TRACE(" Phi value_input != 2\n");
        return nullptr;
      }

      PackNode* TE = NewPackNode(node_group, S);
      TRACE("added a vector of PHI Nodes.\n");
      // Keeps the reordered operands to avoid code duplication.

      int max_branch_freq = 0;
      int total_branch_freq = 0;
      for (int I = 0; I < value_in_count; ++I) {
        NodeSet reach_a_tmp, reach_b_tmp;
        std::vector<Node*> Operands;
        // Prepare the operand vector.
        for (Node* V : node_group) {
          Operands.push_back(NodeProperties::GetValueInput(V, I));
        }

        // We reuse reach set for all child nodes. This is more restrict as it
        // counts dependence from child1 to child2 which may not be real
        // dependence. However such case may be uncommon and we can save time
        // for merging the reach sets.
        // The other ops have the same consideration.
        PackNode* child =
            BuildTreeRec(Operands, Depth + 1, reach_a_tmp, reach_b_tmp);
        if (child)
          TE->SetOperand(I, child);
        else
          return nullptr;

        if (reach_a_tmp.find(node_group[1]) != reach_a_tmp.end() ||
            reach_b_tmp.find(node_group[0]) != reach_b_tmp.end()) {
          TRACE("The nodes #%d,%s and it's pair has dependence.\n",
                node_group[0]->id(), node_group[0]->op()->mnemonic());
          return nullptr;
        }
        reach_a.insert(reach_a_tmp.begin(), reach_a_tmp.end());
        reach_b.insert(reach_b_tmp.begin(), reach_b_tmp.end());

        int freq = child->GetBranchFreq();
        if (max_branch_freq < freq) max_branch_freq = freq;
        total_branch_freq += freq;
      }

      if (NodeProperties::GetControlInput(node_group[0], 0)->opcode() ==
          IrOpcode::kLoop)
        TE->SetBranchFreq(max_branch_freq * LoopFactor);
      else
        TE->SetBranchFreq(total_branch_freq);
      return TE;
    }
    case IrOpcode::kLoopExitValue: {
      PackNode* TE = NewPackNode(node_group, S);
      MachineRepresentation rep =
          LoopExitValueRepresentationOf(S.GetMainNode()->op());
      if (rep != MachineRepresentation::kSimd128) {
        return nullptr;
      }
      std::vector<Node*> Left;
      for (Node* node : node_group) {
        Node* LHS = NodeProperties::GetValueInput(node, 0);
        Left.push_back(LHS);
      }

      PackNode* lchild = BuildTreeRec(Left, Depth + 1, reach_a, reach_b);
      if (lchild)
        TE->SetOperand(0, lchild);
      else
        return nullptr;
      if (reach_a.find(node_group[1]) != reach_a.end() ||
          reach_b.find(node_group[0]) != reach_b.end()) {
        TRACE("The nodes #%d,%s and it's pair has dependence.\n",
              node_group[0]->id(), node_group[0]->op()->mnemonic());
        return nullptr;
      }

      TE->SetBranchFreq(lchild->GetBranchFreq() > LoopFactor
                            ? lchild->GetBranchFreq() / LoopFactor
                            : 1);
      return TE;
    }
    case IrOpcode::kF32x4Le:
    case IrOpcode::kF32x4Lt: {
      TRACE("added a vector of compares.\n");
      PackNode* TE = NewPackNode(node_group, S);

      std::vector<Node*> Left, Right;
      for (Node* node : node_group) {
        Node* LHS = NodeProperties::GetValueInput(node, 0);
        Node* RHS = NodeProperties::GetValueInput(node, 1);
        Left.push_back(LHS);
        Right.push_back(RHS);
      }

      NodeSet reach_a_tmp, reach_b_tmp;
      PackNode* lchild =
          BuildTreeRec(Left, Depth + 1, reach_a_tmp, reach_b_tmp);
      if (lchild)
        TE->SetOperand(0, lchild);
      else
        return nullptr;
      if (reach_a_tmp.find(node_group[1]) != reach_a_tmp.end() ||
          reach_b_tmp.find(node_group[0]) != reach_b_tmp.end()) {
        TRACE("The nodes #%d,%s and it's pair has dependence.\n",
              node_group[0]->id(), node_group[0]->op()->mnemonic());
        return nullptr;
      }
      reach_a.insert(reach_a_tmp.begin(), reach_a_tmp.end());
      reach_b.insert(reach_b_tmp.begin(), reach_b_tmp.end());
      reach_a_tmp.clear();
      reach_b_tmp.clear();

      PackNode* rchild =
          BuildTreeRec(Right, Depth + 1, reach_a_tmp, reach_b_tmp);
      if (rchild)
        TE->SetOperand(1, rchild);
      else
        return nullptr;
      if (reach_a_tmp.find(node_group[1]) != reach_a_tmp.end() ||
          reach_b_tmp.find(node_group[0]) != reach_b_tmp.end()) {
        TRACE("The nodes #%d,%s and it's pair has dependence.\n",
              node_group[0]->id(), node_group[0]->op()->mnemonic());
        return nullptr;
      }
      reach_a.insert(reach_a_tmp.begin(), reach_a_tmp.end());
      reach_b.insert(reach_b_tmp.begin(), reach_b_tmp.end());

      if (lchild->GetBranchFreq() < rchild->GetBranchFreq())
        TE->SetBranchFreq(rchild->GetBranchFreq());
      else
        TE->SetBranchFreq(lchild->GetBranchFreq());
      return TE;
    }

    case IrOpcode::kS128Select:
    case IrOpcode::kF32x4Add:
    case IrOpcode::kF32x4Mul:
    case IrOpcode::kF32x4Pmax:
    case IrOpcode::kF32x4Pmin: {
      TRACE("added a vector of un/bin op.\n");
      PackNode* TE = NewPackNode(node_group, S);
      int max_branch_freq = 0;

      for (int i = 0, e = GetNodeNumOperands(node_group0); i < e; ++i) {
        NodeSet reach_a_tmp, reach_b_tmp;
        std::vector<Node*> Operands;
        // Prepare the operand vector.
        Operands.push_back(NodeProperties::GetValueInput(node_group[0], i));
        for (size_t j = 1; j < node_group.size(); j++) {
          Node* node = node_group[j];
          if (S.GetMainNode()->op()->HasProperty(Operator::kCommutative) &&
              NodeProperties::GetValueInput(node_group[j], 0)->opcode() !=
                  NodeProperties::GetValueInput(node_group[0], 0)->opcode()) {
            Operands.push_back(NodeProperties::GetValueInput(node, 1 - i));
            TRACE("swap the order of operands, #%d\n", node->id());
          } else {
            Operands.push_back(NodeProperties::GetValueInput(node, i));
          }
        }

        PackNode* child =
            BuildTreeRec(Operands, Depth + 1, reach_a_tmp, reach_b_tmp);
        if (child)
          TE->SetOperand(i, child);
        else
          return nullptr;

        if (reach_a_tmp.find(node_group[1]) != reach_a_tmp.end() ||
            reach_b_tmp.find(node_group[0]) != reach_b_tmp.end()) {
          TRACE("The nodes #%d,%s and it's pair has dependence.\n",
                node_group[0]->id(), node_group[0]->op()->mnemonic());
          return nullptr;
        }
        reach_a.insert(reach_a_tmp.begin(), reach_a_tmp.end());
        reach_b.insert(reach_b_tmp.begin(), reach_b_tmp.end());

        int freq = child->GetBranchFreq();
        if (max_branch_freq < freq) max_branch_freq = freq;
      }

      TE->SetBranchFreq(max_branch_freq);
      return TE;
    }

    case IrOpcode::kStore:
    case IrOpcode::kProtectedStore:
      // TODO(JiePan): UnalignedStore,
      {
        if (!AllSameAddr(node_group)) {
          TRACE("different store addr!!!\n");
          return nullptr;
        }

        TRACE("added a vector of stores.\n");
        PackNode* TE = NewPackNode(node_group, S);

        std::vector<Node*> Operands;
        for (Node* node : node_group) {
          Operands.push_back(NodeProperties::GetValueInput(node, 2));
        }

        PackNode* child = BuildTreeRec(Operands, Depth + 1, reach_a, reach_b);
        if (child)
          TE->SetOperand(2, child);  // TODO(JiePan): 2 or 0
        else
          return nullptr;

        if (reach_a.find(node_group[1]) != reach_a.end() ||
            reach_b.find(node_group[0]) != reach_b.end() ||
            !scheduler_->NoExternalIndirectDependency(node_group[0],
                                                      node_group[1])) {
          TRACE("The nodes #%d,%s and it's pair has dependence.\n",
                node_group[0]->id(), node_group[0]->op()->mnemonic());
          return nullptr;
        }

        TE->SetBranchFreq(child->GetBranchFreq());
        return TE;
      }
    default:
      TRACE("default branch #%d:%s\n", S.GetMainNode()->id(),
            S.GetMainNode()->op()->mnemonic());
      break;
  }
  return nullptr;
}

bool SLPTree::EstimateTreeCost() { UNIMPLEMENTED(); }

void SLPTree::SetEffectInput(PackNode* E, int index, Node*& input) {
  UNIMPLEMENTED();
}

void SLPTree::SetMemoryOpInputs(base::SmallVector<Node*, 2>& inputs,
                                PackNode* E, int effect_index) {
  UNIMPLEMENTED();
}

Node* SLPTree::VectorizeTree(PackNode* E) { UNIMPLEMENTED(); }

void SLPTree::DeleteTree() { NodeToPackNode.clear(); }

void SLPTree::DumpPackNodes() {
  std::unordered_set<PackNode const*> visited;

  for (auto& p : NodeToPackNode) {
    PackNode const* E = p.second;
    if (!E || visited.find(E) != visited.end()) continue;
    if (E->RevectorizedNode != nullptr) {
      TRACE("0x%p #%d:%s(%d %d, %s)\n", E, E->RevectorizedNode->id(),
            E->RevectorizedNode->op()->mnemonic(), E->Nodes[0]->id(),
            E->Nodes[1]->id(), E->Nodes[0]->op()->mnemonic());
    } else {
      TRACE("0x%p null(%d %d, %s)\n", E, E->Nodes[0]->id(), E->Nodes[1]->id(),
            E->Nodes[0]->op()->mnemonic());
    }
    visited.insert(E);
  }
}

//////////////////////////////////////////////////////
SLPScheduler::SLPScheduler(SLPTree* slp) {
  slp_ = slp;
  ComputeDominatorsDepth();
}

void SLPScheduler::ComputeDominatorsDepth() {
  Node* start = slp_->graph()->start();
  SetDominatorDepth(start, 0);

  // Do BFS from the start node and compute the depth of
  // each control node (dominators).
  std::queue<Node*> queue({start});
  while (!queue.empty()) {
    Node* node = queue.front();
    int depth = GetDominatorDepth(node);
    queue.pop();
    for (Edge const edge : node->use_edges()) {
      if (!NodeProperties::IsControlEdge(edge)) continue;
      Node* use = edge.from();
      if (dominator_depth_.find(use) == dominator_depth_.end() &&
          use->opcode() != IrOpcode::kEnd) {
        SetDominatorDepth(use, depth + 1);
        queue.push(use);
      }
    }
  }
}

Node* SLPScheduler::GetImmediateDominator(Node* node) {
  DCHECK(!NodeProperties::IsControl(node));

  auto it = immediate_dominator_.find(node);
  if (it != immediate_dominator_.end()) return it->second;

  Node* idom = nullptr;
  // For phi node, the immediate dominator is its control node.
  if (NodeProperties::IsPhi(node)) {
    idom = NodeProperties::GetControlInput(node);
  } else {
    // For non-phi node, the immediate dominator is the immediate dominator
    // of its input with maximal depth.
    int maximal_depth = -1;
    if (node->InputCount() == 0) {
      idom = slp_->graph()->start();
    }
    for (int i = 0; i < node->InputCount(); ++i) {
      Node* input = node->InputAt(i);
      Node* dominator = nullptr;
      if (NodeProperties::IsControl(input)) {
        dominator = input;
      } else {
        dominator = GetImmediateDominator(input);
      }
      int depth = GetDominatorDepth(dominator);
      if (depth > maximal_depth) {
        idom = dominator;
      }
    }
  }

  DCHECK(idom != nullptr);
  SetImmediateDominator(node, idom);
  return idom;
}

bool SLPScheduler::SameBasicBlock(Node* node_a, Node* node_b) {
  if (NodeProperties::IsControl(node_a)) {
    return node_a == node_b;
  } else {
    return GetImmediateDominator(node_a) == GetImmediateDominator(node_b);
  }
}

bool SLPScheduler::InLoadEffectChain(Node* node_a, Node*& successor,
                                                Node* node_b) {
  DCHECK(IsLoad(node_a) && IsLoad(node_b));

  Node* parent_a = NodeProperties::GetEffectInput(node_a);
  // directly connected by effect edge is not considered as a chain.
  if (parent_a == node_b) {
    return false;
  }

  Node* current = parent_a;
  while (current != node_b) {
    if (!IsLoad(current)) return false;
    if (!SameBasicBlock(node_a, current)) return false;
    successor = current;
    current = NodeProperties::GetEffectInput(current);
  }

  return true;
}

void ReorderLoad(Node* node_a, Node* successor_b, Node* node_b) {
  Node* parent_a = NodeProperties::GetEffectInput(node_a);
  Node* parent_b = NodeProperties::GetEffectInput(node_b);

  NodeProperties::ReplaceEffectInput(node_a, node_b);
  NodeProperties::ReplaceEffectInput(node_b, parent_a);
  NodeProperties::ReplaceEffectInput(successor_b, parent_b);
}

bool SLPScheduler::TryReorderLoad(Node* node_a, Node* node_b) {
  DCHECK(IsLoad(node_a) && IsLoad(node_b));
  DCHECK(SameBasicBlock(node_a, node_b));

  Node* successor;
  if (InLoadEffectChain(node_a, successor, node_b)) {
    ReorderLoad(node_a, successor, node_b);
    return true;
  } else if (InLoadEffectChain(node_b, successor, node_a)) {
    ReorderLoad(node_b, successor, node_a);
    return true;
  }

  return false;
}

void SLPScheduler::GetIntersection(Node* node, NodeSet& reachable_set,
                                   bool skip_effect_input) {
  Node* effect = nullptr;
  if (node->op()->EffectInputCount())
    effect = NodeProperties::GetEffectInput(node);

  // initialize the {queue} with the direct inputs of node, and record
  // all visited nodes in the set {visited}
  int index = NodeProperties::FirstControlIndex(node);
  std::deque<Node*> queue;
  std::unordered_set<Node*> visited;
  for (int i = 0; i < index; ++i) {
    Node* input = node->InputAt(i);
    queue.push_back(input);
    visited.insert(input);
  }

  while (!queue.empty()) {
    Node* visit = queue.front();
    queue.pop_front();

    if (visit->op()->ControlInputCount() == 0 || SameBasicBlock(node, visit)) {
      if ((!skip_effect_input || visit != effect) && slp_->GetPackNode(visit))
        reachable_set.insert(visit);
      for (int i = 0; i < NodeProperties::FirstControlIndex(visit); ++i) {
        Node* input = visit->InputAt(i);
        if (visited.find(input) == visited.end()) {
          queue.push_back(input);
          visited.insert(input);
        }
      }
    }

    visited.insert(visit);
  }
}

bool SLPScheduler::IsScheduleabelLeaves(Node* node_a, Node* node_b,
                                        NodeSet& reachable_a,
                                        NodeSet& reachable_b) {
  if (!IsLoad(node_a) || !IsLoad(node_b)) return false;
  // The leaves should have same control nodes
  if (!SameBasicBlock(node_a, node_b)) return false;
  // If leaves are the same, fill the reachable set and return true.
  if (node_a == node_b) {
    NodeSet reachable;
    GetIntersection(node_a, reachable, false);
    reachable_a.insert(reachable.begin(), reachable.end());
    reachable_b.insert(reachable.begin(), reachable.end());
    return true;
  }

  // Try to reorder load effect chain
  TryReorderLoad(node_a, node_b);

  if (NodeProperties::GetEffectInput(node_a) == node_b) {
    // node_a -> node_b, then skip node_a's effect input
    GetIntersection(node_a, reachable_a, true);
    GetIntersection(node_b, reachable_b, false);
  } else if (NodeProperties::GetEffectInput(node_b) == node_a) {
    // node_b -> node_a, then skip node_b's effect input
    GetIntersection(node_a, reachable_a, false);
    GetIntersection(node_b, reachable_b, true);
  } else {
    // not connected, don't skip effect input
    GetIntersection(node_a, reachable_a, false);
    GetIntersection(node_b, reachable_b, false);
  }

  return reachable_a.find(node_b) == reachable_a.end() &&
         reachable_b.find(node_a) == reachable_b.end();
}

bool SLPScheduler::NoDependencyTo(Node* node_a, Node* node_b) {
  DCHECK(NodeProperties::GetControlInput(node_a) ==
             NodeProperties::GetControlInput(node_b) &&
         NodeProperties::GetControlInput(node_a) != nullptr);

  std::deque<Node*> queue;
  std::unordered_set<Node*> visited;

  for (int i = 0; i < NodeProperties::PastEffectIndex(node_a); ++i) {
    Node* input = node_a->InputAt(i);
    if (input == node_b) {
      if (i < NodeProperties::FirstEffectIndex(node_a)) return false;
    } else if (slp_->GetPackNode(input) == nullptr) {
      queue.push_back(input);
      visited.insert(input);
    }
  }

  while (!queue.empty()) {
    Node* visit = queue.front();
    queue.pop_front();

    if (visit == node_b) return false;

    if ((visit->op()->ControlInputCount() == 0 ||
         SameBasicBlock(visit, node_a)) &&
        slp_->GetPackNode(visit) == nullptr) {
      for (int i = 0; i < NodeProperties::FirstControlIndex(visit); ++i) {
        Node* input = visit->InputAt(i);
        if (visited.find(input) == visited.end()) {
          queue.push_back(input);
          visited.insert(input);
        }
      }
    }

    visited.insert(visit);
  }

  return true;
}

bool SLPScheduler::NoExternalIndirectDependency(Node* node_a, Node* node_b) {
  if (node_a == node_b) return true;
  // The nodes should have same idom, or no control input
  Node* control_a = NodeProperties::GetControlInput(node_a);
  Node* control_b = NodeProperties::GetControlInput(node_b);
  if (control_a == nullptr || !SameBasicBlock(node_a, node_b)) return false;

  return NoDependencyTo(node_a, node_b) && NoDependencyTo(node_b, node_a);
}

//////////////////////////////////////////////////////

}  // namespace compiler
}  // namespace internal
}  // namespace v8
