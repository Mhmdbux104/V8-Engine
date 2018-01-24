// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/implementation-visitor.h"

namespace v8 {
namespace internal {
namespace torque {

antlrcpp::Any ImplementationVisitor::visitModuleDeclaration(
    CodeStubAssemblerParser::ModuleDeclarationContext* context) {
  std::string module_name = context->IDENTIFIER()->getSymbol()->getText();
  Module* module = global_context_.GetModule(module_name);

  std::ostream& source = module->source_stream();
  std::ostream& header = module->header_stream();

  source << "#include \"src/builtins/builtins-" << module_name << "-gen.h\""
         << std::endl;
  source << "#include \"src/builtins/builtins-utils-gen.h\"" << std::endl;
  source << "#include \"src/builtins/builtins.h\"" << std::endl;
  source << "#include \"src/code-factory.h\"" << std::endl;
  source << "#include \"src/factory-inl.h\"" << std::endl;
  source << "#include \"src/objects.h\"" << std::endl << std::endl;

  source << "#include \"builtins-" + module->name() + "-from-dsl-gen.h\""
         << std::endl;
  source << std::endl;

  source << "namespace v8 {" << std::endl
         << "namespace internal {" << std::endl
         << std::endl
         << "using Node = compiler::Node;" << std::endl
         << std::endl;

  header << "namespace v8 {" << std::endl
         << "namespace internal {" << std::endl
         << std::endl;
  header << "#include \"src/builtins/builtins-" + module->name() + "-gen.h\""
         << std::endl
         << std::endl;

  header << "class " << GetDSLAssemblerName(module) << ": public "
         << GetBaseAssemblerName(module) << " {" << std::endl;
  header << " public:" << std::endl;
  header << "  explicit " << GetDSLAssemblerName(module)
         << "(compiler::CodeAssemblerState* state) : "
         << GetBaseAssemblerName(module) << "(state) {}" << std::endl;

  FileVisitor::visitModuleDeclaration(context);

  source << "}  // namepsace internal" << std::endl
         << "}  // namespace v8" << std::endl
         << std::endl;

  header << "};" << std::endl << std::endl;
  header << "}  // namepsace internal" << std::endl
         << "}  // namespace v8" << std::endl
         << std::endl;

  return defaultResult();
}

antlrcpp::Any ImplementationVisitor::visitMacroDeclaration(
    CodeStubAssemblerParser::MacroDeclarationContext* context) {
  std::string macro_name = context->IDENTIFIER()->getSymbol()->getText();

  FullSignature signature =
      FileVisitor::visitMacroDeclaration(context).as<FullSignature>();
  const TypeVector& list = signature.GetParameterTypes();
  Macro* macro = LookupMacro(context, macro_name, list);

  CurrentCallActivator activator(global_context_, macro);
  Scope::Activator activate(macro->scope());

  header_out() << "    ";
  GenerateMacroFunctionDeclaration(header_out(), context, "", macro);
  header_out() << ";" << std::endl;

  GenerateMacroFunctionDeclaration(
      source_out(), context,
      GetDSLAssemblerName(CurrentModule()) + "::", macro);
  source_out() << " {" << std::endl;

  const Variable* result_var = nullptr;
  if (macro->HasReturnValue()) {
    result_var = Variable::cast(LookupValue(context, "_macro_return_value"));
    GenerateIndent();
    source_out() << "TVARIABLE(";
    source_out() << signature.GetReturnType().GetGeneratedTNodeTypeName();
    source_out() << ", " << result_var->value() << ");" << std::endl;
    GenerateIndent();
    source_out() << "Label macro_end(this, {&" << result_var->value() << "});"
                 << std::endl;
  } else {
    source_out() << "Label macro_end(this);" << std::endl;
  }

  Type result = context->helperBody()->accept(this).as<Type>();
  if (!result.IsNever()) {
    if (macro->signature().return_type.IsNever()) {
      std::stringstream s;
      s << "macro " << macro_name
        << " has implicit return at end of its declartion but return type "
           "never at "
        << global_context_.sourceFileAndLineNumber(context);
      ReportError(s.str());
    } else if (!macro->signature().return_type.IsVoid()) {
      std::stringstream s;
      s << "macro " << macro_name
        << " expects to return a value but doesn't on all paths at "
        << global_context_.sourceFileAndLineNumber(context);
      ReportError(s.str());
    }
  }
  if (macro->HasReturns()) {
    if (!result.IsNever()) {
      GenerateIndent();
      source_out() << "Goto(&macro_end);" << std::endl;
    }
    GenerateIndent();
    source_out() << "BIND(&macro_end);" << std::endl;
  }
  if (result_var != nullptr) {
    GenerateIndent();
    if (result_var != nullptr) {
      source_out() << "return " << result_var->value() << ".value();"
                   << std::endl;
    }
  }
  source_out() << "}" << std::endl << std::endl;

  return defaultResult();
}

antlrcpp::Any ImplementationVisitor::visitBuiltinDeclaration(
    CodeStubAssemblerParser::BuiltinDeclarationContext* context) {
  std::string builtin_name = context->IDENTIFIER()->getSymbol()->getText();
  source_out() << "TF_BUILTIN(" << builtin_name << ", "
               << GetDSLAssemblerName(CurrentModule()) << ") {" << std::endl;
  Builtin* builtin = LookupBuiltin(context, builtin_name);
  if (builtin->IsJavaScript()) {
    GenerateIndent();
    source_out()
        << "Node* argc = Parameter(BuiltinDescriptor::kArgumentsCount);"
        << std::endl;
    GenerateIndent();
    source_out() << "CodeStubArguments args(this, ChangeInt32ToIntPtr(argc));"
                 << std::endl;
    GenerateIndent();
    source_out() << "Node* receiver = args.GetReceiver();" << std::endl;
    GenerateIndent();
    source_out() << "auto args_ptr = &args;" << std::endl;
    GenerateIndent();
    source_out() << "USE(args_ptr);" << std::endl;
    GenerateIndent();
    source_out() << "USE(receiver);" << std::endl;
  }

  CurrentCallActivator activator(global_context_, builtin);
  Scope::Activator activate(builtin->scope());
  GenerateParameterList(
      context, context->parameterList()->accept(this).as<ParameterList>());
  context->helperBody()->accept(this);
  source_out() << "}" << std::endl << std::endl;

  return defaultResult();
}

antlrcpp::Any ImplementationVisitor::visitVariableDeclarationWithInitialization(
    CodeStubAssemblerParser::VariableDeclarationWithInitializationContext*
        context) {
  VisitResult* expression_result_ptr = nullptr;
  VisitResult expression_result;
  if (context->expression()) {
    expression_result = context->expression()->accept(this);
    expression_result_ptr = &expression_result;
  }
  context->variableDeclaration()->accept(this);
  GenerateVariableDeclaration(context->variableDeclaration(),
                              expression_result_ptr);
  return GetTypeOracle().GetVoidType();
}

antlrcpp::Any ImplementationVisitor::visitHelperCall(
    CodeStubAssemblerParser::HelperCallContext* context) {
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
    VisitResultVector parameters({left, right});
    return GenerateOperation(context, op, parameters);
  } else {
    std::string callable_name = context->IDENTIFIER()->getSymbol()->getText();
    VisitResultVector param_results;
    for (auto arg : context->argumentList()->argument()) {
      VisitResult arg_result = arg->accept(this);
      param_results.push_back(arg_result);
    }
    return GenerateCall(context, callable_name, param_results);
  }
}

antlrcpp::Any ImplementationVisitor::visitHelperCallStatement(
    CodeStubAssemblerParser::HelperCallStatementContext* context) {
  VisitResult result =
      FileVisitor::visitHelperCallStatement(context).as<VisitResult>();
  if (!result.type().IsVoidOrNever()) {
    GenerateIndent();
    source_out() << "USE(" << result.variable() << ");" << std::endl;
  }
  return result.type();
}

antlrcpp::Any ImplementationVisitor::visitConditionalExpression(
    CodeStubAssemblerParser::ConditionalExpressionContext* context) {
  if (context->conditionalExpression().size() != 0) {
    std::string label_true("true_label");
    std::string label_false("false_label");
    std::string label_done("done_label");

    std::string merge_variable = NewTempVariable();
    std::string f1 = NewTempVariable();
    std::string f2 = NewTempVariable();

    VisitResult left, right;
    GenerateIndent();
    source_out() << "auto " << f1 << " = [=]() ";
    {
      ScopedIndent indent(*this, false);
      source_out() << std::endl;
      left = context->conditionalExpression()[0]->accept(this);
      GenerateIndent();
      source_out() << "return " << left.variable() << ";" << std::endl;
    }
    source_out() << ";" << std::endl;
    GenerateIndent();
    source_out() << "auto " << f2 << " = [=]() ";
    {
      ScopedIndent indent(*this, false);
      source_out() << std::endl;
      right = context->conditionalExpression()[1]->accept(this);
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

    {
      ScopedIndent indent(*this);
      GenerateIndent();
      source_out() << "Label " << label_true << "(this);" << std::endl;
      GenerateIndent();
      source_out() << "Label " << label_false << "(this);" << std::endl;
      GenerateIndent();
      source_out() << "Label " << label_done << "(this";

      source_out() << ");" << std::endl;

      Scope::Activator s(global_context_, context->logicalORExpression());
      VisitResult expression_result =
          context->logicalORExpression()->accept(this);
      if (!expression_result.type().IsNever()) {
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
    }
    return VisitResult(common_type, merge_variable + "_ptr->value()");
  } else {
    return context->logicalORExpression()->accept(this);
  }
}

antlrcpp::Any ImplementationVisitor::visitLogicalORExpression(
    CodeStubAssemblerParser::LogicalORExpressionContext* context) {
  if (context->logicalORExpression() != nullptr) {
    VisitResult left_result = context->logicalORExpression()->accept(this);
    if (left_result.type().IsBit()) {
      GenerateIndent();
      Label* true_label = Label::cast(LookupValue(context, "True"));
      source_out() << "GotoIf(" << left_result.variable() << ", "
                   << true_label->value() << ");" << std::endl;
    } else {
      UNIMPLEMENTED();
    }
    return context->logicalANDExpression()->accept(this);
  } else {
    return context->logicalANDExpression()->accept(this);
  }
}

antlrcpp::Any ImplementationVisitor::visitLogicalANDExpression(
    CodeStubAssemblerParser::LogicalANDExpressionContext* context) {
  if (context->logicalANDExpression() != nullptr) {
    VisitResult left_result = context->logicalANDExpression()->accept(this);
    if (left_result.type().IsBit()) {
      GenerateIndent();
      Label* false_label = Label::cast(LookupValue(context, "False"));
      source_out() << "GotoIfNot(" << left_result.variable() << ", "
                   << false_label->value() << ");" << std::endl;
    } else {
      UNIMPLEMENTED();
    }
    return context->bitwiseExpression()->accept(this);
  } else {
    return context->bitwiseExpression()->accept(this);
  }
}

antlrcpp::Any ImplementationVisitor::visitBitwiseExpression(
    CodeStubAssemblerParser::BitwiseExpressionContext* context) {
  if (context->op != nullptr) {
    VisitResult left = context->bitwiseExpression()->accept(this);
    VisitResult right = context->equalityExpression()->accept(this);
    VisitResultVector parameters({left, right});
    return GenerateOperation(context, context->op->getText(), parameters);
  } else {
    return context->equalityExpression()->accept(this);
  }
}

antlrcpp::Any ImplementationVisitor::visitEqualityExpression(
    CodeStubAssemblerParser::EqualityExpressionContext* context) {
  if (context->op != nullptr) {
    VisitResult left = context->equalityExpression()->accept(this);
    VisitResult right = context->relationalExpression()->accept(this);
    VisitResultVector parameters({left, right});
    return GenerateOperation(context, context->op->getText(), parameters);
  } else {
    return context->relationalExpression()->accept(this);
  }
}

antlrcpp::Any ImplementationVisitor::visitRelationalExpression(
    CodeStubAssemblerParser::RelationalExpressionContext* context) {
  if (context->op != nullptr) {
    VisitResult left = context->relationalExpression()->accept(this);
    VisitResult right = context->shiftExpression()->accept(this);
    VisitResultVector parameters({left, right});
    return GenerateOperation(context, context->op->getText(), parameters);
  } else {
    return context->shiftExpression()->accept(this);
  }
}

antlrcpp::Any ImplementationVisitor::visitShiftExpression(
    CodeStubAssemblerParser::ShiftExpressionContext* context) {
  if (context->op != nullptr) {
    VisitResult left = context->shiftExpression()->accept(this);
    VisitResult right = context->additiveExpression()->accept(this);
    VisitResultVector parameters({left, right});
    return GenerateOperation(context, context->op->getText(), parameters);
  } else {
    return context->additiveExpression()->accept(this);
  }
}

antlrcpp::Any ImplementationVisitor::visitAdditiveExpression(
    CodeStubAssemblerParser::AdditiveExpressionContext* context) {
  if (context->op != nullptr) {
    VisitResult left = context->additiveExpression()->accept(this);
    VisitResult right = context->multiplicativeExpression()->accept(this);
    VisitResultVector parameters({left, right});
    return GenerateOperation(context, context->op->getText(), parameters);
  } else {
    return context->multiplicativeExpression()->accept(this);
  }
}

antlrcpp::Any ImplementationVisitor::visitMultiplicativeExpression(
    CodeStubAssemblerParser::MultiplicativeExpressionContext* context) {
  if (context->op != nullptr) {
    VisitResult left = context->multiplicativeExpression()->accept(this);
    VisitResult right = context->unaryExpression()->accept(this);
    VisitResultVector parameters({left, right});
    return GenerateOperation(context, context->op->getText(), parameters);
  } else {
    return context->unaryExpression()->accept(this);
  }
}

antlrcpp::Any ImplementationVisitor::visitUnaryExpression(
    CodeStubAssemblerParser::UnaryExpressionContext* context) {
  if (context->op != nullptr) {
    VisitResult expression = context->unaryExpression()->accept(this);
    VisitResultVector parameters({expression});
    return GenerateOperation(context, context->op->getText(), parameters);
  } else {
    return context->assignmentExpression()->accept(this);
  }
}

LocationReference ImplementationVisitor::GetLocationReference(
    CodeStubAssemblerParser::LocationExpressionContext* locationExpression) {
  Value* value = nullptr;
  VisitResult base;
  VisitResult index;
  if (locationExpression->locationExpression() == nullptr) {
    std::string value_name =
        locationExpression->IDENTIFIER()->getSymbol()->getText();
    value = LookupValue(locationExpression, value_name);
  } else if (locationExpression->IDENTIFIER() != nullptr) {
    base = locationExpression->locationExpression()->accept(this);
  } else {
    base = locationExpression->locationExpression()->accept(this);
    index = locationExpression->expression()->accept(this);
  }
  return LocationReference({locationExpression, value, base, index});
}

antlrcpp::Any ImplementationVisitor::visitLocationExpression(
    CodeStubAssemblerParser::LocationExpressionContext* locationExpression) {
  return GenerateFetchFromLocation(GetLocationReference(locationExpression));
}

antlrcpp::Any ImplementationVisitor::visitIncrementDecrement(
    CodeStubAssemblerParser::IncrementDecrementContext* context) {
  VisitResult value_copy;
  auto location = GetLocationReference(context->locationExpression());
  VisitResult current_value = GenerateFetchFromLocation(location);
  if (context->op != nullptr) {
    value_copy = GenerateCopy(current_value);
  }
  VisitResult one = {GetTypeOracle().GetConstInt31Type(), "1"};
  VisitResultVector parameters({current_value, one});
  VisitResult assignment_value = GenerateOperation(
      context, context->INCREMENT() != nullptr ? "+" : "-", parameters);
  GenerateAssignToLocation(location, assignment_value);
  return context->op != nullptr ? value_copy : assignment_value;
}

antlrcpp::Any ImplementationVisitor::visitAssignment(
    CodeStubAssemblerParser::AssignmentContext* context) {
  if (context->incrementDecrement() != nullptr) {
    return context->incrementDecrement()->accept(this);
  } else if (context->expression() != nullptr) {
    VisitResult assignment_value;
    if (context->ASSIGNMENT_OPERATOR() != nullptr) {
      auto location = GetLocationReference(context->locationExpression());
      VisitResult location_value = GenerateFetchFromLocation(location);
      assignment_value = context->expression()->accept(this);
      VisitResultVector parameters({assignment_value, assignment_value});
      std::string op = context->ASSIGNMENT_OPERATOR()->getSymbol()->getText();
      op = op.substr(0, op.length() - 1);
      assignment_value = GenerateOperation(context, op, parameters);
      GenerateAssignToLocation(location, assignment_value);
    } else {
      assignment_value = context->expression()->accept(this);
      auto location = GetLocationReference(context->locationExpression());
      GenerateAssignToLocation(location, assignment_value);
    }
    return assignment_value;
  } else {
    return context->locationExpression()->accept(this);
  }
}

antlrcpp::Any ImplementationVisitor::visitAssignmentExpression(
    CodeStubAssemblerParser::AssignmentExpressionContext* context) {
  if (context->primaryExpression() != nullptr) {
    return context->primaryExpression()->accept(this);
  } else {
    return context->assignment()->accept(this);
  }
}

antlrcpp::Any ImplementationVisitor::visitPrimaryExpression(
    CodeStubAssemblerParser::PrimaryExpressionContext* context) {
  if (context->CAST_KEYWORD() != nullptr) {
    VisitResult expression_result = context->expression()->accept(this);
    Type casted_type = context->type()->accept(this);
    VisitResultVector parameters({expression_result});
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
        if (sizeof(void*) == sizeof(double) && ((i >> 30) != (i >> 31))) {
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
    std::string temp = GenerateNewTempVariable(GetTypeOracle().GetStringType());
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

antlrcpp::Any ImplementationVisitor::visitExceptionReference(
    CodeStubAssemblerParser::ExceptionReferenceContext* context) {
  std::string exception = context->IDENTIFIER()->getSymbol()->getText();
  const Value* value = LookupValue(context, exception);
  if (!value->IsLabel()) {
    std::stringstream s;
    s << "type " << exception << " is not an subclass of Exception at "
      << global_context_.sourceFileAndLineNumber(context);
    ReportError(s.str());
  }
  return Label::cast(value);
}

antlrcpp::Any ImplementationVisitor::visitThrowStatement(
    CodeStubAssemblerParser::ThrowStatementContext* context) {
  if (context->exceptionReference() != nullptr) {
    auto exception_label =
        context->exceptionReference()->accept(this).as<const Label*>();
    GenerateIndent();
    source_out() << "Goto(" << exception_label->value() << ");" << std::endl;
  } else {
    // Must verify that we're throwing from within a catch to re-throw.
    UNIMPLEMENTED();
  }
  return GetTypeOracle().GetNeverType();
}

antlrcpp::Any ImplementationVisitor::visitIfStatement(
    CodeStubAssemblerParser::IfStatementContext* context) {
  ScopedIndent indent(*this);
  GenerateIndent();
  source_out() << "Label true_label(this);" << std::endl;
  GenerateIndent();
  source_out() << "Label false_label(this);" << std::endl;
  GenerateIndent();
  source_out() << "Label done_label(this);" << std::endl;
  std::vector<std::string> labels = {
      "&true_label",
      context->statementBlock().size() == 1 ? "&done_label" : "&false_label"};
  bool live = GenerateExpressionBranch(
      context->expression(), labels, context->statementBlock(), "&done_label");
  if (live) {
    GenerateIndent();
    source_out() << "BIND(&done_label);" << std::endl;
  }
  return live ? GetTypeOracle().GetVoidType() : GetTypeOracle().GetNeverType();
}

antlrcpp::Any ImplementationVisitor::visitWhileLoop(
    CodeStubAssemblerParser::WhileLoopContext* context) {
  ScopedIndent indent(*this);
  GenerateIndent();
  source_out() << "Label header_label(this, ";
  OutputChangedVarsFromControlSplit(context);
  source_out() << ");" << std::endl;
  GenerateIndent();
  source_out() << "Label body_label(this);" << std::endl;
  GenerateIndent();
  source_out() << "Label exit_label(this);" << std::endl;

  GenerateIndent();
  source_out() << "Goto(&header_label);" << std::endl;
  GenerateIndent();
  source_out() << "BIND(&header_label);" << std::endl;

  std::vector<std::string> labels = {"&body_label", "&exit_label"};
  std::vector<CodeStubAssemblerParser::StatementBlockContext*> context_vector =
      {context->statementBlock()};
  GenerateExpressionBranch(context->expression(), labels, context_vector,
                           std::string("&header_label"));

  GenerateIndent();
  source_out() << "BIND(&exit_label);" << std::endl;
  return GetTypeOracle().GetVoidType();
}

antlrcpp::Any ImplementationVisitor::visitExpressionStatement(
    CodeStubAssemblerParser::ExpressionStatementContext* context) {
  context->assignment()->accept(this);
  return GetTypeOracle().GetVoidType();
}

antlrcpp::Any ImplementationVisitor::visitReturnStatement(
    CodeStubAssemblerParser::ReturnStatementContext* context) {
  Callable* current_callable = global_context_.GetCurrentCallable();
  if (current_callable->signature().return_type.IsNever()) {
    std::stringstream s;
    s << "cannot return from a function with return type never at "
      << global_context_.sourceFileAndLineNumber(context);
    ReportError(s.str());
  }
  if (current_callable->HasReturnValue()) {
    if (context->expression() == nullptr) {
      std::stringstream s;
      s << "return expression needs to be specified for a return type of "
        << current_callable->signature().return_type << " at "
        << global_context_.sourceFileAndLineNumber(context);
      ReportError(s.str());
    }
    VisitResult expression_result = context->expression()->accept(this);
    VisitResult return_result = GenerateTypedAssignment(
        context, current_callable->signature().return_type,
        expression_result.type(), expression_result.variable());
    if (current_callable->IsMacro()) {
      const Variable* result_var =
          Variable::cast(LookupValue(context, "_macro_return_value"));
      GenerateIndent();
      source_out() << result_var->value() << " = " << return_result.variable()
                   << ";" << std::endl;
      GenerateIndent();
      source_out() << "Goto(&macro_end);" << std::endl;
    } else if (current_callable->IsBuiltin()) {
      if (Builtin::cast(current_callable)->IsJavaScript()) {
        GenerateIndent();
        source_out() << "args.PopAndReturn(" << return_result.variable() << ");"
                     << std::endl;
      } else {
        GenerateIndent();
        source_out() << "Return(" << return_result.variable() << ");"
                     << std::endl;
      }
    } else {
      UNREACHABLE();
    }
  } else {
    if (context->expression() != nullptr) {
      std::stringstream s;
      s << "return expression can't be specified for a void or never return "
           "type at "
        << global_context_.sourceFileAndLineNumber(context);
      ReportError(s.str());
    }
    GenerateIndent();
    source_out() << "Goto(&macro_end);" << std::endl;
  }
  current_callable->IncrementReturns();
  return GetTypeOracle().GetNeverType();
}

void ImplementationVisitor::GenerateMacroFunctionDeclaration(
    std::ostream& o, antlr4::ParserRuleContext* context,
    const std::string& macro_prefix, Macro* macro) {
  if (global_context_.verbose()) {
    std::cout << "generating source for declaration " << *macro << std::endl;
  }

  // Quite a hack here. Make sure that TNode is namespace qualified if the
  // macro name is also qualified.
  std::string return_type_name(
      macro->signature().return_type.GetGeneratedTypeName());
  if (macro_prefix != "" && (return_type_name.length() > 5) &&
      (return_type_name.substr(0, 5) == "TNode")) {
    o << "compiler::";
  }
  o << return_type_name;
  o << " " << macro_prefix << macro->name() << "(";

  assert(macro->signature().parameter_types.size() ==
         macro->parameter_names().size());
  auto type_iterator = macro->signature().parameter_types.begin();
  bool first = true;
  for (auto name : macro->parameter_names()) {
    if (!first) {
      o << ", ";
    }
    const Value* parameter = LookupValue(context, name);
    Type parameter_type = *type_iterator;
    const std::string& generated_type_name =
        parameter_type.GetGeneratedTypeName();
    o << generated_type_name << " " << parameter->value();
    type_iterator++;
    first = false;
  }

  for (auto exception : macro->full_signature().GetExceptions()) {
    if (!first) {
      o << ", ";
    }
    o << "Label* " << GetLabelFromException(exception);
  }

  o << ")";
}

antlrcpp::Any ImplementationVisitor::visitForOfLoop(
    CodeStubAssemblerParser::ForOfLoopContext* context) {
  Scope::Activator s(global_context_, context);
  VisitResult expression_result = context->expression()->accept(this);
  VisitResultPair range = context->forOfRange()->accept(this);
  if (range.first.type().IsVoid()) {
    range.first =
        VisitResult(GetTypeOracle().GetIntPtrType(), "IntPtrConstant(0)");
  }
  if (range.second.type().IsVoid()) {
    VisitResultVector parameters({expression_result});
    range.second = GenerateOperation(context, ".length", parameters);
  }
  std::string temp_var_list = NewTempVariable();
  GenerateIndent();
  source_out() << "VariableList " << temp_var_list << "(";
  OutputChangedVarsFromControlSplit(context);
  source_out() << ", zone());" << std::endl;

  GenerateIndent();
  source_out() << "BuildFastLoop(" << temp_var_list << ", "
               << range.first.variable() << ", " << range.second.variable()
               << ", [=](Node* index) ";
  {
    ScopedIndent indent(*this, false);
    source_out() << std::endl;
    GenerateIndent();
    source_out() << "TNode<IntPtrT> cast_index = UncheckedCast<IntPtrT>(index);"
                 << std::endl;

    VisitResultVector parameters(
        {expression_result,
         VisitResult(GetTypeOracle().GetIntPtrType(), "cast_index")});
    VisitResult element_result = GenerateOperation(context, "[]", parameters);
    VisitResult variable_result = GenerateVariableDeclaration(
        context->variableDeclaration(), &element_result);

    context->statementBlock()->accept(this);
  }
  source_out() << ", 1, CodeStubAssembler::INTPTR_PARAMETERS, "
                  "IndexAdvanceMode::kPost);"
               << std::endl;
  return GetTypeOracle().GetVoidType();
}

antlrcpp::Any ImplementationVisitor::visitTryCatch(
    CodeStubAssemblerParser::TryCatchContext* context) {
  ScopedIndent indent(*this);
  Type try_result = GetTypeOracle().GetNeverType();
  std::vector<std::string> catch_label_strings;
  std::vector<const Label*> catch_labels;
  // Output labels for the catch handlers and for the merge after the catch.
  {
    // Activate a new scope to see catch handler labels
    Scope::Activator s(global_context_, context);
    GenerateIndent();
    source_out() << "Label try_catch_done(this);" << std::endl;
    for (size_t i = 0; i < context->exceptionList().size(); ++i) {
      auto catchClause = context->exceptionList()[i];
      std::string exception =
          catchClause->IDENTIFIER()[0]->getSymbol()->getText();
      const Label* label = Label::cast(LookupValue(context, exception));
      catch_label_strings.push_back(label->value());
      catch_labels.push_back(label);
      GenerateIndent();
      source_out() << "Label " << label->value() << "_impl(this);" << std::endl;
      GenerateIndent();
      source_out() << "Label* " << label->value() << " = &" << label->value()
                   << "_impl;" << std::endl;
    }

    GenerateIndent();
    source_out() << "Label try_begin(this);" << std::endl;
    GenerateIndent();
    source_out() << "Goto(&try_begin);" << std::endl;

    // Visit try
    if (GenerateLabelsFromStatements(std::vector<std::string>({"&try_begin"}),
                                     context->statementBlock(), 0,
                                     "&try_catch_done")) {
      try_result = GetTypeOracle().GetVoidType();
    }
  }

  // Make sure that each catch clause is actually used. It's not just a friendly
  // thing to do, it will cause problems downstream in the compiler if there are
  // bound labels that are never jumped to.
  for (auto label : catch_labels) {
    if (!label->IsUsed()) {
      std::stringstream s;
      s << "exception " << label->value()
        << " has a catch block but is never thrown in try block at "
        << global_context_.sourceFileAndLineNumber(context);
      ReportError(s.str());
    }
  }

  // Visit and output the code for each catch block, one-by-one.
  if (GenerateLabelsFromStatements(catch_label_strings,
                                   context->statementBlock(), 1,
                                   "&try_catch_done")) {
    try_result = GetTypeOracle().GetVoidType();
  }

  GenerateIndent();
  source_out() << "BIND(&try_catch_done);" << std::endl;
  return try_result;
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
