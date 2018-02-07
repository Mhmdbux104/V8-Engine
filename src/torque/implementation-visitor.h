// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_IMPLEMENTATION_VISITOR_H_
#define V8_TORQUE_IMPLEMENTATION_VISITOR_H_

#include <string>

#include "src/torque/file-visitor.h"
#include "src/torque/global-context.h"
#include "src/torque/types.h"
#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

struct LocationReference {
  TorqueParser::LocationExpressionContext* expression;
  Value* value;
  VisitResult base;
  VisitResult index;
};

class ImplementationVisitor : public FileVisitor {
 public:
  explicit ImplementationVisitor(GlobalContext& global_context)
      : FileVisitor(global_context), indent_(0), next_temp_(0) {
    current_source_out_ = nullptr;
  }

  antlrcpp::Any visitModuleDeclaration(
      TorqueParser::ModuleDeclarationContext* context) override;

  antlrcpp::Any visitMacroDeclaration(
      TorqueParser::MacroDeclarationContext* context) override;

  antlrcpp::Any visitBuiltinDeclaration(
      TorqueParser::BuiltinDeclarationContext* context) override;

  antlrcpp::Any visitVariableDeclarationWithInitialization(
      TorqueParser::VariableDeclarationWithInitializationContext* context)
      override;

  antlrcpp::Any visitHelperCall(
      TorqueParser::HelperCallContext* context) override;

  antlrcpp::Any visitHelperCallStatement(
      TorqueParser::HelperCallStatementContext* context) override;

  antlrcpp::Any visitConditionalExpression(
      TorqueParser::ConditionalExpressionContext* context) override;

  antlrcpp::Any visitLogicalORExpression(
      TorqueParser::LogicalORExpressionContext* context) override;

  antlrcpp::Any visitLogicalANDExpression(
      TorqueParser::LogicalANDExpressionContext* context) override;

  antlrcpp::Any visitBitwiseExpression(
      TorqueParser::BitwiseExpressionContext* context) override;

  antlrcpp::Any visitEqualityExpression(
      TorqueParser::EqualityExpressionContext* context) override;

  antlrcpp::Any visitRelationalExpression(
      TorqueParser::RelationalExpressionContext* context) override;

  antlrcpp::Any visitShiftExpression(
      TorqueParser::ShiftExpressionContext* context) override;

  antlrcpp::Any visitAdditiveExpression(
      TorqueParser::AdditiveExpressionContext* context) override;

  antlrcpp::Any visitMultiplicativeExpression(
      TorqueParser::MultiplicativeExpressionContext* context) override;

  antlrcpp::Any visitUnaryExpression(
      TorqueParser::UnaryExpressionContext* context) override;

  LocationReference GetLocationReference(
      TorqueParser::LocationExpressionContext* locationExpression);

  antlrcpp::Any visitLocationExpression(
      TorqueParser::LocationExpressionContext* locationExpression) override;

  antlrcpp::Any visitIncrementDecrement(
      TorqueParser::IncrementDecrementContext* context) override;

  antlrcpp::Any visitAssignment(
      TorqueParser::AssignmentContext* context) override;

  antlrcpp::Any visitAssignmentExpression(
      TorqueParser::AssignmentExpressionContext* context) override;

  antlrcpp::Any visitPrimaryExpression(
      TorqueParser::PrimaryExpressionContext* context) override;

  antlrcpp::Any visitTryCatch(TorqueParser::TryCatchContext* context) override;

  antlrcpp::Any visitStatementList(
      TorqueParser::StatementListContext* context) override;

  antlrcpp::Any visitExpressionStatement(
      TorqueParser::ExpressionStatementContext* context) override;

  antlrcpp::Any visitReturnStatement(
      TorqueParser::ReturnStatementContext* context) override;

  antlrcpp::Any visitExceptionReference(
      TorqueParser::ExceptionReferenceContext* context) override;

  antlrcpp::Any visitThrowStatement(
      TorqueParser::ThrowStatementContext* context) override;

  antlrcpp::Any visitIfStatement(
      TorqueParser::IfStatementContext* context) override;

  antlrcpp::Any visitWhileLoop(
      TorqueParser::WhileLoopContext* context) override;

  antlrcpp::Any visitForInitialization(
      TorqueParser::ForInitializationContext* context) override;

  virtual antlrcpp::Any visitBreakStatement(
      TorqueParser::BreakStatementContext* context) override;

  virtual antlrcpp::Any visitContinueStatement(
      TorqueParser::ContinueStatementContext* context) override;

  antlrcpp::Any visitStatement(
      TorqueParser::StatementContext* context) override;

  antlrcpp::Any visitForLoop(TorqueParser::ForLoopContext* context) override;

  antlrcpp::Any visitForOfRange(
      TorqueParser::ForOfRangeContext* context) override;

  antlrcpp::Any visitVariableDeclaration(
      TorqueParser::VariableDeclarationContext* context) override;

  antlrcpp::Any visitForOfLoop(
      TorqueParser::ForOfLoopContext* context) override;

  void GenerateImplementation(const std::string& dir, Module* module);

 private:
  std::string GetBaseAssemblerName(Module* module);

  std::string GetDSLAssemblerName(Module* module);

  void GenerateIndent();

  class ScopedIndent {
   public:
    ScopedIndent(ImplementationVisitor& visitor, bool new_lines = true)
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

  void GenerateChangedVarsFromControlSplit(antlr4::ParserRuleContext* context);

  Type GetCommonType(antlr4::ParserRuleContext* context, Type left, Type right);

  VisitResult GenerateCopy(const VisitResult& to_copy);

  VisitResult GenerateFetchFromLocation(const LocationReference& reference);

  void GenerateAssignToLocation(const LocationReference& reference,
                                VisitResult assignment_value);

  VisitResult GenerateVariableDeclaration(antlr4::ParserRuleContext* context,
                                          const Variable* variable,
                                          VisitResult* initialization);

  void GenerateParameter(antlr4::ParserRuleContext* context,
                         const std::string& parameter_name);

  void GenerateParameterList(antlr4::ParserRuleContext* context,
                             const ParameterList& list);

  VisitResult GenerateCall(antlr4::ParserRuleContext* context,
                           const std::string& callable_name,
                           const VisitResultVector& parameters, bool tail_call);

  VisitResult visitHelperCallCommon(TorqueParser::HelperCallContext* context,
                                    bool tail);

  bool GenerateLabeledStatementBlocks(
      std::vector<TorqueParser::StatementBlockContext*>::const_iterator
          block_iterator,
      std::vector<TorqueParser::StatementBlockContext*>::const_iterator
          end_iterator,
      const std::vector<Label*>& statement_labels, Label* merge_label);

  void GenerateBranch(const VisitResult& condition, Label* true_label,
                      Label* false_label);

  bool GenerateExpressionBranch(
      antlr4::ParserRuleContext* expression,
      const std::vector<Label*>& statement_labels,
      const std::vector<TorqueParser::StatementBlockContext*>& statement_blocks,
      Label* merge_label);

  void GenerateMacroFunctionDeclaration(std::ostream& o,
                                        antlr4::ParserRuleContext* context,
                                        const std::string& macro_prefix,
                                        Macro* macro);

  VisitResult GenerateOperation(antlr4::ParserRuleContext* context,
                                const std::string& operation,
                                const VisitResultVector& parameters,
                                Type* return_type = nullptr) {
    TypeVector parameter_types(parameters.GetTypeVector());

    auto i = global_context_.op_handlers_.find(operation);
    if (i != global_context_.op_handlers_.end()) {
      for (auto handler : i->second) {
        if (GetTypeOracle().IsCompatableSignature(handler.parameter_types,
                                                  parameter_types)) {
          if (return_type == nullptr ||
              (return_type->IsSubclass(handler.result_type))) {
            return GenerateCall(context, handler.macro_name, parameters, false);
          }
        }
      }
    }
    std::stringstream s;
    s << "cannot find implementation of operation \"" << operation
      << "\" with types " << parameter_types << " at "
      << global_context_.sourceFileAndLineNumber(context);
    ReportError(s.str());
    return VisitResult(GetTypeOracle().GetVoidType(), "");
  }

  VisitResult GenerateImplicitCasts(antlr4::ParserRuleContext* context,
                                    Type destination_type, Type source_type,
                                    const std::string& source) {
    if (GetTypeOracle().IsImplicitlyConverableFrom(destination_type,
                                                   source_type)) {
      VisitResult result(source_type, source);
      VisitResultVector parameters({result});
      return GenerateOperation(context, "cast<>", parameters,
                               &destination_type);
    } else if (GetTypeOracle().IsAssignableFrom(destination_type,
                                                source_type)) {
      return VisitResult(destination_type, source);
    } else {
      std::stringstream s;
      s << "cannot use expression of type " << source_type
        << " as a value of type " << destination_type << " at "
        << global_context_.sourceFileAndLineNumber(context);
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

  std::string GenerateNewTempVariableFromExpression(
      antlr4::ParserRuleContext* context, Type type) {
    VisitResult result = context->accept(this);
    std::string temp = GenerateNewTempVariable(type);
    source_out() << result.variable() << ";";
    return temp;
  }

  void GenerateLabelDefinition(Label* label,
                               antlr4::ParserRuleContext* context = nullptr) {
    std::string label_string = label->value();
    std::string label_string_impl = label_string + "_impl";
    GenerateIndent();
    source_out() << "Label " + label_string_impl + "(this";
    if (context != nullptr) {
      source_out() << ", ";
      GenerateChangedVarsFromControlSplit(context);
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

  std::ostream& source_out() {
    if (current_source_out_ == nullptr) {
      return module_->source_stream();
    } else {
      return *current_source_out_;
    }
  }

  std::ostream& header_out() {
    if (current_source_out_ == nullptr) {
      return module_->header_stream();
    } else {
      return *current_source_out_;
    }
  }

  size_t indent_;
  int32_t next_temp_;
  std::ostream* current_source_out_;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_IMPLEMENTATION_VISITOR_H_
