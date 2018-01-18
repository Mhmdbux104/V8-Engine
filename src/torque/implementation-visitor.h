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

class VisitResult {
 public:
  VisitResult() {}
  VisitResult(Type type, const std::string& variable)
      : type_(type), variable_(variable) {}
  Type type() const { return type_; }
  const std::string& variable() const { return variable_; }

 private:
  Type type_;
  std::string variable_;
};

typedef std::pair<VisitResult, VisitResult> VisitResultPair;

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
          context) override {
    VisitResult variable_result = context->variableDeclaration()->accept(this);
    if (context->expression()) {
      VisitResult expression_result = context->expression()->accept(this);
      GenerateVariableDeclaration(context, variable_result, &expression_result);
    } else {
      GenerateVariableDeclaration(context, variable_result, nullptr);
    }
    return GetTypeOracle().GetVoidType();
  }

  void GenerateVariableDeclaration(antlr4::ParserRuleContext* context,
                                   VisitResult variable,
                                   VisitResult* initialization) {
    GenerateIndent();
    source_out() << "TVARIABLE(";
    source_out() << variable.type().GetGeneratedTNodeTypeName();
    source_out() << ", " << variable.variable() << ");" << std::endl;
    if (initialization != nullptr) {
      VisitResult result = GenerateTypedAssignment(context, variable.type(),
                                                   initialization->type(),
                                                   initialization->variable());
      GenerateIndent();
      source_out() << variable.variable() << " = " << result.variable() << ";"
                   << std::endl;
    }
    GenerateIndent();
    source_out() << "auto " << variable.variable() << "_ptr = &"
                 << variable.variable() << ";" << std::endl;
    GenerateIndent();
    source_out() << "USE(" << variable.variable() << "_ptr);" << std::endl;
  }

  antlrcpp::Any visitHelperCallStatement(
      CodeStubAssemblerParser::HelperCallStatementContext* context) override {
    VisitResult result =
        FileVisitor::visitHelperCallStatement(context).as<VisitResult>();
    if (!result.type().IsVoidOrNever()) {
      GenerateIndent();
      source_out() << "USE(" << result.variable() << ");" << std::endl;
    }
    return result.type();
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
    for (auto p : *list.names) {
      GenerateParameter(context, p);
    }
  }

  VisitResult GenerateCall(antlr4::ParserRuleContext* context,
                           const std::string& callable_name,
                           const std::vector<VisitResult>& parameters) {
    TypeList signature_type_list;
    signature_type_list.types = new TypeVector();
    for (auto param : parameters) {
      signature_type_list.types->push_back(param.type());
    }

    Callable* callable =
        LookupCall(context, callable_name, signature_type_list);
    Type result_type = callable->signature().return_type;

    size_t caller_size = parameters.size();
    size_t callee_size = callable->signature().parameter_types.types->size();
    size_t exception_count =
        callable->full_signature().exceptions == nullptr
            ? 0
            : callable->full_signature().exceptions->size();
    if (caller_size + exception_count != callee_size) {
      std::stringstream stream;
      stream << "parameter count mismatch calling " << *callable
             << ": expected " << std::to_string(callee_size) << ", found "
             << std::to_string(caller_size);
      ReportError(stream.str());
    }

    std::vector<std::string> variables;
    for (size_t current = 0; current < parameters.size(); ++current) {
      VisitResult result = GenerateTypedAssignment(
          context, (*callable->signature().parameter_types.types)[current],
          parameters[current].type(), parameters[current].variable());
      variables.push_back(result.variable());
    }

    std::string result_variable_name;
    if (result_type == GetTypeOracle().GetBranchType() ||
        result_type == GetTypeOracle().GetVoidType() ||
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

    for (size_t i = 0; i < exception_count; ++i) {
      if (total_parameters++ != 0) {
        source_out() << ", ";
      }
      std::string exception = (*callable->full_signature().exceptions)[i];
      const Value* value = LookupValue(context, exception);
      if (!value->IsLabel()) {
        std::stringstream s;
        s << "Exception \"" << exception << "\" thrown by " << callable_name
          << " is aliased by a non-Exception at "
          << global_context_.sourceFileAndLineNumber(context);
        ReportError(s.str());
      }
      source_out() << value->value();
    }

    if (global_context_.verbose()) {
      std::cout << "finished generating code for call to " << callable_name
                << " at " << global_context_.sourceFileAndLineNumber(context)
                << std::endl;
    }
    if (result_type != GetTypeOracle().GetBranchType()) {
      if (result_type != GetTypeOracle().GetVoidType() &&
          result_type != GetTypeOracle().GetNeverType()) {
        source_out() << ")";
      }
      source_out() << ");" << std::endl;
    }
    return VisitResult(result_type, result_variable_name);
  }

  antlrcpp::Any visitHelperCall(
      CodeStubAssemblerParser::HelperCallContext* context) override {
    if (context->MIN() != nullptr || context->MAX()) {
      std::string op = context->MIN() != nullptr
                           ? context->MIN()->getSymbol()->getText()
                           : context->MAX()->getSymbol()->getText();
      if (context->argumentList()->argument().size() != 2) {
        std::stringstream s;
        s << "min and max operators must have exactly 2 parameter at "
          << global_context_.sourceFileAndLineNumber(context);
        ReportError(s.str());
      }
      VisitResult left = context->argumentList()->argument()[0]->accept(this);
      VisitResult right = context->argumentList()->argument()[1]->accept(this);
      std::vector<VisitResult> parameters({left, right});
      return GenerateOperation(context, op, parameters);
    } else {
      std::string callable_name = context->IDENTIFIER()->getSymbol()->getText();
      std::vector<VisitResult> param_results;
      for (auto arg : context->argumentList()->argument()) {
        VisitResult arg_result = arg->accept(this);
        param_results.push_back(arg_result);
      }
      return GenerateCall(context, callable_name, param_results);
    }
  }

  antlrcpp::Any visitAssignmentExpression(
      CodeStubAssemblerParser::AssignmentExpressionContext* context) override {
    return context->conditionalExpression()->accept(this);
  }

  antlrcpp::Any visitConditionalExpression(
      CodeStubAssemblerParser::ConditionalExpressionContext* context) override {
    if (context->assignmentExpression().size() != 0) {
      int label_number = global_context_.GetNextLabelNumber();
      std::string label_true("label_true");
      label_true += std::to_string(label_number);
      std::string label_false("label_false");
      label_false += std::to_string(label_number);
      std::string label_done("label_done");
      label_done += std::to_string(label_number);

      std::string merge_variable = NewTempVariable();
      std::string f1 = NewTempVariable();
      std::string f2 = NewTempVariable();

      VisitResult left, right;

      GenerateIndent();
      source_out() << "auto " << f1 << " = [=]() ";
      {
        ScopedIndent indent(*this, false);
        source_out() << std::endl;
        left = context->assignmentExpression()[0]->accept(this);
        GenerateIndent();
        source_out() << "return " << left.variable() << ";" << std::endl;
      }
      source_out() << ";" << std::endl;
      GenerateIndent();
      source_out() << "auto " << f2 << " = [=]() ";
      {
        ScopedIndent indent(*this, false);
        source_out() << std::endl;
        right = context->assignmentExpression()[1]->accept(this);
        GenerateIndent();
        source_out() << "return " << right.variable() << ";" << std::endl;
      }
      source_out() << ";" << std::endl;

      Type common_type = GetCommonType(context, left.type(), right.type());
      GenerateIndent();
      source_out() << "TVARIABLE(";
      source_out() << common_type.GetGeneratedTNodeTypeName();
      source_out() << ", " << merge_variable << ");" << std::endl;
      GenerateIndent();
      source_out() << "auto " << merge_variable << "_ptr = &" << merge_variable
                   << ";" << std::endl;
      GenerateIndent();
      source_out() << "USE(" << merge_variable << "_ptr);" << std::endl;

      GenerateIndent();
      source_out() << "Label " << label_true << "(this);" << std::endl;
      GenerateIndent();
      source_out() << "Label " << label_false << "(this);" << std::endl;
      GenerateIndent();
      source_out() << "Label " << label_done << "(this";

      source_out() << ");" << std::endl;

      VisitResult expression_result =
          context->logicalORExpression()->accept(this);
      if (expression_result.type() == GetTypeOracle().GetBranchType()) {
        source_out() << ", &" << label_true << ", &" << label_false << ");"
                     << std::endl;
      } else {
        GenerateIndent();
        source_out() << "Branch(" << expression_result.variable();
        source_out() << ", &" << label_true << ", &" << label_false << ");"
                     << std::endl;
      }

      GenerateIndent();
      source_out() << "BIND(&" << label_true << ");" << std::endl;
      GenerateIndent();
      source_out() << merge_variable << " = " << f1 << "();" << std::endl;
      GenerateIndent();
      source_out() << "Goto(&" << label_done << ");" << std::endl;

      GenerateIndent();
      source_out() << "BIND(&" << label_false << ");" << std::endl;
      GenerateIndent();
      source_out() << merge_variable << " = " << f2 << "();" << std::endl;
      GenerateIndent();
      source_out() << "Goto(&" << label_done << ");" << std::endl;
      GenerateIndent();
      source_out() << "BIND(&" << label_done << ");" << std::endl;

      return VisitResult(common_type, merge_variable + "_ptr->value()");
    } else {
      return context->logicalORExpression()->accept(this);
    }
  }

  antlrcpp::Any visitLogicalORExpression(
      CodeStubAssemblerParser::LogicalORExpressionContext* context) override {
    return context->logicalANDExpression()->accept(this);
  }

  antlrcpp::Any visitLogicalANDExpression(
      CodeStubAssemblerParser::LogicalANDExpressionContext* context) override {
    return context->bitwiseORExpression()->accept(this);
  }

  antlrcpp::Any visitBitwiseORExpression(
      CodeStubAssemblerParser::BitwiseORExpressionContext* context) override {
    return context->bitwiseXORExpression()->accept(this);
  }

  antlrcpp::Any visitBitwiseXORExpression(
      CodeStubAssemblerParser::BitwiseXORExpressionContext* context) override {
    return context->bitwiseANDExpression()->accept(this);
  }

  antlrcpp::Any visitBitwiseANDExpression(
      CodeStubAssemblerParser::BitwiseANDExpressionContext* context) override {
    return context->equalityExpression()->accept(this);
  }

  antlrcpp::Any visitEqualityExpression(
      CodeStubAssemblerParser::EqualityExpressionContext* context) override {
    if (context->op != nullptr) {
      VisitResult left = context->equalityExpression()->accept(this);
      VisitResult right = context->relationalExpression()->accept(this);
      std::vector<VisitResult> parameters({left, right});
      return GenerateOperation(context, context->op->getText(), parameters);
    } else {
      return context->relationalExpression()->accept(this);
    }
  }

  antlrcpp::Any visitRelationalExpression(
      CodeStubAssemblerParser::RelationalExpressionContext* context) override {
    if (context->op != nullptr) {
      VisitResult left = context->relationalExpression()->accept(this);
      VisitResult right = context->shiftExpression()->accept(this);
      std::vector<VisitResult> parameters({left, right});
      return GenerateOperation(context, context->op->getText(), parameters);
    } else {
      return context->shiftExpression()->accept(this);
    }
  }

  antlrcpp::Any visitShiftExpression(
      CodeStubAssemblerParser::ShiftExpressionContext* context) override {
    return context->additiveExpression()->accept(this);
  }

  antlrcpp::Any visitAdditiveExpression(
      CodeStubAssemblerParser::AdditiveExpressionContext* context) override {
    if (context->op != nullptr) {
      VisitResult left = context->additiveExpression()->accept(this);
      VisitResult right = context->multiplicativeExpression()->accept(this);
      std::vector<VisitResult> parameters({left, right});
      return GenerateOperation(context, context->op->getText(), parameters);
    } else {
      return context->multiplicativeExpression()->accept(this);
    }
  }

  antlrcpp::Any visitMultiplicativeExpression(
      CodeStubAssemblerParser::MultiplicativeExpressionContext* context)
      override {
    return context->unaryExpression()->accept(this);
  }

  antlrcpp::Any visitUnaryExpression(
      CodeStubAssemblerParser::UnaryExpressionContext* context) override {
    return context->arrayAccess()->accept(this);
  }

  antlrcpp::Any visitArrayAccess(
      CodeStubAssemblerParser::ArrayAccessContext* context) override {
    if (context->arrayAccess() != nullptr) {
      VisitResult array = context->arrayAccess()->accept(this);
      VisitResult index = context->fieldAccess()->accept(this);
      std::vector<VisitResult> parameters({array, index});
      return GenerateOperation(context, "[]", parameters);
    } else {
      return context->fieldAccess()->accept(this);
    }
  }

  antlrcpp::Any visitFieldAccess(
      CodeStubAssemblerParser::FieldAccessContext* context) override {
    if (context->IDENTIFIER() != nullptr) {
      VisitResult object = context->primaryExpression()->accept(this);
      std::vector<VisitResult> parameters({object});
      return GenerateOperation(
          context, "." + context->IDENTIFIER()->getSymbol()->getText(),
          parameters);
    } else {
      return context->primaryExpression()->accept(this);
    }
  }

  antlrcpp::Any visitPrimaryExpression(
      CodeStubAssemblerParser::PrimaryExpressionContext* context) override {
    if (context->IDENTIFIER() != nullptr) {
      std::string value_name = context->IDENTIFIER()->getSymbol()->getText();
      const Value* value = LookupValue(context, value_name);
      std::string value_string = value->value();
      if (value->IsLabel()) {
        std::stringstream s;
        s << "cannot use the Exception \"" << value_name
          << "\" as an expression at "
          << global_context_.sourceFileAndLineNumber(context);
        ReportError(s.str());
      } else if (value->IsVariable()) {
        value_string += "_ptr->value()";
      }
      return VisitResult(value->type(), value_string);
    } else if (context->CAST_KEYWORD() != nullptr) {
      VisitResult expression_result = context->expression()->accept(this);
      Type casted_type = context->type()->accept(this);
      std::vector<VisitResult> parameters({expression_result});
      return GenerateOperation(context, "cast<>", parameters, &casted_type);
    } else if (context->expression() != nullptr) {
      return context->expression()->accept(this);
    } else if (context->helperCall() != nullptr) {
      return context->helperCall()->accept(this);
    } else if (context->DECIMAL_LITERAL() != nullptr) {
      const std::string& decimal_string =
          context->DECIMAL_LITERAL()->getSymbol()->getText();
      double d = std::stod(decimal_string.c_str());
      int32_t i = static_cast<int32_t>(d);
      Type result_type = GetTypeOracle().GetType(CONST_FLOAT64_TYPE_STRING);
      if (i == d) {
        if (Internals::IsValidSmi(i)) {
          if (sizeof(void*) == sizeof(double)) {
            result_type = GetTypeOracle().GetType(CONST_INT32_TYPE_STRING);
          } else {
            result_type = GetTypeOracle().GetType(CONST_INT31_TYPE_STRING);
          }
        }
      }
      std::string temp = GenerateNewTempVariable(result_type);
      source_out() << decimal_string << ";" << std::endl;
      return VisitResult(result_type, temp);
    } else if (context->STRING_LITERAL() != nullptr) {
      std::string temp =
          GenerateNewTempVariable(GetTypeOracle().GetStringType());
      source_out()
          << "HeapConstant(isolate()->factory()->NewStringFromAsciiChecked(";
      source_out() << context->STRING_LITERAL()->getSymbol()->getText();
      source_out() << "));" << std::endl;
      return VisitResult(GetTypeOracle().GetStringType(), temp);
    } else {
      assert(false);
    }
    return VisitResult(GetTypeOracle().GetVoidType(), "<<unknown>>");
  }

  antlrcpp::Any visitAssignment(
      CodeStubAssemblerParser::AssignmentContext* context) override {
    std::string value_name = context->IDENTIFIER()->getSymbol()->getText();
    const Value* value = LookupValue(context, value_name);
    if (!value->IsVariable()) {
      std::stringstream s;
      s << "left hand side of assignment (" << value_name
        << ") must be variable at "
        << global_context_.sourceFileAndLineNumber(context);
      ReportError(s.str());
    }
    const Variable* variable = Variable::cast(value);
    VisitResult expression_result = context->expression()->accept(this);
    Type variable_type = variable->type();
    VisitResult assignment_result = GenerateTypedAssignment(
        context, variable_type, expression_result.type(),
        expression_result.variable());
    GenerateIndent();
    source_out() << "*" << variable->value()
                 << "_ptr = " << assignment_result.variable();
    source_out() << ";" << std::endl;
    return GetTypeOracle().GetVoidType();
  }

  antlrcpp::Any visitTryCatch(
      CodeStubAssemblerParser::TryCatchContext* context) override;

  antlrcpp::Any visitStatementList(
      CodeStubAssemblerParser::StatementListContext* context) override {
    Type result = GetTypeOracle().GetVoidType();
    for (auto s : context->statement()) {
      if (result == GetTypeOracle().GetNeverType()) {
        std::stringstream stream;
        stream << "statement after non-returning statement at "
               << global_context_.sourceFileAndLineNumber(s);
        ReportError(stream.str());
      }
      auto statement_result = s->accept(this);
      assert(statement_result.is<Type>());
      Type type = statement_result;
      if (type == GetTypeOracle().GetNeverType()) {
        result = GetTypeOracle().GetNeverType();
      }
    }
    return result;
  }

  antlrcpp::Any visitReturnStatement(
      CodeStubAssemblerParser::ReturnStatementContext* context) override;

  virtual antlrcpp::Any visitExceptionReference(
      CodeStubAssemblerParser::ExceptionReferenceContext* context) override;

  virtual antlrcpp::Any visitThrowStatement(
      CodeStubAssemblerParser::ThrowStatementContext* context) override;

  antlrcpp::Any visitIfStatement(
      CodeStubAssemblerParser::IfStatementContext* context) override {
    int label_number = global_context_.GetNextLabelNumber();
    std::string label_true("label_true");
    label_true += std::to_string(label_number);
    std::string label_false("label_false");
    label_false += std::to_string(label_number);
    std::string label_done("label_done");
    label_done += std::to_string(label_number);

    bool has_else = context->statementBlock().size() == 2;
    GenerateIndent();
    source_out() << "Label " << label_true << "(this);" << std::endl;
    if (has_else) {
      GenerateIndent();
      source_out() << "Label " << label_false << "(this);" << std::endl;
    }
    GenerateIndent();
    source_out() << "Label " << label_done << "(this, ";
    OutputChangedVarsFromControlSplit(context);
    source_out() << ");" << std::endl;
    VisitResult expression_result = context->expression()->accept(this);
    if (expression_result.type() != GetTypeOracle().GetBranchType() &&
        expression_result.type() != GetTypeOracle().GetBitType()) {
      std::stringstream s;
      s << "illegal expresion type " << expression_result.type()
        << " used for if expression at "
        << global_context_.sourceFileAndLineNumber(context);
      ReportError(s.str());
    }
    if (expression_result.type() == GetTypeOracle().GetBranchType()) {
      std::string branch_false_label = has_else ? label_false : label_done;
      source_out() << ", &" << label_true << ", &" << branch_false_label << ");"
                   << std::endl;
    } else {
      GenerateIndent();
      source_out() << "Branch(" << expression_result.variable();
      source_out() << ", &" << label_true << ", &"
                   << (has_else ? label_false : label_done) << ");"
                   << std::endl;
    }

    Type left_live = GetTypeOracle().GetVoidType();
    Type right_live = GetTypeOracle().GetVoidType();
    {
      GenerateIndent();
      source_out() << "BIND(&" << label_true << ");" << std::endl;
      ScopedIndent indent(*this);
      left_live = context->statementBlock()[0]->accept(this);
      if (left_live == GetTypeOracle().GetVoidType()) {
        GenerateIndent();
        source_out() << "Goto(&" << label_done << ");" << std::endl;
      }
    }

    if (has_else) {
      ScopedIndent indent(*this);
      GenerateIndent();
      source_out() << "BIND(&" << label_false << ");" << std::endl;
      right_live = context->statementBlock()[1]->accept(this);
      if (right_live == GetTypeOracle().GetVoidType()) {
        GenerateIndent();
        source_out() << "Goto(&" << label_done << ");" << std::endl;
      }
    }
    bool done_reachable = (left_live == GetTypeOracle().GetVoidType() ||
                           right_live == GetTypeOracle().GetVoidType());

    if (done_reachable) {
      GenerateIndent();
      source_out() << "BIND(&" << label_done << ");" << std::endl;
    }

    return done_reachable ? GetTypeOracle().GetVoidType()
                          : GetTypeOracle().GetNeverType();
  }

  antlrcpp::Any visitWhileLoop(
      CodeStubAssemblerParser::WhileLoopContext* context) override {
    int label_number = global_context_.GetNextLabelNumber();
    std::string label_header("label_header");
    label_header += std::to_string(label_number);
    std::string label_body("label_body");
    label_body += std::to_string(label_number);
    std::string label_exit("label_exit");
    label_exit += std::to_string(label_number);
    GenerateIndent();
    source_out() << "Label " << label_header << "(this, ";
    OutputChangedVarsFromControlSplit(context);
    source_out() << ");" << std::endl;
    GenerateIndent();
    source_out() << "Label " << label_body << "(this);" << std::endl;
    GenerateIndent();
    source_out() << "Label " << label_exit << "(this);" << std::endl;

    GenerateIndent();
    source_out() << "Goto(&" << label_header << ");" << std::endl;
    GenerateIndent();
    source_out() << "BIND(&" << label_header << ");" << std::endl;
    VisitResult expression_result = context->expression()->accept(this);
    if (expression_result.type() == GetTypeOracle().GetBranchType()) {
      source_out() << ", &" << label_body << ", &" << label_exit << ");"
                   << std::endl;
    } else {
      UNIMPLEMENTED();
    }
    {
      ScopedIndent indent(*this);
      GenerateIndent();
      source_out() << "BIND(&" << label_body << ");" << std::endl;
      context->statementBlock()->accept(this);
      GenerateIndent();
      source_out() << "Goto(&" << label_header << ");" << std::endl;
    }
    GenerateIndent();
    source_out() << "BIND(&" << label_exit << ");" << std::endl;
    return GetTypeOracle().GetVoidType();
  }

  antlrcpp::Any visitForOfRange(
      CodeStubAssemblerParser::ForOfRangeContext* context) override {
    VisitResult begin(GetTypeOracle().GetVoidType(), "");
    VisitResult end(GetTypeOracle().GetVoidType(), "");
    if (context->rangeSpecifier() != nullptr) {
      if (context->rangeSpecifier()->begin != nullptr) {
        begin = context->rangeSpecifier()->begin->accept(this);
        begin =
            GenerateTypedAssignment(context, GetTypeOracle().GetIntPtrType(),
                                    begin.type(), begin.variable());
      }
      if (context->rangeSpecifier()->end != nullptr) {
        end = context->rangeSpecifier()->end->accept(this);
        end = GenerateTypedAssignment(context, GetTypeOracle().GetIntPtrType(),
                                      end.type(), end.variable());
      }
    }
    return VisitResultPair(begin, end);
  }

  antlrcpp::Any visitVariableDeclaration(
      CodeStubAssemblerParser::VariableDeclarationContext* context) override {
    std::string variable_name = context->IDENTIFIER()->getSymbol()->getText();
    const Value* value = LookupValue(context, variable_name);
    return VisitResult(value->type(), value->value());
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

  void OutputChangedVarsFromControlSplit(antlr4::ParserRuleContext* context) {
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

  void GenerateMacroFunctionDeclaration(std::ostream& o,
                                        antlr4::ParserRuleContext* context,
                                        const std::string& macro_prefix,
                                        Macro* macro);

  VisitResult GenerateOperation(antlr4::ParserRuleContext* context,
                                const std::string& operation,
                                const std::vector<VisitResult>& parameters,
                                Type* return_type = nullptr) {
    TypeList parameter_types;
    parameter_types.types = new TypeVector();
    for (auto p : parameters) {
      parameter_types.types->push_back(p.type());
    }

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

  VisitResult GenerateTypedAssignment(antlr4::ParserRuleContext* context,
                                      Type destination_type, Type source_type,
                                      const std::string& source) {
    if (GetTypeOracle().IsImplicitlyConverableFrom(destination_type,
                                                   source_type)) {
      VisitResult result(source_type, source);
      std::vector<VisitResult> parameters({result});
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
