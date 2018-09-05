// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/declarations.h"

#include "src/torque/parameter-difference.h"
#include "src/torque/type-oracle.h"

namespace v8 {
namespace internal {
namespace torque {

bool IsCompatibleSignature(const Signature& sig, const TypeVector& call_args,
                           const std::vector<TypedLabel>& call_labels) {
  const TypeVector& sig_params = sig.parameters.types;
  if (sig_params.size() > call_args.size()) return false;
  for (size_t i = 0; i < call_args.size(); ++i) {
    if (i >= sig_params.size()) {
      if (!(sig.parameters.has_varargs &&
            IsAssignableFrom(TypeOracle::GetObjectType(), call_args[i]))) {
        return false;
      }
    } else {
      if (!IsAssignableFrom(sig_params[i], call_args[i])) return false;
    }
  }
  if (sig.labels.size() != call_labels.size()) return false;
  for (size_t i = 0; i < call_labels.size(); ++i) {
    if (sig.labels[i].types != call_labels[i].types) return false;
  }
  return true;
}

Signature SpecializedSignature(GenericDeclaration* generic,
                               const TypeVector& types) {
  Signature result = generic->declaration->signature;
  result.ApplySubstitution(
      TypeSubstitution{generic->generic_parameters, types});
  return result;
}

DEFINE_CONTEXTUAL_VARIABLE(Declarations);

namespace {

GenericDeclaration* GenericForSpecialization(
    const GenericSpecialization& specialization) {
  std::vector<GenericDeclaration*> matching_candidates;
  std::vector<GenericDeclaration*> non_matching_candidates;
  for (Declaration* declaration :
       Declarations::LookupAbsolute(specialization.name)) {
    if (GenericDeclaration* candidate =
            GenericDeclaration::DynamicCast(declaration)) {
      if (candidate->generic_parameters.size() !=
              specialization.generic_arguments.size() &&
          SpecializedSignature(candidate, specialization.generic_arguments)
              .HasSameTypesAs(specialization.signature)) {
        matching_candidates.push_back(candidate);
      } else {
        non_matching_candidates.push_back(candidate);
      }
    }
  }
  if (matching_candidates.size() == 1) return matching_candidates.front();
  std::stringstream error;
  std::vector<GenericDeclaration*>* printed_candidates;
  if (matching_candidates.size() == 0) {
    error << "no matching generic found to specialize";
    printed_candidates = &non_matching_candidates;
    if (non_matching_candidates.empty()) {
      error << ": there is no generic of name " << specialization.name;
    } else {
      error << ", candidates:";
    }
  } else {
    error << "ambiguous specialization matching several generics:";
    printed_candidates = &matching_candidates;
  }
  for (GenericDeclaration* declaration : *printed_candidates) {
    error << "\n    " << *declaration << " at " << declaration->pos;
  }
  ReportError(error.str());
}

}  // namespace

// static
void Declarations::InstallExplicitSpecializations() {
  Declarations& self = Get();
  for (GenericSpecialization& specialization :
       self.pending_explicit_specializations_) {
    CurrentSourcePosition::Scope current_source_position{specialization.pos};
    GenericDeclaration* generic = GenericForSpecialization(specialization);
    if (self.generic_specializations_.count(
            {generic, specialization.generic_arguments}) > 0) {
      ReportError(
          "duplicate generic specialization, previous specialization at ",
          self.generic_specializations_[{generic,
                                         specialization.generic_arguments}]
              ->pos);
    }
    CallableDeclaration* specialized_declaration;
    if (auto* decl =
            TorqueMacroDeclaration::DynamicCast(generic->declaration)) {
      TorqueMacroDeclaration* copy =
          AddNode(base::make_unique<TorqueMacroDeclaration>(*decl));
      copy->body = specialization.body;
      specialized_declaration = copy;
    } else if (auto* decl = TorqueBuiltinDeclaration::DynamicCast(
                   generic->declaration)) {
      TorqueBuiltinDeclaration* copy =
          AddNode(base::make_unique<TorqueBuiltinDeclaration>(*decl));
      copy->body = specialization.body;
      EnqueueBuiltinForCodegen(copy);
      specialized_declaration = copy;
    } else {
      UNREACHABLE();
    }
    specialized_declaration->signature =
        SpecializedSignature(generic, specialization.generic_arguments);
    self.generic_specializations_[{generic, specialization.generic_arguments}] =
        specialized_declaration;
  }
}

// static
void Declarations::AddDeclaration(Declaration* declaration) {
  Declarations& self = Get();
  self.declarations_.insert({declaration->name, declaration});
  if (TorqueBuiltinDeclaration* builtin =
          TorqueBuiltinDeclaration::DynamicCast(declaration)) {
    EnqueueBuiltinForCodegen(builtin);
  }
}

// static
void Declarations::QueueExplicitSpecialization(
    GenericSpecialization specialization) {
  Declarations& self = Get();
  self.pending_explicit_specializations_.push_back(std::move(specialization));
}

// static
CallableDeclaration* Declarations::GetGenericSpecialization(
    GenericDeclaration* generic,
    const std::vector<const Type*>& generic_arguments) {
  Declarations& self = Get();
  CallableDeclaration* specialized_declaration;
  if (self.generic_specializations_.count({generic, generic_arguments}) == 0) {
    if (auto* decl =
            TorqueMacroDeclaration::DynamicCast(generic->declaration)) {
      specialized_declaration = decl->ApplySubstitution(
          TypeSubstitution{generic->generic_parameters, generic_arguments});
    } else if (auto* decl = TorqueBuiltinDeclaration::DynamicCast(
                   generic->declaration)) {
      TorqueBuiltinDeclaration* specialized_builtin = decl->ApplySubstitution(
          TypeSubstitution{generic->generic_parameters, generic_arguments});
      EnqueueBuiltinForCodegen(specialized_builtin);
      specialized_declaration = specialized_builtin;
    } else {
      UNREACHABLE();
    }
    self.generic_specializations_[{generic, generic_arguments}] =
        specialized_declaration;
  } else {
    specialized_declaration =
        self.generic_specializations_[{generic, generic_arguments}];
  }
  return specialized_declaration;
}

// static
std::vector<Declaration*> Declarations::LookupAbsolute(const QualifiedId& id) {
  Declarations& self = Get();
  DCHECK(self.pending_explicit_specializations_.empty());
  std::vector<Declaration*> result;
  auto pair = self.declarations_.equal_range(id);
  for (auto it = pair.first; it != pair.second; ++it) {
    result.push_back(it->second);
  }
  return result;
}

// static
std::vector<Declaration*> Declarations::LookupRelative(
    const QualifiedId& current_module, const RelativeId& relative_path) {
  Declarations& self = Get();
  DCHECK(self.pending_explicit_specializations_.empty());
  std::vector<Declaration*> result;
  for (QualifiedId path = current_module;; path.DropLast()) {
    QualifiedId id = path.Extend(relative_path);
    auto pair = self.declarations_.equal_range(id);
    for (auto it = pair.first; it != pair.second; ++it) {
      result.push_back(it->second);
    }
    if (current_module.path().empty()) break;
  }
  return result;
}

// static
CallableDeclaration* Declarations::SelectCallable(
    const std::string& printable_name, const std::vector<Declaration*> options,
    const std::vector<const Type*>& generic_arguments,
    const std::vector<const Type*>& arguments,
    const std::vector<TypedLabel>& labels) {
  std::vector<Declaration*> candidates;
  std::vector<std::vector<const Type*>> candidate_parameters;
  for (Declaration* d : options) {
    if (generic_arguments.size() == 0) {
      if (CallableDeclaration* callable = CallableDeclaration::DynamicCast(d)) {
        if (IsCompatibleSignature(callable->signature, arguments, labels)) {
          candidates.push_back(d);
          candidate_parameters.push_back(callable->signature.parameters.types);
        }
      }
    } else if (GenericDeclaration* generic =
                   GenericDeclaration::DynamicCast(d)) {
      Signature specialized_signature =
          SpecializedSignature(generic, generic_arguments);
      if (IsCompatibleSignature(specialized_signature, arguments, labels)) {
        candidates.push_back(generic);
        candidate_parameters.push_back(specialized_signature.parameters.types);
      }
    }
  }

  if (candidates.empty()) {
    std::stringstream s;
    s << "no matching overload for call " << name;
    if (!generic_arguments.empty()) s << "<" << generic_arguments << ">";
    s << "(" << arguments << ")";
    if (!labels.empty()) {
      s << " labels ";
      for (auto label : labels) {
        s << label;
      }
      s << "\n    candidates:";
      for (Declaration* d : options) {
        s << "\n    " << *d << " at " << d->pos;
      }
    }
    ReportError(s.str());
  }

  auto is_better_parameters = [&](const std::vector<const Type*>& a,
                                  const std::vector<const Type*>& b) {
    return ParameterDifference(a, arguments)
        .StrictlyBetterThan(ParameterDifference(b, arguments));
  };

  const std::vector<const Type*>& best_parameters =
      *std::min_element(candidate_parameters.begin(),
                        candidate_parameters.end(), is_better_parameters);
  std::vector<size_t> optimal_indices;
  for (size_t i = 0; i < candidate_parameters.size(); ++i) {
    if (!is_better_parameters(best_parameters, candidate_parameters[i])) {
      optimal_indices.push_back(i);
    }
  }
  if (optimal_indices.size() > 1) {
    std::stringstream s;
    s << "ambiguous overload for argument types (";
    PrintCommaSeparatedList(s, arguments);
    s << "), candidates:";
    for (Declaration* d : options) {
      s << "\n    " << *d << " at " << d->pos;
    }
    ReportError(s.str());
  }
  DCHECK_EQ(1, optimal_indices.size());
  Declaration* selected_declaration = candidates[optimal_indices[0]];
  if (GenericDeclaration* generic =
          GenericDeclaration::DynamicCast(selected_declaration)) {
    return GetGenericSpecialization(generic, generic_arguments);
  }
  return CallableDeclaration::cast(selected_declaration);
}

// static
Declaration* Declarations::GetUnique(
    const RelativeId& name, std::vector<const Type*>& generic_arguments) {
  std::vector<Declaration*> options = LookupRelative(name);
  if (options.empty()) {
    ReportError("unknown identifier ", name);
  }
  if (generic_arguments.empty()) {
    if (options.size() != 1) {
      std::stringstream s;
      s << name << " is ambigous, it might refer to the following:";
      for (Declaration* d : options) {
        s << "\n    " << *d << " at " << d->pos;
      }
      ReportError(s.str());
    }
    Declaration* result = options[0];
    if (GenericDeclaration::DynamicCast(result) != nullptr) {
      ReportError("missing generic parameters when referring to ", *result,
                  " declared at ", result->pos);
    }
    return result;
  }
  std::vector<GenericDeclaration*> generics;
  for (Declaration* option : options) {
    if (auto* generic = GenericDeclaration::DynamicCast(option)) {
      generics.push_back(generic);
    }
  }
  if (generics.empty())
    ReportError("there is no generic declaration called ", name);
  if (generics.size() > 1) {
    std::stringstream s;
    s << name << " is ambigous, it might refer to the following:";
    for (Declaration* d : generics) {
      s << "\n    " << *d << " at " << d->pos;
    }
    ReportError(s.str());
  }
  GenericDeclaration* result = generics[0];
  if (result->generic_parameters.size() != generic_arguments.size()) {
    ReportError("expected ", result->generic_parameters.size(),
                "generic arguments, but found ", generic_arguments.size(),
                ", declaration at ", result->pos);
  }
  return GetGenericSpecialization(result, generic_arguments);
}

// static
base::Optional<TorqueBuiltinDeclaration*>
Declarations::NextBuiltinForCodegen() {
  Declarations& self = Get();
  if (self.builtin_declarations_for_codegen_.empty()) return base::nullopt;
  TorqueBuiltinDeclaration* result =
      self.builtin_declarations_for_codegen_.front();
  self.builtin_declarations_for_codegen_.pop();
  return result;
}

void Declarations::EnqueueBuiltinForCodegen(TorqueBuiltinDeclaration* builtin) {
  Declarations& self = Get();
  self.builtin_declarations_for_codegen_.push(builtin);
}

DEFINE_CONTEXTUAL_VARIABLE(CurrentModuleName);

}  // namespace torque
}  // namespace internal
}  // namespace v8
