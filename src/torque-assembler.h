// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_TORQUE_ASSEMBLER_H__
#define V8_TORQUE_TORQUE_ASSEMBLER_H__

#include <deque>
#include <vector>

#include "src/code-stub-assembler.h"

#include "src/base/optional.h"

namespace v8 {
namespace internal {

class ParameterizedLabelBase {
  template <class T>
  using TNode = compiler::TNode<T>;

 protected:
  template <class T>
  static TNode<T> NewPhiNode(compiler::CodeAssemblerState* state,
                             const std::vector<TNode<T>>& inputs) {
    std::vector<Node*> untyped_inputs;
    for (TNode<T> x : inputs) {
      untyped_inputs.push_back(x);
    }
    return TNode<T>::UncheckedCast(compiler::PhiNodeCreation::NewPhiNode(
        state, MachineRepresentationOf<T>::value, untyped_inputs));
  }
  template <class T>
  static void AppendPhiInput(compiler::CodeAssemblerState* state, TNode<T> phi,
                             TNode<T> input) {
    return compiler::PhiNodeCreation::AppendPhiInput(state, phi, input);
  }
};

template <class... Types>
class ParameterizedLabel {};

template <>
class ParameterizedLabel<> : public compiler::CodeAssemblerLabel {
 public:
  using CodeAssemblerLabel::CodeAssemblerLabel;
  CodeAssemblerLabel* plain_label() { return this; }
  void AddInputs() { ++merge_count_; }
  compiler::CodeAssemblerState* state() {
    return compiler::CodeAssemblerLabel::state();
  }
  void Bind() {
    DCHECK_GT(merge_count(), 0);
    DCHECK(!bound_);
    bound_ = true;
    compiler::CodeAssemblerLabel::Bind();
  }
  int merge_count() const { return merge_count_; }
  ~ParameterizedLabel() { DCHECK_IMPLIES(merge_count() > 0, bound_); }

 private:
  int merge_count_ = 0;
  bool bound_ = false;
};

template <class First, class... Rest>
class ParameterizedLabel<First, Rest...> : public ParameterizedLabelBase {
  template <class T>
  using TNode = compiler::TNode<T>;

 public:
  template <class... Args>
  explicit ParameterizedLabel(Args&&... args)
      : first_phi_(), rest_(std::forward<Args>(args)...) {}

  void AddInputs(TNode<First> first_phi_input, TNode<Rest>... rest_inputs) {
    if (first_phi_) {
      AppendPhiInput(state(), *first_phi_, first_phi_input);
    } else {
      first_phi_inputs_.push_back(first_phi_input);
    }
    rest_.AddInputs(rest_inputs...);
  }
  compiler::CodeAssemblerState* state() { return rest_.state(); }
  compiler::CodeAssemblerLabel* plain_label() { return rest_.plain_label(); }
  void Bind(TNode<First>* first, TNode<Rest>*... rest) {
    rest_.Bind(rest...);
    DCHECK(first_phi_ == base::nullopt);
    for (TNode<First> input : first_phi_inputs_) {
      // We use {nullptr} as a sentinel for an uninitialized value. We must not
      // create phi nodes for these.
      if (input == nullptr) return;
    }
    first_phi_ = *first =
        TNode<First>::UncheckedCast(NewPhiNode(state(), first_phi_inputs_));
  }

  int merge_count() const { return rest_.merge_count(); }

 private:
  std::vector<TNode<First>> first_phi_inputs_;
  base::Optional<TNode<First>> first_phi_;
  ParameterizedLabel<Rest...> rest_;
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

#endif  // V8_TORQUE_TORQUE_ASSEMBLER_H__
