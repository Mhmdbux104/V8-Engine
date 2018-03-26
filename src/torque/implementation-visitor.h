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
  LocationReference(Value* v, VisitResult b, VisitResult i)
      : value(v), base(b), index(i) {}
  Value* value;
  VisitResult base;
  VisitResult index;
};

class ImplementationVisitor : public FileVisitor {
 public:
  explicit ImplementationVisitor(GlobalContext& global_context)
      : FileVisitor(global_context), indent_(0), next_temp_(0) {}

  void Visit(Ast* ast) {
    for (Declaration* decl : ast->declarations()) Visit(decl);
  }

  template <class Result>
  struct VisitFunctor {
    ImplementationVisitor* visitor;
    template <class T>
    Result operator()(T node) {
      return visitor->Visit(node);
    }
  };
  VisitResult Visit(Expression* expr) {
    return expr->TypeSwitch<VisitResult>(VisitFunctor<VisitResult>{this});
  }
  Type Visit(Statement* stmt) {
    return stmt->TypeSwitch<Type>(VisitFunctor<Type>{this});
  }
  void Visit(Declaration* decl) {
    return decl->TypeSwitch<void>(VisitFunctor<void>{this});
  }

  struct GetLocationReferenceFunctor {
    ImplementationVisitor* visitor;
    template <class T>
    LocationReference operator()(T* node) {
      return visitor->GetLocationReference(node);
    }
  };
  LocationReference GetLocationReference(LocationExpression* location) {
    return location->TypeSwitch<LocationReference>(
        GetLocationReferenceFunctor{this});
  }
  LocationReference GetLocationReference(IdentifierExpression* expr) {
    return LocationReference(LookupValue(expr->pos, expr->name), {}, {});
  }
  LocationReference GetLocationReference(FieldAccessExpression* expr) {
    return LocationReference({}, Visit(expr->object), {});
  }
  LocationReference GetLocationReference(ElementAccessExpression* expr) {
    return LocationReference({}, Visit(expr->array), Visit(expr->index));
  }

  struct GenerateFetchFromLocationFunctor {
    ImplementationVisitor* visitor;
    LocationReference reference;
    template <class T>
    VisitResult operator()(T* node) {
      return visitor->GenerateFetchFromLocation(node, reference);
    }
  };
  VisitResult GenerateFetchFromLocation(LocationExpression* location,
                                        LocationReference reference) {
    return location->TypeSwitch<VisitResult>(
        GenerateFetchFromLocationFunctor{this, reference});
  }
  VisitResult GenerateFetchFromLocation(IdentifierExpression* expr,
                                        LocationReference reference) {
    Value* value = reference.value;
    return VisitResult(
        {value->type(),
         value->value() + (value->IsVariable() ? "_ptr->value()" : "")});
  }
  VisitResult GenerateFetchFromLocation(FieldAccessExpression* expr,
                                        LocationReference reference) {
    VisitResultVector parameters({reference.base});
    return GenerateOperation(expr->pos, std::string(".") + expr->field,
                             parameters);
  }
  VisitResult GenerateFetchFromLocation(ElementAccessExpression* expr,
                                        LocationReference reference) {
    VisitResultVector parameters({reference.base, reference.index});
    return GenerateOperation(expr->pos, "[]", parameters);
  }

  VisitResult Visit(IdentifierExpression* expr) {
    return GenerateFetchFromLocation(expr, GetLocationReference(expr));
  }
  VisitResult Visit(FieldAccessExpression* expr) {
    return GenerateFetchFromLocation(expr, GetLocationReference(expr));
  }
  VisitResult Visit(ElementAccessExpression* expr) {
    return GenerateFetchFromLocation(expr, GetLocationReference(expr));
  }

  VisitResult Visit(CastExpression* expr);

  void Visit(ModuleDeclaration* decl);
  void Visit(MacroDeclaration* decl);
  void Visit(BuiltinDeclaration* decl);
  void Visit(TypeDeclaration* decl) {}
  void Visit(ConstDeclaration* decl) {}
  void Visit(ExternalMacroDeclaration* decl) {}
  void Visit(ExternalBuiltinDeclaration* decl) {}
  void Visit(ExternalRuntimeDeclaration* decl) {}

  VisitResult Visit(CallExpression* expr, bool is_tail = false);
  Type Visit(TailCallStatement* stmt);

  VisitResult Visit(ConditionalExpression* expr);

  VisitResult Visit(LogicalOrExpression* expr);
  VisitResult Visit(LogicalAndExpression* expr);

  LocationReference GetLocationReference(
      TorqueParser::LocationExpressionContext* locationExpression);

  VisitResult Visit(IncrementDecrementExpression* expr);
  VisitResult Visit(AssignmentExpression* expr);
  VisitResult Visit(StringLiteralExpression* expr);
  VisitResult Visit(NumberLiteralExpression* expr);

  Type Visit(TryCatchStatement* stmt);
  Type Visit(ReturnStatement* stmt);
  Type Visit(ThrowStatement* stmt);
  Type Visit(IfStatement* stmt);
  Type Visit(WhileStatement* stmt);
  Type Visit(BreakStatement* stmt);
  Type Visit(ContinueStatement* stmt);
  Type Visit(ForLoopStatement* stmt);
  Type Visit(VarDeclarationStatement* stmt);
  Type Visit(ForOfLoopStatement* stmt);
  Type Visit(BlockStatement* block);
  Type Visit(ExpressionStatement* stmt);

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

  void GenerateChangedVarsFromControlSplit(AstNode* node);

  Type GetCommonType(SourcePosition pos, Type left, Type right);

  VisitResult GenerateCopy(const VisitResult& to_copy);

  void GenerateAssignToLocation(LocationExpression* location,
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
      const std::vector<Statement*>& blocks,
      const std::vector<Label*>& statement_labels, Label* merge_label);

  void GenerateBranch(const VisitResult& condition, Label* true_label,
                      Label* false_label);

  bool GenerateExpressionBranch(Expression* expression,
                                const std::vector<Label*>& statement_labels,
                                const std::vector<Statement*>& statement_blocks,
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

  void GenerateLabelDefinition(Label* label, AstNode* node = nullptr) {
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
