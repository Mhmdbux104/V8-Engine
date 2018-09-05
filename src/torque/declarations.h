// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_DECLARATIONS_H_
#define V8_TORQUE_DECLARATIONS_H_

#include <map>
#include <queue>
#include <string>
#include <unordered_map>

#include "src/torque/ast.h"
#include "src/torque/contextual.h"
#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

static constexpr const char* const kFromConstexprMacroName = "from_constexpr";

bool IsCompatibleSignature(const Signature& sig, const TypeVector& types,
                           const std::vector<TypedLabel>& labels);

Signature SpecializedSignature(GenericDeclaration* generic,
                               const TypeVector& types);

DECLARE_CONTEXTUAL_VARIABLE(CurrentModuleName, QualifiedId);

class Declarations : public ContextualClass<Declarations> {
 public:
  template <class T>
  static T* AddNode(std::unique_ptr<T> node) {
    Declarations& self = Get();
    T* result = node.get();
    self.nodes_.push_back(std::move(node));
    return result;
  }

  static void InstallExplicitSpecializations();

  static void AddDeclaration(Declaration* declaration);

  // While building the AST, we collect all explicit specializations so that
  // specializations can see all generic declarations.
  static void QueueExplicitSpecialization(GenericSpecialization specialization);

  static CallableDeclaration* GetGenericSpecialization(
      GenericDeclaration* generic,
      const std::vector<const Type*>& generic_arguments);

  static std::vector<Declaration*> LookupAbsolute(const QualifiedId& id);
  static std::vector<Declaration*> LookupRelative(
      const QualifiedId& current_module, const RelativeId& relative_path);
  static std::vector<Declaration*> LookupRelative(
      const RelativeId& relative_path) {
    return LookupRelative(CurrentModuleName::Get(), relative_path);
  }

  static CallableDeclaration* SelectCallable(
      const std::string& printable_name,
      const std::vector<Declaration*> options,
      const std::vector<const Type*>& generic_arguments,
      const std::vector<const Type*>& arguments,
      const std::vector<TypedLabel>& labels);
  static CallableDeclaration* SelectCallable(
      const QualifiedId& name,
      const std::vector<const Type*>& generic_arguments,
      const std::vector<const Type*>& arguments,
      const std::vector<TypedLabel>& labels) {
    return SelectCallable(ToString{} << name, LookupAbsolute(name),
                          generic_arguments, arguments, labels);
  }
  static CallableDeclaration* SelectCallable(
      const RelativeId& name, const std::vector<const Type*>& generic_arguments,
      const std::vector<const Type*>& arguments,
      const std::vector<TypedLabel>& labels) {
    return SelectCallable(ToString{} << name, LookupRelative(name),
                          generic_arguments, arguments, labels);
  }
  static Declaration* GetUnique(const RelativeId& name,
                                std::vector<const Type*>& generic_arguments);

  static base::Optional<TorqueBuiltinDeclaration*> NextBuiltinForCodegen();

 private:
  std::multimap<QualifiedId, Declaration*> declarations_;
  std::vector<std::unique_ptr<AstNode>> nodes_;
  std::vector<GenericSpecialization> pending_explicit_specializations_;
  std::queue<TorqueBuiltinDeclaration*> builtin_declarations_for_codegen_;
  std::unordered_map<std::pair<GenericDeclaration*, std::vector<const Type*>>,
                     CallableDeclaration*>
      generic_specializations_;

  static void EnqueueBuiltinForCodegen(TorqueBuiltinDeclaration* builtin);
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_DECLARATIONS_H_
