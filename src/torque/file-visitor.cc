// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/file-visitor.h"

#include "src/torque/declarable.h"

namespace v8 {
namespace internal {
namespace torque {

Signature FileVisitor::MakeSignature(CallableDeclaration* decl,
                                     const LabelAndTypesVector& labels) {
  Declarations::NodeScopeActivator scope(declarations(), decl);
  LabelDeclarationVector definition_vector;
  for (auto label : labels) {
    LabelDeclaration def = {label.name, GetTypeVector(decl->pos, label.types)};
    definition_vector.push_back(def);
  }
  Signature result{decl->parameters.names,
                   {GetTypeVector(decl->pos, decl->parameters.types),
                    decl->parameters.has_varargs},
                   declarations()->LookupType(decl->pos, decl->return_type),
                   definition_vector};
  return result;
}

std::string FileVisitor::GetGeneratedCallableName(
    const std::string& name, const TypeVector& specialized_types) {
  std::string result = name;
  for (auto type : specialized_types) {
    result += type->name();
    result += std::to_string(type->name().size());
  }
  return result;
}

std::string FileVisitor::GetGeneratedCallableName(CallableDeclaration* decl) {
  std::string name = decl->name;
  if (decl->generic_parameters.size() == 0) return name;
  Declarations::NodeScopeActivator scope(declarations(), decl);
  TypeVector types = GetTypeVector(decl->pos, decl->generic_parameters);
  return GetGeneratedCallableName(name, types);
}

Callable* FileVisitor::LookupCall(SourcePosition pos, const std::string& name,
                                  const TypeVector& parameter_types) {
  Callable* result = nullptr;
  Declarable* declarable = declarations()->Lookup(pos, name);
  if (declarable->IsBuiltin()) {
    result = Builtin::cast(declarable);
  } else if (declarable->IsRuntimeFunction()) {
    result = RuntimeFunction::cast(declarable);
  } else if (declarable->IsMacroList()) {
    for (auto& m : MacroList::cast(declarable)->list()) {
      if (GetTypeOracle().IsCompatibleSignature(m->signature().parameter_types,
                                                parameter_types)) {
        if (result != nullptr) {
          std::stringstream stream;
          stream << "multiple matching matching parameter list for macro "
                 << name << ": (" << parameter_types << ") and ("
                 << result->signature().parameter_types << ") at "
                 << PositionAsString(pos);
          ReportError(stream.str());
        }
        result = m;
      }
    }
    if (result == nullptr) {
      std::stringstream stream;
      stream << "no matching matching parameter list for macro " << name
             << ": call parameters were (" << parameter_types << ") at "
             << PositionAsString(pos);
      ReportError(stream.str());
    }
  } else {
    std::stringstream stream;
    stream << "can't call " << name << " because it's not callable"
           << ": call parameters were (" << parameter_types << ") at "
           << PositionAsString(pos);
    ReportError(stream.str());
  }

  size_t caller_size = parameter_types.size();
  size_t callee_size = result->signature().types().size();
  if (caller_size != callee_size &&
      !result->signature().parameter_types.var_args) {
    std::stringstream stream;
    stream << "parameter count mismatch calling " << *result << " - expected "
           << std::to_string(callee_size) << ", found "
           << std::to_string(caller_size);
    ReportError(stream.str());
  }

  return result;
}

void FileVisitor::QueueGenericSpecialization(SpecializationKey key,
                                             CallableDeclaration* callable) {
  pending_specializations_.push_back(
      {key, callable, declarations()->GetScopeChainSnapshot()});
}

void FileVisitor::DrainSpecializationQueue() {
  while (pending_specializations_.size() != 0) {
    PendingSpecialization specialization(pending_specializations_.back());
    pending_specializations_.pop_back();
    if (completed_specializations_.find(specialization.key) ==
        completed_specializations_.end()) {
      Declarations::ScopedGenericInstantiation instantiation(
          declarations(), specialization.key);
      FileVisitor::ScopedModuleActivator activator(
          this, specialization.key.first->module());
      ScopeChain::ScopedSnapshotRestorer restorer(specialization.snapshot);
      Specialize(specialization.key, specialization.callable);
      completed_specializations_.insert(specialization.key);
    }
  }
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
