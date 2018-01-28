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
  CodeStubAssemblerParser::LocationExpressionContext* expression;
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
      CodeStubAssemblerParser::ModuleDeclarationContext* context) override;

  antlrcpp::Any visitMacroDeclaration(
      CodeStubAssemblerParser::MacroDeclarationContext* context) override;

  antlrcpp::Any visitBuiltinDeclaration(
      CodeStubAssemblerParser::BuiltinDeclarationContext* context) override;

  antlrcpp::Any visitVariableDeclarationWithInitialization(
      CodeStubAssemblerParser::VariableDeclarationWithInitializationContext*
          context) override;

  antlrcpp::Any visitHelperCall(
      CodeStubAssemblerParser::HelperCallContext* context) override;

  antlrcpp::Any visitHelperCallStatement(
      CodeStubAssemblerParser::HelperCallStatementContext* context) override;

  antlrcpp::Any visitConditionalExpression(
      CodeStubAssemblerParser::ConditionalExpressionContext* context) override;

  antlrcpp::Any visitLogicalORExpression(
      CodeStubAssemblerParser::LogicalORExpressionContext* context) override;

  antlrcpp::Any visitLogicalANDExpression(
      CodeStubAssemblerParser::LogicalANDExpressionContext* context) override;

  antlrcpp::Any visitBitwiseExpression(
      CodeStubAssemblerParser::BitwiseExpressionContext* context) override;

  antlrcpp::Any visitEqualityExpression(
      CodeStubAssemblerParser::EqualityExpressionContext* context) override;

  antlrcpp::Any visitRelationalExpression(
      CodeStubAssemblerParser::RelationalExpressionContext* context) override;

  antlrcpp::Any visitShiftExpression(
      CodeStubAssemblerParser::ShiftExpressionContext* context) override;

  antlrcpp::Any visitAdditiveExpression(
      CodeStubAssemblerParser::AdditiveExpressionContext* context) override;

  antlrcpp::Any visitMultiplicativeExpression(
      CodeStubAssemblerParser::MultiplicativeExpressionContext* context)
      override;

  antlrcpp::Any visitUnaryExpression(
      CodeStubAssemblerParser::UnaryExpressionContext* context) override;

  LocationReference GetLocationReference(
      CodeStubAssemblerParser::LocationExpressionContext* locationExpression);

  antlrcpp::Any visitLocationExpression(
      CodeStubAssemblerParser::LocationExpressionContext* locationExpression)
      override;

  antlrcpp::Any visitIncrementDecrement(
      CodeStubAssemblerParser::IncrementDecrementContext* context) override;

  antlrcpp::Any visitAssignment(
      CodeStubAssemblerParser::AssignmentContext* context) override;

  antlrcpp::Any visitAssignmentExpression(
      CodeStubAssemblerParser::AssignmentExpressionContext* context) override;

  antlrcpp::Any visitPrimaryExpression(
      CodeStubAssemblerParser::PrimaryExpressionContext* context) override;

  antlrcpp::Any visitTryCatch(
      CodeStubAssemblerParser::TryCatchContext* context) override;

  antlrcpp::Any visitStatementList(
      CodeStubAssemblerParser::StatementListContext* context) override {
    ScopedIndent indent(*this);
    Type result = GetTypeOracle().GetVoidType();
    for (auto s : context->statement()) {
      if (result == GetTypeOracle().GetNeverType()) {
        std::stringstream stream;
        stream << "statement after non-returning statement at "
               << global_context_.sourceFileAndLineNumber(s);
        ReportError(stream.str());
      }
      auto statement_result = s->accept(this);
      if (!statement_result.is<Type>()) {
        std::stringstream stream;
        stream << "internal error: statement doesn't return type at "
               << global_context_.sourceFileAndLineNumber(s);
        ReportError(stream.str());
      }
      Type type = statement_result;
      if (type == GetTypeOracle().GetNeverType()) {
        result = GetTypeOracle().GetNeverType();
      }
    }
    return result;
  }

  antlrcpp::Any visitExpressionStatement(
      CodeStubAssemblerParser::ExpressionStatementContext* context) override;

  antlrcpp::Any visitReturnStatement(
      CodeStubAssemblerParser::ReturnStatementContext* context) override;

  antlrcpp::Any visitExceptionReference(
      CodeStubAssemblerParser::ExceptionReferenceContext* context) override;

  antlrcpp::Any visitThrowStatement(
      CodeStubAssemblerParser::ThrowStatementContext* context) override;

  antlrcpp::Any visitIfStatement(
      CodeStubAssemblerParser::IfStatementContext* context) override;

  antlrcpp::Any visitWhileLoop(
      CodeStubAssemblerParser::WhileLoopContext* context) override;

  antlrcpp::Any visitForInitialization(
      CodeStubAssemblerParser::ForInitializationContext* context) override {
    return context->variableDeclarationWithInitialization()->accept(this);
  }

  virtual antlrcpp::Any visitBreakStatement(
      CodeStubAssemblerParser::BreakStatementContext* context) override {
    Label* break_label = Label::cast(LookupValue(context, kBreakLabelName));
    if (break_label == nullptr) {
      std::stringstream s;
      s << "break used outside of loop at "
        << global_context_.sourceFileAndLineNumber(context);
      ReportError(s.str());
    }
    GenerateLabelGoto(break_label);
    return GetTypeOracle().GetNeverType();
  }

  virtual antlrcpp::Any visitContinueStatement(
      CodeStubAssemblerParser::ContinueStatementContext* context) override {
    Label* continue_label =
        Label::cast(LookupValue(context, kContinueLabelName));
    if (continue_label == nullptr) {
      std::stringstream s;
      s << "continue used outside of loop at "
        << global_context_.sourceFileAndLineNumber(context);
      ReportError(s.str());
    }
    GenerateLabelGoto(continue_label);
    return GetTypeOracle().GetNeverType();
  }

  antlrcpp::Any visitForLoop(
      CodeStubAssemblerParser::ForLoopContext* context) override {
    Scope::Activator s(global_context_, context);

    context->forInitialization()->accept(this);

    Label* body_label = nullptr;
    Label* exit_label = nullptr;
    {
      Scope::Activator s(global_context_, context->expression());
      body_label = Label::cast(LookupValue(context, kTrueExceptionName));
      GenerateLabelDefinition(body_label);
      exit_label = Label::cast(LookupValue(context, kFalseExceptionName));
      GenerateLabelDefinition(exit_label);
    }

    Label* header_label = new Label("header");
    GenerateLabelDefinition(header_label, context);
    GenerateLabelGoto(header_label);
    GenerateLabelBind(header_label);

    Label* assignment_label = new Label("assignment");
    GenerateLabelDefinition(assignment_label);

    TopScope()->DeclareLabel(context, kBreakLabelName, exit_label);
    TopScope()->DeclareLabel(context, kContinueLabelName, assignment_label);

    std::vector<Label*> labels = {body_label, exit_label};
    auto context_vector = {context->statementBlock()};
    if (GenerateExpressionBranch(context->expression(), labels, context_vector,
                                 assignment_label)) {
      ScopedIndent indent(*this);
      GenerateLabelBind(assignment_label);
      context->assignment()->accept(this);
      GenerateLabelGoto(header_label);
    }

    GenerateLabelBind(exit_label);
    return GetTypeOracle().GetVoidType();
  }

  antlrcpp::Any visitForOfRange(
      CodeStubAssemblerParser::ForOfRangeContext* context) override {
    VisitResult begin(GetTypeOracle().GetVoidType(), "");
    VisitResult end(GetTypeOracle().GetVoidType(), "");
    if (context->rangeSpecifier() != nullptr) {
      if (context->rangeSpecifier()->begin != nullptr) {
        begin = context->rangeSpecifier()->begin->accept(this);
      }
      if (context->rangeSpecifier()->end != nullptr) {
        end = context->rangeSpecifier()->end->accept(this);
      }
    }
    return VisitResultPair(begin, end);
  }

  antlrcpp::Any visitVariableDeclaration(
      CodeStubAssemblerParser::VariableDeclarationContext* context) override {
    std::string variable_name = context->IDENTIFIER()->getSymbol()->getText();
    Variable* variable = Variable::cast(LookupValue(context, variable_name));
    variable->Declare();
    return variable;
  }

  antlrcpp::Any visitForOfLoop(
      CodeStubAssemblerParser::ForOfLoopContext* context) override;

  void GenerateImplementation(const std::string& dir, Module* module) {
    std::string new_source(module->source());
    std::string source_file_name =
        dir + "/builtins-" + module->name() + "-from-dsl-gen.cc";
    ReplaceFileContentsIfDifferent(source_file_name, new_source);
    std::string new_header(module->header());
    std::string header_file_name =
        dir + "/builtins-" + module->name() + "-from-dsl-gen.h";
    ReplaceFileContentsIfDifferent(header_file_name, new_header);
  }

 private:
  std::string GetBaseAssemblerName(Module* module) {
    std::string assembler_name(CamelifyString(module->name()) +
                               "BuiltinsAssembler");
    return assembler_name;
  }

  std::string GetDSLAssemblerName(Module* module) {
    std::string assembler_name(CamelifyString(module->name()) +
                               "BuiltinsFromDSLAssembler");
    return assembler_name;
  }

  void GenerateIndent() {
    for (size_t i = 0; i <= indent_; ++i) {
      source_out() << "  ";
    }
  }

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

  void GenerateChangedVarsFromControlSplit(antlr4::ParserRuleContext* context) {
    const std::set<const Variable*>& changed_vars =
        global_context_.GetControlSplitChangedVariables(context);
    source_out() << "{";
    bool first = true;
    for (auto v : changed_vars) {
      if (first) {
        first = false;
      } else {
        source_out() << ", ";
      }
      source_out() << "&" << v->value();
    }
    source_out() << "}";
  }

  Type GetCommonType(antlr4::ParserRuleContext* context, Type left,
                     Type right) {
    Type common_type = GetTypeOracle().GetVoidType();
    if (GetTypeOracle().IsAssignableFrom(left, right)) {
      common_type = left;
    } else if (GetTypeOracle().IsAssignableFrom(right, left)) {
      common_type = right;
    } else {
      std::stringstream s;
      s << "illegal combination of types " << left << " and " << right << " at "
        << global_context_.sourceFileAndLineNumber(context);
      ReportError(s.str());
    }
    return common_type;
  }

  VisitResult GenerateCopy(const VisitResult& to_copy) {
    std::string temp = GenerateNewTempVariable(to_copy.type());
    source_out() << to_copy.variable() << ";" << std::endl;
    GenerateIndent();
    source_out() << "USE(" << temp << ");" << std::endl;
    return VisitResult(to_copy.type(), temp);
  }

  VisitResult GenerateFetchFromLocation(const LocationReference& reference) {
    CodeStubAssemblerParser::LocationExpressionContext* locationExpression =
        reference.expression;
    if (locationExpression->locationExpression() == nullptr) {
      Value* value = reference.value;
      return VisitResult(
          {value->type(),
           value->value() + (value->IsVariable() ? "_ptr->value()" : "")});
    } else if (locationExpression->IDENTIFIER() != nullptr) {
      VisitResultVector parameters({reference.base});
      std::string field_name =
          locationExpression->IDENTIFIER()->getSymbol()->getText();
      return GenerateOperation(locationExpression,
                               std::string(".") + field_name, parameters);
    } else {
      VisitResultVector parameters({reference.base, reference.index});
      return GenerateOperation(locationExpression, "[]", parameters);
    }
  }

  void GenerateAssignToLocation(const LocationReference& reference,
                                VisitResult assignment_value) {
    CodeStubAssemblerParser::LocationExpressionContext* locationExpression =
        reference.expression;
    if (locationExpression->locationExpression() == nullptr) {
      Value* value = reference.value;
      VisitResult assignment_result = GenerateImplicitCasts(
          locationExpression, value->type(), assignment_value.type(),
          assignment_value.variable());
      if (!value->IsVariable()) {
        std::stringstream s;
        s << "value " << value->value()
          << "is not a variable that can be assigned to at "
          << global_context_.sourceFileAndLineNumber(locationExpression);
        ReportError(s.str());
      }
      GenerateIndent();
      source_out() << "*" << value->value()
                   << "_ptr = " << assignment_result.variable() << ";"
                   << std::endl;
    } else if (locationExpression->IDENTIFIER() != nullptr) {
      std::string field_name =
          locationExpression->IDENTIFIER()->getSymbol()->getText();
      VisitResultVector parameters({reference.base, assignment_value});
      GenerateOperation(locationExpression, std::string(".") + field_name + "=",
                        parameters);
    } else {
      VisitResultVector parameters(
          {reference.base, reference.index, assignment_value});
      GenerateOperation(locationExpression, "[]=", parameters);
    }
  }

  VisitResult GenerateVariableDeclaration(antlr4::ParserRuleContext* context,
                                          const Variable* variable,
                                          VisitResult* initialization) {
    GenerateIndent();
    source_out() << "TVARIABLE(";
    source_out() << variable->type().GetGeneratedTNodeTypeName();
    source_out() << ", " << variable->value() << ");" << std::endl;
    if (initialization != nullptr) {
      VisitResult result = GenerateImplicitCasts(context, variable->type(),
                                                 initialization->type(),
                                                 initialization->variable());
      GenerateIndent();
      source_out() << variable->value() << " = " << result.variable() << ";"
                   << std::endl;
    }
    GenerateIndent();
    source_out() << "auto " << variable->value() << "_ptr = &"
                 << variable->value() << ";" << std::endl;
    GenerateIndent();
    source_out() << "USE(" << variable->value() << "_ptr);" << std::endl;
    return {variable->type(), variable->value()};
  }

  void GenerateParameter(antlr4::ParserRuleContext* context,
                         const std::string& parameter_name) {
    const Value* val = LookupValue(context, parameter_name);
    std::string var = val->value();
    if (val->type().Is(CONTEXT_TYPE_STRING)) {
      GenerateIndent();
      source_out() << "TNode<Context> " << var << " = UncheckedCast<Context>(";
      const char* parameter_selector =
          (global_context_.GetCurrentCallable()->IsBuiltin() &&
           Builtin::cast(global_context_.GetCurrentCallable())->IsJavaScript())
              ? "BuiltinDescriptor::kContext"
              : "Descriptor::kContext";
      source_out() << "Parameter(" << parameter_selector << "));" << std::endl;
    } else if (val->type() == GetTypeOracle().GetObjectType()) {
      GenerateIndent();
      source_out() << "TNode<Object> " << var
                   << " = UncheckedCast<Object>(Parameter(Descriptor::k"
                   << CamelifyString(parameter_name) << "));" << std::endl;
    } else {
      GenerateIndent();
      source_out() << "Node* " << var << " = Parameter(Descriptor::k"
                   << CamelifyString(parameter_name) << ");" << std::endl;
    }
    GenerateIndent();
    source_out() << "USE(" << var << ");" << std::endl;
  }

  void GenerateParameterList(antlr4::ParserRuleContext* context,
                             const ParameterList& list) {
    for (auto p : list.names_) {
      GenerateParameter(context, p);
    }
  }

  VisitResult GenerateCall(antlr4::ParserRuleContext* context,
                           const std::string& callable_name,
                           const VisitResultVector& parameters) {
    TypeVector parameter_types(parameters.GetTypeVector());
    Callable* callable = LookupCall(context, callable_name, parameter_types);
    Type result_type = callable->signature().return_type;

    size_t caller_size = parameters.size();
    size_t callee_size = callable->signature().parameter_types.size();
    if (caller_size != callee_size) {
      std::stringstream stream;
      stream << "parameter count mismatch calling " << *callable
             << ": expected " << std::to_string(callee_size) << ", found "
             << std::to_string(caller_size);
      ReportError(stream.str());
    }

    std::vector<std::string> variables;
    for (size_t current = 0; current < parameters.size(); ++current) {
      VisitResult result = GenerateImplicitCasts(
          context, callable->signature().parameter_types[current],
          parameters[current].type(), parameters[current].variable());
      variables.push_back(result.variable());
    }

    std::string result_variable_name;
    if (result_type == GetTypeOracle().GetVoidType() ||
        result_type == GetTypeOracle().GetNeverType()) {
      GenerateIndent();
    } else {
      result_variable_name = GenerateNewTempVariable(result_type);
      source_out() << "UncheckedCast<";
      source_out() << result_type.GetGeneratedTNodeTypeName();
      source_out() << ">(";
    }
    if (callable->IsBuiltin()) {
      source_out() << "CallBuiltin(Builtins::k" << callable->name() << ", ";
    } else if (callable->IsMacro()) {
      source_out() << callable->name() << "(";
    } else if (callable->IsRuntime()) {
      source_out() << "CallRuntime(Runtime::k" << callable->name() << ", ";
    } else {
      UNREACHABLE();
    }
    if (global_context_.verbose()) {
      std::cout << "generating code for call to " << callable_name << " at "
                << global_context_.sourceFileAndLineNumber(context)
                << std::endl;
    }

    size_t total_parameters = 0;
    for (size_t i = 0; i < parameters.size(); ++i) {
      if (total_parameters++ != 0) {
        source_out() << ", ";
      }
      source_out() << variables[i];
    }

    size_t exception_count = callable->full_signature().exceptions.size();
    for (size_t i = 0; i < exception_count; ++i) {
      if (total_parameters++ != 0) {
        source_out() << ", ";
      }
      std::string exception = callable->full_signature().exceptions[i];
      if (!IsValueDeclared(context, exception)) {
        std::stringstream s;
        s << "Exception \"" << exception << "\" thrown by " << callable_name
          << " is not caught or rethrown by "
          << global_context_.GetCurrentCallable()->name() << " at "
          << global_context_.sourceFileAndLineNumber(context);
        ReportError(s.str());
      }
      Value* value = LookupValue(context, exception);
      if (!value->IsLabel()) {
        std::stringstream s;
        s << "Exception \"" << exception << "\" thrown by " << callable_name
          << " is aliased by a non-Exception at "
          << global_context_.sourceFileAndLineNumber(context);
        ReportError(s.str());
      }
      Label* label = Label::cast(value);
      label->MarkUsed();
      source_out() << value->value();
    }

    if (global_context_.verbose()) {
      std::cout << "finished generating code for call to " << callable_name
                << " at " << global_context_.sourceFileAndLineNumber(context)
                << std::endl;
    }
    if (result_type != GetTypeOracle().GetVoidType() &&
        result_type != GetTypeOracle().GetNeverType()) {
      source_out() << ")";
    }
    source_out() << ");" << std::endl;
    return VisitResult(result_type, result_variable_name);
  }

  bool GenerateLabeledStatementBlocks(
      std::vector<CodeStubAssemblerParser::StatementBlockContext*>::
          const_iterator block_iterator,
      std::vector<CodeStubAssemblerParser::StatementBlockContext*>::
          const_iterator end_iterator,
      const std::vector<Label*>& statement_labels, Label* merge_label) {
    bool live = false;
    auto label_iterator = statement_labels.begin();
    while (block_iterator != end_iterator) {
      GenerateLabelBind(*label_iterator++);
      if ((*block_iterator++)->accept(this).as<Type>().IsNever()) {
        continue;
      }
      GenerateLabelGoto(merge_label);
      live = true;
    }
    return live;
  }

  void GenerateBranch(const VisitResult& condition, Label* true_label,
                      Label* false_label) {
    GenerateIndent();
    source_out() << "Branch(" << condition.variable() << ", "
                 << true_label->value() << ", " << false_label->value() << ");"
                 << std::endl;
  }

  bool GenerateExpressionBranch(
      antlr4::ParserRuleContext* expression,
      const std::vector<Label*>& statement_labels,
      const std::vector<CodeStubAssemblerParser::StatementBlockContext*>&
          statement_blocks,
      Label* merge_label) {
    // Activate a new scope to define True/False catch labels
    Scope::Activator s(global_context_, expression);

    VisitResult expression_result = expression->accept(this);
    if (expression_result.type() == GetTypeOracle().GetBitType()) {
      GenerateBranch(expression_result, statement_labels[0],
                     statement_labels[1]);
    } else {
      assert(expression_result.type() == GetTypeOracle().GetNeverType());
    }

    return GenerateLabeledStatementBlocks(statement_blocks.begin(),
                                          statement_blocks.end(),
                                          statement_labels, merge_label);
  }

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
            return GenerateCall(context, handler.macro_name, parameters);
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
    source_out() << "" << type.GetGeneratedTypeName() << " " << temp << " = ";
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
