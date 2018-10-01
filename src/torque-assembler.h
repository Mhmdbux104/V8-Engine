// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_ASSEMBLER_H_
#define V8_TORQUE_ASSEMBLER_H_

#include <deque>
#include <vector>

#include "src/code-stub-assembler.h"

#include "src/base/optional.h"

namespace v8 {
namespace internal {

template <class... Types>
class ParameterizedLabel {
  template <class T>
  using TNode = compiler::TNode<T>;
  using Node = compiler::Node;

 public:
  template <class... Args>
  explicit ParameterizedLabel(Args&&... args)
      : plain_label_(std::forward<Args>(args)...) {}

  void AddInputs(TNode<Types>... inputs) {
    std::array<Node*, sizeof...(Types)> input_array = {inputs...};
    if (phi_nodes_) {
      for (size_t i = 0; i < sizeof...(Types); ++i) {
        compiler::PhiNodeCreation::AppendPhiInput(
            plain_label_.state_, (*phi_nodes_)[i], input_array[i]);
      }
    } else {
      for (size_t i = 0; i < sizeof...(Types); ++i) {
        phi_inputs_[i].push_back(input_array[i]);
      }
    }
  }
  void Bind(TNode<Types>*... phi_nodes) {
    DCHECK(is_used());
    plain_label_.Bind();
    DCHECK(phi_nodes_ == base::nullopt);
    auto it = phi_inputs_.begin();
    USE(it);
    ITERATE_PACK(CreatePhi<Types>(phi_nodes, *(it++)));
    phi_nodes_ = std::array<Node*, sizeof...(Types)>{(*phi_nodes)...};
  }
  bool is_used() const { return plain_label_.is_used(); }
  compiler::CodeAssemblerLabel* plain_label() { return &plain_label_; }

  ~ParameterizedLabel() { DCHECK_IMPLIES(is_used(), plain_label_.is_bound()); }

 private:
  template <class T>
  void CreatePhi(TNode<T>* result, const std::vector<Node*>& inputs) {
    for (Node* input : inputs) {
      // We use {nullptr} as a sentinel for an uninitialized value. We must not
      // create phi nodes for these.
      if (input == nullptr) return;
    }
    Node* phi = compiler::PhiNodeCreation::NewPhiNode(
        plain_label_.state_, MachineRepresentationOf<T>::value, inputs);
    *result = TNode<T>::UncheckedCast(phi);
  }

  std::array<std::vector<Node*>, sizeof...(Types)> phi_inputs_;
  base::Optional<std::array<Node*, sizeof...(Types)>> phi_nodes_;
  compiler::CodeAssemblerLabel plain_label_;
};

class TorqueAssembler : public CodeStubAssembler {
 public:
  using CodeStubAssembler::CodeStubAssembler;

 protected:
  template <class... Ts>
  using PLabel = ParameterizedLabel<Ts...>;

  template <class T>
  TNode<T> Uninitialized() {
    return {};
  }

  template <class... T, class... Args>
  void Goto(PLabel<T...>* label, Args... args) {
    label->AddInputs(args...);
    CodeStubAssembler::Goto(label->plain_label());
  }
  using CodeStubAssembler::Goto;
  template <class... T>
  void Bind(PLabel<T...>* label, TNode<T>*... phis) {
    label->Bind(phis...);
  }
  void Bind(Label* label) { CodeAssembler::Bind(label); }
  using CodeStubAssembler::Bind;
  template <class... T, class... Args>
  void Branch(TNode<BoolT> condition, PLabel<T...>* if_true,
              PLabel<T...>* if_false, Args... args) {
    if_true->AddInputs(args...);
    if_false->AddInputs(args...);
    CodeStubAssembler::Branch(condition, if_true->plain_label(),
                              if_false->plain_label());
  }
  using CodeStubAssembler::Branch;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_ASSEMBLER_H_
