// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_IMPLEMENTATION_VISITOR_H_
#define V8_TORQUE_IMPLEMENTATION_VISITOR_H_

#include <string>

#include "src/torque/ast.h"
#include "src/torque/file-visitor.h"
#include "src/torque/global-context.h"
#include "src/torque/types.h"
#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

struct LocationReference {
  Value* value;
  VisitResult base;
  VisitResult index;
};

class ImplementationVisitor : public FileVisitor {
 public:
  explicit ImplementationVisitor(GlobalContext& global_context)
      : FileVisitor(global_context), indent_(0), next_temp_(0) {}

  void Visit(const Ast& ast) {
    for (const Declaration& decl : ast.declarations()) Visit(decl);
  }

  template <class Result>
  struct VisitFunctor {
    ImplementationVisitor* visitor;
    template <class T>
    Result operator()(T& node) {
      return visitor->Visit(node);
    }
  };
  VisitResult Visit(const Expression& expr) {
    return expr.TypeSwitch(VisitFunctor<VisitResult>{this});
  }
  Type Visit(const Statement& stmt) {
    return stmt.TypeSwitch(VisitFunctor<Type>{this});
  }
  void Visit(const Declaration& decl) {
    return decl.TypeSwitch(VisitFunctor<void>{this});
  }

  struct GetLocationReferenceFunctor {
    ImplementationVisitor* visitor;
    template <class T>
    LocationReference operator()(T& node) {
      return visitor->GetLocationReference(node);
    }
  };
  LocationReference GetLocationReference(const LocationExpression& location) {
    return location.TypeSwitch(GetLocationReferenceFunctor{this});
  }
  LocationReference GetLocationReference(const IdentifierExpression& expr) {
    return LocationReference{LookupValue(expr.pos, expr.name), {}, {}};
  }
  LocationReference GetLocationReference(const FieldAccessExpression& expr) {
    return LocationReference{{}, Visit(expr.object), {}};
  }
  LocationReference GetLocationReference(const ElementAccessExpression& expr) {
    return LocationReference{{}, Visit(expr.array), Visit(expr.index)};
  }

  struct GenerateFetchFromLocationFunctor {
    ImplementationVisitor* visitor;
    LocationReference reference;
    template <class T>
    VisitResult operator()(T& node) {
      return visitor->GenerateFetchFromLocation(node, reference);
    }
  };
  VisitResult GenerateFetchFromLocation(const LocationExpression& location,
                                        LocationReference reference) {
    return location.TypeSwitch(
        GenerateFetchFromLocationFunctor{this, reference});
  }
  VisitResult GenerateFetchFromLocation(const IdentifierExpression& expr,
                                        LocationReference reference) {
    Value* value = reference.value;
    return VisitResult(
        {value->type(),
         value->value() + (value->IsVariable() ? "_ptr->value()" : "")});
  }
  VisitResult GenerateFetchFromLocation(const FieldAccessExpression& expr,
                                        LocationReference reference) {
    VisitResultVector parameters({reference.base});
    return GenerateOperation(expr.pos, std::string(".") + expr.field,
                             parameters);
  }
  VisitResult GenerateFetchFromLocation(const ElementAccessExpression& expr,
                                        LocationReference reference) {
    VisitResultVector parameters({reference.base, reference.index});
    return GenerateOperation(expr.pos, "[]", parameters);
  }

  VisitResult Visit(const IdentifierExpression& expr) {
    return GenerateFetchFromLocation(expr, GetLocationReference(expr));
  }
  VisitResult Visit(const FieldAccessExpression& expr) {
    return GenerateFetchFromLocation(expr, GetLocationReference(expr));
  }
  VisitResult Visit(const ElementAccessExpression& expr) {
    return GenerateFetchFromLocation(expr, GetLocationReference(expr));
  }

  VisitResult Visit(const CastExpression& expr);

  void Visit(const ModuleDeclaration& decl);
  void Visit(const MacroDeclaration& decl);
  void Visit(const BuiltinDeclaration& decl);
  void Visit(const TypeDeclaration& decl) {}
  void Visit(const ConstDeclaration& decl) {}
  void Visit(const ExternalMacroDeclaration& decl) {}
  void Visit(const ExternalBuiltinDeclaration& decl) {}
  void Visit(const ExternalRuntimeDeclaration& decl) {}

  VisitResult Visit(const CallExpression& expr, bool is_tail = false);
  Type Visit(const TailCallStatement& stmt);

  VisitResult Visit(const ConditionalExpression& expr);

  VisitResult Visit(const LogicalOrExpression& expr);
  VisitResult Visit(const LogicalAndExpression& expr);

  LocationReference GetLocationReference(
      TorqueParser::LocationExpressionContext* locationExpression);

  VisitResult Visit(const IncrementDecrementExpression& expr);
  VisitResult Visit(const AssignmentExpression& expr);
  VisitResult Visit(const StringLiteralExpression& expr);
  VisitResult Visit(const NumberLiteralExpression& expr);

  Type Visit(const TryCatchStatement& stmt);
  Type Visit(const ReturnStatement& stmt);
  Type Visit(const ThrowStatement& stmt);
  Type Visit(const IfStatement& stmt);
  Type Visit(const WhileStatement& stmt);
  Type Visit(const BreakStatement& stmt);
  Type Visit(const ContinueStatement& stmt);
  Type Visit(const ForLoopStatement& stmt);
  Type Visit(const VarDeclarationStatement& stmt);
  Type Visit(const ForOfLoopStatement& stmt);
  Type Visit(const BlockStatement& block);
  Type Visit(const ExpressionStatement& stmt);

  Label* GetExceptionLabel(SourcePosition pos, const std::string& exception);

  void GenerateImplementation(const std::string& dir, Module* module);

 private:
  std::string GetBaseAssemblerName(Module* module);

  std::string GetDSLAssemblerName(Module* module);

  void GenerateIndent();

  class ScopedIndent {
   public:
    explicit ScopedIndent(ImplementationVisitor& visitor, bool new_lines = true)
        : new_lines_(new_lines), visitor_(visitor) {
      if (new_lines) visitor.GenerateIndent();
      visitor.source_out() << "{";
      if (new_lines) visitor.source_out() << std::endl;
      visitor.indent_++;
    }
    ~ScopedIndent() {
      visitor_.indent_--;
      visitor_.GenerateIndent();
      visitor_.source_out() << "}";
      if (new_lines_) visitor_.source_out() << std::endl;
    }

   private:
    bool new_lines_;
    ImplementationVisitor& visitor_;
  };

  void GenerateChangedVarsFromControlSplit(const AstNode* node);

  Type GetCommonType(SourcePosition pos, Type left, Type right);

  VisitResult GenerateCopy(const VisitResult& to_copy);

  void GenerateAssignToLocation(const LocationExpression& location,
                                const LocationReference& reference,
                                VisitResult assignment_value);

  VisitResult GenerateVariableDeclaration(
      SourcePosition pos, const Variable* variable,
      const base::Optional<VisitResult>& initialization);

  void GenerateParameter(SourcePosition pos, const std::string& parameter_name);

  void GenerateParameterList(SourcePosition pos, const NameVector& list);

  VisitResult GenerateCall(SourcePosition pos, const std::string& callable_name,
                           const VisitResultVector& parameters, bool tail_call);

  VisitResult visitHelperCallCommon(TorqueParser::HelperCallContext* context,
                                    bool tail);

  bool GenerateLabeledStatementBlocks(
      const std::vector<const Statement*>& blocks,
      const std::vector<Label*>& statement_labels, Label* merge_label);

  void GenerateBranch(const VisitResult& condition, Label* true_label,
                      Label* false_label);

  bool GenerateExpressionBranch(
      const Expression& expression, const std::vector<Label*>& statement_labels,
      const std::vector<const Statement*>& statement_blocks,
      Label* merge_label);

  void GenerateMacroFunctionDeclaration(std::ostream& o, SourcePosition pos,
                                        const std::string& macro_prefix,
                                        Macro* macro);

  VisitResult GenerateOperation(SourcePosition pos,
                                const std::string& operation,
                                const VisitResultVector& parameters,
                                base::Optional<Type> return_type = {}) {
    TypeVector parameter_types(parameters.GetTypeVector());

    auto i = global_context_.op_handlers_.find(operation);
    if (i != global_context_.op_handlers_.end()) {
      for (auto handler : i->second) {
        if (GetTypeOracle().IsCompatableSignature(handler.parameter_types,
                                                  parameter_types)) {
          if (!return_type || (return_type->IsSubclass(handler.result_type))) {
            return GenerateCall(pos, handler.macro_name, parameters, false);
          }
        }
      }
    }
    std::stringstream s;
    s << "cannot find implementation of operation \"" << operation
      << "\" with types " << parameter_types << " at " << PositionAsString(pos);
    ReportError(s.str());
    return VisitResult(GetTypeOracle().GetVoidType(), "");
  }

  VisitResult GenerateImplicitCasts(SourcePosition pos, Type destination_type,
                                    Type source_type,
                                    const std::string& source) {
    if (GetTypeOracle().IsImplicitlyConverableFrom(destination_type,
                                                   source_type)) {
      VisitResult result(source_type, source);
      VisitResultVector parameters({result});
      return GenerateOperation(pos, "cast<>", parameters, destination_type);
    } else if (GetTypeOracle().IsAssignableFrom(destination_type,
                                                source_type)) {
      return VisitResult(destination_type, source);
    } else {
      std::stringstream s;
      s << "cannot use expression of type " << source_type
        << " as a value of type " << destination_type << " at "
        << PositionAsString(pos);
      ReportError(s.str());
    }
    return VisitResult(GetTypeOracle().GetVoidType(), "");
  }

  std::string NewTempVariable() {
    std::string name("t");
    name += std::to_string(next_temp_++);
    return name;
  }

  std::string GenerateNewTempVariable(Type type) {
    std::string temp = NewTempVariable();
    GenerateIndent();
    source_out() << type.GetGeneratedTypeName() << " " << temp << " = ";
    return temp;
  }

  void GenerateLabelDefinition(Label* label, const AstNode* node = nullptr) {
    std::string label_string = label->value();
    std::string label_string_impl = label_string + "_impl";
    GenerateIndent();
    source_out() << "Label " + label_string_impl + "(this";
    if (node != nullptr) {
      source_out() << ", ";
      GenerateChangedVarsFromControlSplit(node);
    }
    source_out() << ");" << std::endl;
    GenerateIndent();
    source_out() << "Label* " + label_string + " = &" << label_string_impl
                 << ";" << std::endl;
    GenerateIndent();
    source_out() << "USE(" << label_string << ");" << std::endl;
  }

  void GenerateLabelBind(Label* label) {
    GenerateIndent();
    source_out() << "BIND(" << label->value() << ");" << std::endl;
  }

  void GenerateLabelGoto(Label* label) {
    GenerateIndent();
    source_out() << "Goto(" << label->value() << ");" << std::endl;
  }

  std::ostream& source_out() { return module_->source_stream(); }

  std::ostream& header_out() { return module_->header_stream(); }

  size_t indent_;
  int32_t next_temp_;
  std::ostream* current_source_out_;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_IMPLEMENTATION_VISITOR_H_
