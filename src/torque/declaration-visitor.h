// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_DECLARATION_VISITOR_H_
#define V8_TORQUE_DECLARATION_VISITOR_H_

#include <string>

#include "src/torque/file-visitor.h"
#include "src/torque/global-context.h"
#include "src/torque/scope.h"
#include "src/torque/types.h"
#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

class DeclarationVisitor : public FileVisitor {
 public:
  explicit DeclarationVisitor(GlobalContext& global_context)
      : FileVisitor(global_context) {
    GetTypeOracle().RegisterTypeImpl(EXCEPTION_TYPE_STRING, "Label*", nullptr);
  }

  antlrcpp::Any visitTypeDeclaration(
      CodeStubAssemblerParser::TypeDeclarationContext* context) override {
    std::string impl_name(context->IDENTIFIER()->getSymbol()->getText());
    std::string* parent_class_name_ptr = nullptr;
    std::string generates_class_name(impl_name);
    std::string parent_class_name;
    if (context->extendsDeclaration() != nullptr) {
      parent_class_name =
          context->extendsDeclaration()->IDENTIFIER()->getSymbol()->getText();
      parent_class_name_ptr = &parent_class_name;
    }
    if (context->generatesDeclaration() != nullptr &&
        context->generatesDeclaration()->STRING_LITERAL() != nullptr) {
      generates_class_name = context->generatesDeclaration()
                                 ->STRING_LITERAL()
                                 ->getSymbol()
                                 ->getText();
      generates_class_name =
          generates_class_name.substr(1, generates_class_name.length() - 2);
    }
    GetTypeOracle().RegisterTypeImpl(impl_name, generates_class_name,
                                     parent_class_name_ptr);
    return defaultResult();
  }

  antlrcpp::Any visitExternalBuiltin(
      CodeStubAssemblerParser::ExternalBuiltinContext* context) override {
    std::string builtin_name(context->IDENTIFIER()->getSymbol()->getText());
    if (global_context_.verbose()) {
      std::cout << "found declaration of external builtin " << builtin_name
                << " with signature ";
    }

    FullSignature signature = AcceptFullSignature(
        nullptr, context->typeList(), context->optionalType(), nullptr);

    if (signature.GetParameterTypes().size() == 0 ||
        !signature.GetParameterTypes()[0].Is(CONTEXT_TYPE_STRING)) {
      std::stringstream stream;
      stream << "first parameter to builtin " << builtin_name
             << " is not a context but should be at "
             << global_context_.sourceFileAndLineNumber(context);
      ReportError(stream.str());
    }
    bool java_script = context->JAVASCRIPT() != nullptr;
    bool varargs = context->typeList()->VARARGS() != nullptr;
    if (java_script != varargs) {
      if (java_script) {
        std::stringstream stream;
        stream << "JavaScript builtin " << builtin_name
               << " must have var args at "
               << global_context_.sourceFileAndLineNumber(context);
        ReportError(stream.str());
      } else {
        std::stringstream stream;
        stream << "builtin " << builtin_name
               << " with var args must be a JavaScript builtin at "
               << global_context_.sourceFileAndLineNumber(context);
        ReportError(stream.str());
      }
    }

    TopScope()->DeclareBuiltin(context, builtin_name, java_script, nullptr,
                               signature);
    return defaultResult();
  };

  antlrcpp::Any visitExternalRuntime(
      CodeStubAssemblerParser::ExternalRuntimeContext* context) override {
    std::string runtime_name(context->IDENTIFIER()->getSymbol()->getText());
    if (global_context_.verbose()) {
      std::cout << "found declaration of external runtime " << runtime_name
                << " with signature ";
    }
    Type return_type = GetTypeOracle().GetVoidType();
    if (context->optionalType()->type() != NULL) {
      return_type = context->optionalType()->type()->accept(this).as<Type>();
    }
    TypeVector parameter_types =
        context->typeList()->accept(this).as<TypeVector>();
    if (parameter_types.size() == 0 ||
        !parameter_types[0].Is(CONTEXT_TYPE_STRING)) {
      std::stringstream stream;
      stream << "first parameter to runtime " << runtime_name
             << " is not a context but should be at "
             << global_context_.sourceFileAndLineNumber(context);
      ReportError(stream.str());
    }

    FullSignature signature = {{{return_type, parameter_types}}};
    TopScope()->DeclareRuntime(context, runtime_name, nullptr, signature);
    return defaultResult();
  };

  antlrcpp::Any visitExternalMacro(
      CodeStubAssemblerParser::ExternalMacroContext* context) override {
    std::string macro_name(context->IDENTIFIER()->getSymbol()->getText());
    if (global_context_.verbose()) {
      std::cout << "found declaration of external macro " << macro_name
                << " with signature ";
    }

    FullSignature signature =
        AcceptFullSignature(nullptr, context->typeList(),
                            context->optionalType(), context->optionalThrows());

    TopScope()->DeclareMacro(context, macro_name, nullptr, signature);
    std::string op;
    if (context->STRING_LITERAL() != nullptr) {
      OperationHandler handler({macro_name, signature.GetParameterTypes(),
                                signature.GetReturnType()});
      op = context->STRING_LITERAL()->getSymbol()->getText();
      op = op.substr(1, op.length() - 2);
      auto i = global_context_.op_handlers_.find(op);
      if (i == global_context_.op_handlers_.end()) {
        global_context_.op_handlers_[op] = std::vector<OperationHandler>();
        i = global_context_.op_handlers_.find(op);
      }
      i->second.push_back(handler);
    }

    if (context->IMPLICIT() != nullptr) {
      if (op != "cast<>") {
        std::stringstream s;
        s << "implicit can only be used with cast<> operator at "
          << global_context_.sourceFileAndLineNumber(context) << std::endl;
        ReportError(s.str());
      }

      const TypeVector& parameter_types = signature.GetParameterTypes();
      if (parameter_types.size() != 1) {
        std::stringstream s;
        s << "implicit cast operators doesn't only have a single parameter at "
          << global_context_.sourceFileAndLineNumber(context) << std::endl;
        ReportError(s.str());
      }
      GetTypeOracle().RegisterImplicitConversion(signature.GetReturnType(),
                                                 parameter_types[0]);
    }

    return defaultResult();
  };

  antlrcpp::Any visitBuiltinDeclaration(
      CodeStubAssemblerParser::BuiltinDeclarationContext* context) override;

  antlrcpp::Any visitMacroDeclaration(
      CodeStubAssemblerParser::MacroDeclarationContext* context) override;

  antlrcpp::Any visitReturnStatement(
      CodeStubAssemblerParser::ReturnStatementContext* context) override;

  antlrcpp::Any visitTypeList(
      CodeStubAssemblerParser::TypeListContext* context) override {
    auto result_untyped = FileVisitor::visitTypeList(context);
    TypeVector result;
    if (!result_untyped.isNull()) {
      if (result_untyped.is<Type>()) {
        result.push_back(result_untyped.as<Type>());
      } else {
        result = result_untyped.as<TypeVector>();
      }
    }
    return result;
  }

  antlrcpp::Any visitVariableDeclaration(
      CodeStubAssemblerParser::VariableDeclarationContext* context) override {
    std::string variable_name = context->IDENTIFIER()->getSymbol()->getText();
    Type type = context->type()->accept(this).as<Type>();
    TopScope()->DeclareVariable(context, variable_name, type);
    if (global_context_.verbose()) {
      std::cout << "declared variable " << variable_name << " with type "
                << type << std::endl;
    }
    return defaultResult();
  }

  antlrcpp::Any visitVariableDeclarationWithInitialization(
      CodeStubAssemblerParser::VariableDeclarationWithInitializationContext*
          context) override {
    context->variableDeclaration()->accept(this);
    if (context->expression() != nullptr) {
      context->expression()->accept(this);
      if (global_context_.verbose()) {
        std::cout << "variable has initialization expression at "
                  << context->expression() << " at "
                  << global_context_.sourceFileAndLineNumber(context)
                  << std::endl;
      }
    }
    return defaultResult();
  }

  antlrcpp::Any visitConstDeclaration(
      CodeStubAssemblerParser::ConstDeclarationContext* context) override {
    std::string constant_name = context->IDENTIFIER()->getSymbol()->getText();
    std::string value = context->STRING_LITERAL()->getSymbol()->getText();
    Type type = context->type()->accept(this);
    TopScope()->DeclareConstant(constant_name, type,
                                value.substr(1, value.length() - 2));
    return defaultResult();
  }

  antlrcpp::Any visitLogicalORExpression(
      CodeStubAssemblerParser::LogicalORExpressionContext* context) override {
    if (context->logicalORExpression() != nullptr) {
      Scope::Activator s(global_context_, context);
      TopScope()->DeclareLabel(context, kFalseExceptionName);
      context->logicalORExpression()->accept(this);
    }
    return context->logicalANDExpression()->accept(this);
  }

  antlrcpp::Any visitLogicalANDExpression(
      CodeStubAssemblerParser::LogicalANDExpressionContext* context) override {
    if (context->logicalANDExpression() != nullptr) {
      Scope::Activator s(global_context_, context);
      TopScope()->DeclareLabel(context, kTrueExceptionName);
      context->logicalANDExpression()->accept(this);
    }
    return context->bitwiseExpression()->accept(this);
  }

  void DeclareExpressionForBranch(antlr4::ParserRuleContext* expression) {
    Scope::Activator s(global_context_, expression);
    TopScope()->DeclareLabel(expression, kTrueExceptionName);
    TopScope()->DeclareLabel(expression, kFalseExceptionName);
    expression->accept(this);
  }

  antlrcpp::Any visitConditionalExpression(
      CodeStubAssemblerParser::ConditionalExpressionContext* context) override {
    if (context->conditionalExpression() != nullptr) {
      DeclareExpressionForBranch(context->conditionalExpression());
      PushControlSplit();
      context->logicalORExpression()[0]->accept(this);
      context->logicalORExpression()[1]->accept(this);
      auto changed_vars = PopControlSplit();
      global_context_.AddControlSplitChangedVariables(context, changed_vars);
    } else {
      context->logicalORExpression()[0]->accept(this);
    }
    return defaultResult();
  }

  antlrcpp::Any visitIfStatement(
      CodeStubAssemblerParser::IfStatementContext* context) override {
    PushControlSplit();
    DeclareExpressionForBranch(context->expression());
    for (auto statement_block : context->statementBlock()) {
      statement_block->accept(this);
    }
    auto changed_vars = PopControlSplit();
    global_context_.AddControlSplitChangedVariables(context, changed_vars);
    return defaultResult();
  }

  antlrcpp::Any visitWhileLoop(
      CodeStubAssemblerParser::WhileLoopContext* context) override {
    Scope::Activator s(global_context_, context);
    DeclareExpressionForBranch(context->expression());
    PushControlSplit();
    context->statementBlock()->accept(this);
    auto changed_vars = PopControlSplit();
    global_context_.AddControlSplitChangedVariables(context, changed_vars);
    return GetTypeOracle().GetVoidType();
  }

  antlrcpp::Any visitForOfLoop(
      CodeStubAssemblerParser::ForOfLoopContext* context) override;

  antlrcpp::Any visitAssignment(
      CodeStubAssemblerParser::AssignmentContext* context) override {
    if (context->locationExpression() != nullptr &&
        context->expression() != nullptr) {
      MarkLocationModified(context->locationExpression());
    }
    visitChildren(context);
    return defaultResult();
  }

  virtual antlrcpp::Any visitBreakStatement(
      CodeStubAssemblerParser::BreakStatementContext* ctx) override {
    return defaultResult();
  }

  virtual antlrcpp::Any visitContinueStatement(
      CodeStubAssemblerParser::ContinueStatementContext* ctx) override {
    return defaultResult();
  }

  antlrcpp::Any visitForLoop(
      CodeStubAssemblerParser::ForLoopContext* context) override {
    Scope::Activator s(global_context_, context);
    context->forInitialization()->accept(this);
    PushControlSplit();
    DeclareExpressionForBranch(context->expression());
    context->statementBlock()->accept(this);
    context->assignment()->accept(this);
    auto changed_vars = PopControlSplit();
    global_context_.AddControlSplitChangedVariables(context, changed_vars);
    return GetTypeOracle().GetVoidType();
  }

  antlrcpp::Any visitIncrementDecrement(
      CodeStubAssemblerParser::IncrementDecrementContext* context) override {
    MarkLocationModified(context->locationExpression());
    visitChildren(context);
    return defaultResult();
  }

  antlrcpp::Any visitTryCatch(
      CodeStubAssemblerParser::TryCatchContext* context) override;

  void GenerateHeader(std::string& file_name) {
    std::stringstream new_contents_stream;
    new_contents_stream << "#ifndef V8_BUILTINS_BUILTIN_DEFINITIONS_FROM_IDL_H_"
                        << std::endl;
    new_contents_stream << "#define V8_BUILTINS_BUILTIN_DEFINITIONS_FROM_IDL_H_"
                        << std::endl;
    new_contents_stream << std::endl;
    new_contents_stream
        << "#define BUILTIN_LIST_FROM_IDL(CPP, API, TFJ, TFC, TFS, TFH, ASM) "
           "\\\n";
    for (auto builtin : defined_builtins_) {
      bool first = true;
      if (builtin->IsJavaScript()) {
        new_contents_stream
            << "TFJ(" << builtin->name()
            << ", SharedFunctionInfo::kDontAdaptArgumentsSentinel";
      } else {
        new_contents_stream << "TFS(" << builtin->name();
        for (auto parameter : builtin->parameter_names()) {
          if (first) {
            first = false;
          } else {
            new_contents_stream << ", k" << CamelifyString(parameter);
          }
        }
      }
      new_contents_stream << ") \\" << std::endl;
    }
    new_contents_stream << std::endl;
    new_contents_stream
        << "#endif  // V8_BUILTINS_BUILTIN_DEFINITIONS_FROM_IDL_H_"
        << std::endl;

    std::string new_contents(new_contents_stream.str());
    ReplaceFileContentsIfDifferent(file_name, new_contents);
  }

 private:
  struct LiveAndChanged {
    std::set<const Variable*> live;
    std::set<const Variable*> changed;
  };

  void PushControlSplit() {
    LiveAndChanged live_and_changed;
    live_and_changed.live = global_context_.GetLiveTypeVariables();
    live_and_changed_variables_.push_back(live_and_changed);
  }

  std::set<const Variable*> PopControlSplit() {
    auto result = live_and_changed_variables_.back().changed;
    live_and_changed_variables_.pop_back();
    return result;
  }

  void MarkLocationModified(
      CodeStubAssemblerParser::LocationExpressionContext* location) {
    if (location->locationExpression() == nullptr) {
      std::string value_name = location->IDENTIFIER()->getSymbol()->getText();
      const Value* value = LookupValue(location, value_name);
      if (value->IsVariable()) {
        const Variable* variable = Variable::cast(value);
        bool was_live = MarkVariableModified(variable);
        if (was_live && global_context_.verbose()) {
          std::cout << *variable << " was modified in control split at "
                    << global_context_.sourceFileAndLineNumber(location)
                    << std::endl;
        }
      }
    }
  }

  bool MarkVariableModified(const Variable* variable) {
    auto e = live_and_changed_variables_.rend();
    auto c = live_and_changed_variables_.rbegin();
    bool was_live_in_preceeding_split = false;
    while (c != e) {
      if (c->live.find(variable) != c->live.end()) {
        c->changed.insert(variable);
        was_live_in_preceeding_split = true;
      }
      c++;
    }
    return was_live_in_preceeding_split;
  }

  bool MarkVariableModified(antlr4::ParserRuleContext* context,
                            const std::string& name) {
    return MarkVariableModified(Variable::cast(LookupValue(context, name)));
  }

  void DeclareParameterList(antlr4::ParserRuleContext* context,
                            const FullSignature& signature) {
    auto name_iterator = signature.GetParameterNames().begin();
    for (auto t : signature.GetParameterTypes()) {
      const std::string& name(*name_iterator++);
      TopScope()->DeclareParameter(context, name,
                                   GetParameterVariableFromName(name), t);
    }
    size_t i = 0;
    for (auto e : signature.GetExceptions()) {
      TopScope()->DeclareLabel(context, e, signature.GetExceptionLabels()[i++]);
    }
  }

  std::vector<Builtin*> defined_builtins_;
  std::vector<LiveAndChanged> live_and_changed_variables_;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_DECLARATION_VISITOR_H__
