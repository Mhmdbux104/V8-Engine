// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/implementation-visitor.h"

namespace v8 {
namespace internal {
namespace torque {

antlrcpp::Any ImplementationVisitor::visitModuleDeclaration(
    TorqueParser::ModuleDeclarationContext* context) {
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
    TorqueParser::MacroDeclarationContext* context) {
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

  Variable* result_var = nullptr;
  if (macro->HasReturnValue()) {
    result_var = Variable::cast(LookupValue(context, kReturnValueVariable));
    GenerateIndent();
    source_out() << "Node* return_default = &*SmiConstant(0);" << std::endl;
    VisitResult init = {
        result_var->type(),
        std::string("UncheckedCast<") +
            macro->signature().return_type.GetGeneratedTNodeTypeName() +
            ">(return_default)"};
    GenerateVariableDeclaration(context, result_var, &init);
    global_context_.MarkSyntheticVariableChanged(context, result_var);
  }
  Label* macro_end = TopScope()->DeclareLabel(context, "_macro_end");
  GenerateLabelDefinition(macro_end, context);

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
      GenerateLabelGoto(macro_end);
    }
    GenerateLabelBind(macro_end);
  }
  if (result_var != nullptr) {
    GenerateIndent();
    source_out() << "return " << result_var->value() << ".value();"
                 << std::endl;
  }
  source_out() << "}" << std::endl << std::endl;

  return defaultResult();
}

antlrcpp::Any ImplementationVisitor::visitBuiltinDeclaration(
    TorqueParser::BuiltinDeclarationContext* context) {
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
    TorqueParser::VariableDeclarationWithInitializationContext* context) {
  VisitResult* expression_result_ptr = nullptr;
  VisitResult expression_result;
  if (context->expression()) {
    expression_result = context->expression()->accept(this);
    expression_result_ptr = &expression_result;
  }
  context->variableDeclaration()->accept(this);
  Variable* variable =
      context->variableDeclaration()->accept(this).as<Variable*>();
  GenerateVariableDeclaration(context->variableDeclaration(), variable,
                              expression_result_ptr);
  return GetTypeOracle().GetVoidType();
}

antlrcpp::Any ImplementationVisitor::visitHelperCall(
    TorqueParser::HelperCallContext* context) {
  return visitHelperCallCommon(context, false);
}

antlrcpp::Any ImplementationVisitor::visitHelperCallStatement(
    TorqueParser::HelperCallStatementContext* context) {
  VisitResult result =
      visitHelperCallCommon(context->helperCall(), context->TAIL() != nullptr);
  if (!result.type().IsVoidOrNever()) {
    GenerateIndent();
    source_out() << "USE(" << result.variable() << ");" << std::endl;
  }
  return result.type();
}

antlrcpp::Any ImplementationVisitor::visitConditionalExpression(
    TorqueParser::ConditionalExpressionContext* context) {
  if (context->conditionalExpression() != nullptr) {
    Scope::Activator s(global_context_, context->conditionalExpression());
    std::string f1 = NewTempVariable();
    std::string f2 = NewTempVariable();

    VisitResult left, right;
    GenerateIndent();
    source_out() << "auto " << f1 << " = [=]() ";
    {
      ScopedIndent indent(*this, false);
      source_out() << std::endl;
      left = context->logicalORExpression()[0]->accept(this);
      GenerateIndent();
      source_out() << "return " << left.variable() << ";" << std::endl;
    }
    source_out() << ";" << std::endl;
    GenerateIndent();
    source_out() << "auto " << f2 << " = [=]() ";
    {
      ScopedIndent indent(*this, false);
      source_out() << std::endl;
      right = context->logicalORExpression()[1]->accept(this);
      GenerateIndent();
      source_out() << "return " << right.variable() << ";" << std::endl;
    }
    source_out() << ";" << std::endl;

    Type common_type = GetCommonType(context, left.type(), right.type());
    Variable* result =
        TopScope()->DeclareVariable(context, "_condition_result", common_type);
    global_context_.MarkSyntheticVariableChanged(context, result);
    GenerateVariableDeclaration(context, result, nullptr);

    {
      ScopedIndent indent(*this);

      Label* true_label = Label::cast(LookupValue(context, kTrueExceptionName));
      GenerateLabelDefinition(true_label);
      Label* false_label =
          Label::cast(LookupValue(context, kFalseExceptionName));
      GenerateLabelDefinition(false_label);
      Label* done_label = new Label(kDoneLabelName);
      GenerateLabelDefinition(done_label, context);

      Scope::Activator s(global_context_, context->conditionalExpression());
      VisitResult expression_result =
          context->conditionalExpression()->accept(this);
      if (!expression_result.type().IsNever()) {
        GenerateBranch(expression_result, true_label, false_label);
      }

      GenerateLabelBind(true_label);
      GenerateIndent();
      source_out() << "*" << result->value() << "_ptr = " << f1 << "();"
                   << std::endl;
      GenerateLabelGoto(done_label);

      GenerateLabelBind(false_label);
      GenerateIndent();
      source_out() << "*" << result->value() << "_ptr = " << f2 << "();"
                   << std::endl;
      GenerateLabelGoto(done_label);

      GenerateLabelBind(done_label);
    }
    return VisitResult(common_type, result->value() + "_ptr->value()");
  } else {
    return context->logicalORExpression()[0]->accept(this);
  }
}

antlrcpp::Any ImplementationVisitor::visitLogicalORExpression(
    TorqueParser::LogicalORExpressionContext* context) {
  if (context->logicalORExpression() != nullptr) {
    Scope::Activator s(global_context_, context);
    Label* false_label = Label::cast(LookupValue(context, kFalseExceptionName));
    GenerateLabelDefinition(false_label);
    VisitResult left_result = context->logicalORExpression()->accept(this);
    if (left_result.type().IsBit()) {
      Label* true_label = Label::cast(LookupValue(context, kTrueExceptionName));
      GenerateIndent();
      source_out() << "GotoIf(" << left_result.variable() << ", "
                   << true_label->value() << ");" << std::endl;
    } else {
      GenerateLabelBind(false_label);
    }
  }
  return context->logicalANDExpression()->accept(this);
}

antlrcpp::Any ImplementationVisitor::visitLogicalANDExpression(
    TorqueParser::LogicalANDExpressionContext* context) {
  if (context->logicalANDExpression() != nullptr) {
    Scope::Activator s(global_context_, context);
    Label* true_label = Label::cast(LookupValue(context, kTrueExceptionName));
    GenerateLabelDefinition(true_label);
    VisitResult left_result = context->logicalANDExpression()->accept(this);
    if (left_result.type().IsBit()) {
      Label* false_label =
          Label::cast(LookupValue(context, kFalseExceptionName));
      GenerateIndent();
      source_out() << "GotoIfNot(" << left_result.variable() << ", "
                   << false_label->value() << ");" << std::endl;
    } else {
      GenerateLabelBind(true_label);
    }
  }
  return context->bitwiseExpression()->accept(this);
}

antlrcpp::Any ImplementationVisitor::visitBitwiseExpression(
    TorqueParser::BitwiseExpressionContext* context) {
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
    TorqueParser::EqualityExpressionContext* context) {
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
    TorqueParser::RelationalExpressionContext* context) {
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
    TorqueParser::ShiftExpressionContext* context) {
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
    TorqueParser::AdditiveExpressionContext* context) {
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
    TorqueParser::MultiplicativeExpressionContext* context) {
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
    TorqueParser::UnaryExpressionContext* context) {
  if (context->op != nullptr) {
    VisitResult expression = context->unaryExpression()->accept(this);
    VisitResultVector parameters({expression});
    return GenerateOperation(context, context->op->getText(), parameters);
  } else {
    return context->assignmentExpression()->accept(this);
  }
}

LocationReference ImplementationVisitor::GetLocationReference(
    TorqueParser::LocationExpressionContext* locationExpression) {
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
    TorqueParser::LocationExpressionContext* locationExpression) {
  return GenerateFetchFromLocation(GetLocationReference(locationExpression));
}

antlrcpp::Any ImplementationVisitor::visitIncrementDecrement(
    TorqueParser::IncrementDecrementContext* context) {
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
    TorqueParser::AssignmentContext* context) {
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
    TorqueParser::AssignmentExpressionContext* context) {
  if (context->primaryExpression() != nullptr) {
    return context->primaryExpression()->accept(this);
  } else {
    return context->assignment()->accept(this);
  }
}

antlrcpp::Any ImplementationVisitor::visitPrimaryExpression(
    TorqueParser::PrimaryExpressionContext* context) {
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
    TorqueParser::ExceptionReferenceContext* context) {
  std::string exception = context->IDENTIFIER()->getSymbol()->getText();
  Value* value = LookupValue(context, exception);
  if (!value->IsLabel()) {
    std::stringstream s;
    s << "type " << exception << " is not an subclass of Exception at "
      << global_context_.sourceFileAndLineNumber(context);
    ReportError(s.str());
  }
  return Label::cast(value);
}

antlrcpp::Any ImplementationVisitor::visitThrowStatement(
    TorqueParser::ThrowStatementContext* context) {
  if (context->exceptionReference() != nullptr) {
    auto exception_label =
        context->exceptionReference()->accept(this).as<Label*>();
    GenerateLabelGoto(exception_label);
  } else {
    // Must verify that we're throwing from within a catch to re-throw.
    UNIMPLEMENTED();
  }
  return GetTypeOracle().GetNeverType();
}

antlrcpp::Any ImplementationVisitor::visitIfStatement(
    TorqueParser::IfStatementContext* context) {
  ScopedIndent indent(*this);

  bool has_else = context->statementBlock().size() == 2;

  Label* true_label = nullptr;
  Label* false_label = nullptr;
  {
    Scope::Activator activate(global_context_, context->expression());
    true_label = Label::cast(LookupValue(context, kTrueExceptionName));
    GenerateLabelDefinition(true_label);
    false_label = Label::cast(LookupValue(context, kFalseExceptionName));
    GenerateLabelDefinition(false_label, !has_else ? context : nullptr);
  }

  Label* done_label = nullptr;
  std::vector<Label*> labels = {true_label, false_label};
  bool live = false;
  if (has_else) {
    done_label = new Label("if_done_label");
    GenerateLabelDefinition(done_label, context);
  } else {
    done_label = false_label;
    live = true;
  }
  if (GenerateExpressionBranch(context->expression(), labels,
                               context->statementBlock(), done_label)) {
    live = true;
  }
  if (live) {
    GenerateLabelBind(done_label);
  }
  return live ? GetTypeOracle().GetVoidType() : GetTypeOracle().GetNeverType();
}

antlrcpp::Any ImplementationVisitor::visitWhileLoop(
    TorqueParser::WhileLoopContext* context) {
  ScopedIndent indent(*this);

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

  Scope::Activator s(global_context_, context->statementBlock());
  TopScope()->DeclareLabel(context, kBreakLabelName, exit_label);
  TopScope()->DeclareLabel(context, kContinueLabelName, header_label);
  std::vector<Label*> labels = {body_label, exit_label};
  auto context_vector = {context->statementBlock()};
  GenerateExpressionBranch(context->expression(), labels, context_vector,
                           header_label);

  GenerateLabelBind(exit_label);
  return GetTypeOracle().GetVoidType();
}

antlrcpp::Any ImplementationVisitor::visitStatementList(
    TorqueParser::StatementListContext* context) {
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

antlrcpp::Any ImplementationVisitor::visitExpressionStatement(
    TorqueParser::ExpressionStatementContext* context) {
  context->assignment()->accept(this);
  return GetTypeOracle().GetVoidType();
}

antlrcpp::Any ImplementationVisitor::visitReturnStatement(
    TorqueParser::ReturnStatementContext* context) {
  Callable* current_callable = global_context_.GetCurrentCallable();
  if (current_callable->signature().return_type.IsNever()) {
    std::stringstream s;
    s << "cannot return from a function with return type never at "
      << global_context_.sourceFileAndLineNumber(context);
    ReportError(s.str());
  }
  Label* end = current_callable->IsMacro()
                   ? Label::cast(LookupValue(context, "_macro_end"))
                   : nullptr;
  if (current_callable->HasReturnValue()) {
    if (context->expression() == nullptr) {
      std::stringstream s;
      s << "return expression needs to be specified for a return type of "
        << current_callable->signature().return_type << " at "
        << global_context_.sourceFileAndLineNumber(context);
      ReportError(s.str());
    }
    VisitResult expression_result = context->expression()->accept(this);
    VisitResult return_result = GenerateImplicitCasts(
        context, current_callable->signature().return_type,
        expression_result.type(), expression_result.variable());
    if (current_callable->IsMacro()) {
      const Variable* result_var =
          Variable::cast(LookupValue(context, kReturnValueVariable));
      GenerateIndent();
      source_out() << result_var->value() << " = " << return_result.variable()
                   << ";" << std::endl;
      GenerateLabelGoto(end);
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
    GenerateLabelGoto(end);
  }
  current_callable->IncrementReturns();
  return GetTypeOracle().GetNeverType();
}

antlrcpp::Any ImplementationVisitor::visitForOfLoop(
    TorqueParser::ForOfLoopContext* context) {
  Scope::Activator s(global_context_, context);

  VisitResult expression_result = context->expression()->accept(this);
  VisitResultPair range = context->forOfRange()->accept(this);
  if (range.first.type().IsVoid()) {
    range.first = VisitResult(GetTypeOracle().GetConstInt31Type(), "0");
  }
  if (range.second.type().IsVoid()) {
    VisitResultVector parameters({expression_result});
    range.second = GenerateOperation(context, ".length", parameters);
  }

  Label* body_label = new Label("body");
  GenerateLabelDefinition(body_label);
  Label* increment_label = new Label("increment");
  GenerateLabelDefinition(increment_label);
  Label* exit_label = new Label("exit");
  GenerateLabelDefinition(exit_label);

  Type common_type =
      GetCommonType(context, range.first.type(), range.second.type());
  Variable* index_variable =
      TopScope()->DeclareVariable(context, kForIndexValueVariable, common_type);
  VisitResult index =
      GenerateVariableDeclaration(context, index_variable, &range.first);
  global_context_.MarkSyntheticVariableChanged(context, index_variable);

  Label* header_label = new Label("header");
  GenerateLabelDefinition(header_label, context);

  GenerateLabelGoto(header_label);

  GenerateLabelBind(header_label);
  TopScope()->DeclareLabel(context, kBreakLabelName, exit_label);
  TopScope()->DeclareLabel(context, kContinueLabelName, increment_label);

  VisitResultVector less_parameters({index, range.second});
  VisitResult result = GenerateOperation(context, "<", less_parameters);
  GenerateBranch(result, body_label, exit_label);

  GenerateLabelBind(body_label);
  VisitResultVector array_parameters({expression_result, index});
  VisitResult element_result =
      GenerateOperation(context, "[]", array_parameters);
  Variable* element =
      context->variableDeclaration()->accept(this).as<Variable*>();
  GenerateVariableDeclaration(context->variableDeclaration(), element,
                              &element_result);
  context->statementBlock()->accept(this);
  GenerateLabelGoto(increment_label);

  GenerateLabelBind(increment_label);
  VisitResultVector increment_parameters(
      {index, {GetTypeOracle().GetConstInt31Type(), "1"}});
  VisitResult increment_result =
      GenerateOperation(context, "+", increment_parameters);
  GenerateIndent();
  source_out() << "*" << index.variable()
               << "_ptr = " << increment_result.variable() << ";" << std::endl;

  GenerateLabelGoto(header_label);

  GenerateLabelBind(exit_label);
  return GetTypeOracle().GetVoidType();
}

antlrcpp::Any ImplementationVisitor::visitTryCatch(
    TorqueParser::TryCatchContext* context) {
  ScopedIndent indent(*this);
  Label* try_catch_done = new Label("try_catch_done");
  GenerateLabelDefinition(try_catch_done);
  Type try_result = GetTypeOracle().GetNeverType();
  std::vector<Label*> catch_labels;
  auto blocks = context->statementBlock();
  auto exceptions = context->exceptionList();
  // Output labels for the catch handlers and for the merge after the catch.
  {
    // Activate a new scope to see catch handler labels
    Scope::Activator s(global_context_, context);
    for (size_t i = 0; i < exceptions.size(); ++i) {
      auto catch_clause = exceptions[i];
      std::string exception =
          catch_clause->IDENTIFIER()[0]->getSymbol()->getText();
      Label* label = Label::cast(LookupValue(context, exception));
      catch_labels.push_back(label);
      GenerateLabelDefinition(label);
    }

    Label* try_begin_label = new Label("try_begin");
    GenerateLabelDefinition(try_begin_label);
    GenerateLabelGoto(try_begin_label);

    // Visit try
    if (GenerateLabeledStatementBlocks(
            blocks.begin(), std::next(blocks.begin(), 1),
            std::vector<Label*>({try_begin_label}), try_catch_done)) {
      try_result = GetTypeOracle().GetVoidType();
    }
  }

  // Make sure that each catch clause is actually used. It's not just a friendly
  // thing to do, it will cause problems downstream in the compiler if there are
  // bound labels that are never jumped to.
  auto exception_iterator = exceptions.begin();
  for (auto label : catch_labels) {
    if (!label->IsUsed()) {
      std::stringstream s;
      s << "exception(s) ";
      bool first = true;
      for (auto e : (*exception_iterator)->IDENTIFIER()) {
        s << e->getSymbol()->getText();
        if (first) {
          s << ",";
        }
        first = false;
      }
      s << " have a catch block but are never thrown in try block at "
        << global_context_.sourceFileAndLineNumber(context);
      ReportError(s.str());
    }
    exception_iterator++;
  }

  // Visit and output the code for each catch block, one-by-one.
  if (GenerateLabeledStatementBlocks(std::next(blocks.begin(), 1), blocks.end(),
                                     catch_labels, try_catch_done)) {
    try_result = GetTypeOracle().GetVoidType();
  }

  if (!try_result.IsNever()) {
    GenerateLabelBind(try_catch_done);
  }
  return try_result;
}

antlrcpp::Any ImplementationVisitor::visitForInitialization(
    TorqueParser::ForInitializationContext* context) {
  return context->variableDeclarationWithInitialization()->accept(this);
}

antlrcpp::Any ImplementationVisitor::visitBreakStatement(
    TorqueParser::BreakStatementContext* context) {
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

antlrcpp::Any ImplementationVisitor::visitContinueStatement(
    TorqueParser::ContinueStatementContext* context) {
  Label* continue_label = Label::cast(LookupValue(context, kContinueLabelName));
  if (continue_label == nullptr) {
    std::stringstream s;
    s << "continue used outside of loop at "
      << global_context_.sourceFileAndLineNumber(context);
    ReportError(s.str());
  }
  GenerateLabelGoto(continue_label);
  return GetTypeOracle().GetNeverType();
}

antlrcpp::Any ImplementationVisitor::visitStatement(
    TorqueParser::StatementContext* context) {
  GenerateIndent();
  antlr4::misc::Interval i = context->getSourceInterval();
  auto tokens = global_context_.GetSourceFileContext()->tokens;
  auto token = tokens->get(i.a);
  size_t pos = token->getStartIndex();
  source_out() << "SetCurrentPosition(SourcePosition(" << std::to_string(pos)
               << ", SourcePosition::kNotInlined, true));" << std::endl;
  return visitChildren(context);
}

antlrcpp::Any ImplementationVisitor::visitForLoop(
    TorqueParser::ForLoopContext* context) {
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

antlrcpp::Any ImplementationVisitor::visitForOfRange(
    TorqueParser::ForOfRangeContext* context) {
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

antlrcpp::Any ImplementationVisitor::visitVariableDeclaration(
    TorqueParser::VariableDeclarationContext* context) {
  std::string variable_name = context->IDENTIFIER()->getSymbol()->getText();
  Variable* variable = Variable::cast(LookupValue(context, variable_name));
  variable->Declare();
  return variable;
}

void ImplementationVisitor::GenerateImplementation(const std::string& dir,
                                                   Module* module) {
  std::string new_source(module->source());
  std::string source_file_name =
      dir + "/builtins-" + module->name() + "-from-dsl-gen.cc";
  ReplaceFileContentsIfDifferent(source_file_name, new_source);
  std::string new_header(module->header());
  std::string header_file_name =
      dir + "/builtins-" + module->name() + "-from-dsl-gen.h";
  ReplaceFileContentsIfDifferent(header_file_name, new_header);
}

std::string ImplementationVisitor::GetBaseAssemblerName(Module* module) {
  std::string assembler_name(CamelifyString(module->name()) +
                             "BuiltinsAssembler");
  return assembler_name;
}

std::string ImplementationVisitor::GetDSLAssemblerName(Module* module) {
  std::string assembler_name(CamelifyString(module->name()) +
                             "BuiltinsFromDSLAssembler");
  return assembler_name;
}

void ImplementationVisitor::GenerateIndent() {
  for (size_t i = 0; i <= indent_; ++i) {
    source_out() << "  ";
  }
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

  for (auto exception : macro->full_signature().GetExceptionLabels()) {
    if (!first) {
      o << ", ";
    }
    o << "Label* " << exception->value();
  }

  o << ")";
}

void ImplementationVisitor::GenerateChangedVarsFromControlSplit(
    antlr4::ParserRuleContext* context) {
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

Type ImplementationVisitor::GetCommonType(antlr4::ParserRuleContext* context,
                                          Type left, Type right) {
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

VisitResult ImplementationVisitor::GenerateCopy(const VisitResult& to_copy) {
  std::string temp = GenerateNewTempVariable(to_copy.type());
  source_out() << to_copy.variable() << ";" << std::endl;
  GenerateIndent();
  source_out() << "USE(" << temp << ");" << std::endl;
  return VisitResult(to_copy.type(), temp);
}

VisitResult ImplementationVisitor::GenerateFetchFromLocation(
    const LocationReference& reference) {
  TorqueParser::LocationExpressionContext* locationExpression =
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
    return GenerateOperation(locationExpression, std::string(".") + field_name,
                             parameters);
  } else {
    VisitResultVector parameters({reference.base, reference.index});
    return GenerateOperation(locationExpression, "[]", parameters);
  }
}

void ImplementationVisitor::GenerateAssignToLocation(
    const LocationReference& reference, VisitResult assignment_value) {
  TorqueParser::LocationExpressionContext* locationExpression =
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

VisitResult ImplementationVisitor::GenerateVariableDeclaration(
    antlr4::ParserRuleContext* context, const Variable* variable,
    VisitResult* initialization) {
  GenerateIndent();
  source_out() << "TVARIABLE(";
  source_out() << variable->type().GetGeneratedTNodeTypeName();
  source_out() << ", " << variable->value() << ");" << std::endl;
  if (initialization != nullptr) {
    VisitResult result =
        GenerateImplicitCasts(context, variable->type(), initialization->type(),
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

void ImplementationVisitor::GenerateParameter(
    antlr4::ParserRuleContext* context, const std::string& parameter_name) {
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
    source_out() << val->type().GetGeneratedTypeName() << " " << val->value()
                 << " = ";

    source_out() << "UncheckedCast<" << val->type().GetGeneratedTNodeTypeName()
                 << ">(Parameter(Descriptor::k"
                 << CamelifyString(parameter_name) << "));" << std::endl;
  }
  GenerateIndent();
  source_out() << "USE(" << var << ");" << std::endl;
}

void ImplementationVisitor::GenerateParameterList(
    antlr4::ParserRuleContext* context, const ParameterList& list) {
  for (auto p : list.names_) {
    GenerateParameter(context, p);
  }
}

VisitResult ImplementationVisitor::GenerateCall(
    antlr4::ParserRuleContext* context, const std::string& callable_name,
    const VisitResultVector& parameters, bool tail_call) {
  TypeVector parameter_types(parameters.GetTypeVector());
  Callable* callable = LookupCall(context, callable_name, parameter_types);
  Type result_type = callable->signature().return_type;

  size_t caller_size = parameters.size();
  size_t callee_size = callable->signature().parameter_types.size();
  if (caller_size != callee_size) {
    std::stringstream stream;
    stream << "parameter count mismatch calling " << *callable << ": expected "
           << std::to_string(callee_size) << ", found "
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
      result_type == GetTypeOracle().GetNeverType() || tail_call) {
    GenerateIndent();
  } else {
    result_variable_name = GenerateNewTempVariable(result_type);
    source_out() << "UncheckedCast<";
    source_out() << result_type.GetGeneratedTNodeTypeName();
    source_out() << ">(";
  }
  if (callable->IsBuiltin()) {
    if (tail_call) {
      source_out() << "TailCallBuiltin(Builtins::k" << callable->name() << ", ";
    } else {
      source_out() << "CallBuiltin(Builtins::k" << callable->name() << ", ";
    }
  } else if (callable->IsMacro()) {
    if (tail_call) {
      std::stringstream stream;
      stream << "can't tail call a macro at " << std::to_string(caller_size);
      ReportError(stream.str());
    }
    source_out() << callable->name() << "(";
  } else if (callable->IsRuntime()) {
    if (tail_call) {
      source_out() << "TailCallRuntime(Runtime::k" << callable->name() << ", ";
    } else {
      source_out() << "CallRuntime(Runtime::k" << callable->name() << ", ";
    }
  } else {
    UNREACHABLE();
  }
  if (global_context_.verbose()) {
    std::cout << "generating code for call to " << callable_name << " at "
              << global_context_.sourceFileAndLineNumber(context) << std::endl;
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
      result_type != GetTypeOracle().GetNeverType() && !tail_call) {
    source_out() << ")";
  }
  source_out() << ");" << std::endl;
  return VisitResult(result_type, result_variable_name);
}

VisitResult ImplementationVisitor::visitHelperCallCommon(
    TorqueParser::HelperCallContext* context, bool tail) {
  if (context->MIN() != nullptr || context->MAX()) {
    if (tail) {
      std::stringstream s;
      s << "can't tail call min or max at "
        << global_context_.sourceFileAndLineNumber(context);
      ReportError(s.str());
    }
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
    VisitResult result =
        GenerateCall(context, callable_name, param_results, tail);
    if (tail) {
      result = {GetTypeOracle().GetNeverType(), ""};
    }
    return result;
  }
}

bool ImplementationVisitor::GenerateLabeledStatementBlocks(
    std::vector<TorqueParser::StatementBlockContext*>::const_iterator
        block_iterator,
    std::vector<TorqueParser::StatementBlockContext*>::const_iterator
        end_iterator,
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

void ImplementationVisitor::GenerateBranch(const VisitResult& condition,
                                           Label* true_label,
                                           Label* false_label) {
  GenerateIndent();
  source_out() << "Branch(" << condition.variable() << ", "
               << true_label->value() << ", " << false_label->value() << ");"
               << std::endl;
}

bool ImplementationVisitor::GenerateExpressionBranch(
    antlr4::ParserRuleContext* expression,
    const std::vector<Label*>& statement_labels,
    const std::vector<TorqueParser::StatementBlockContext*>& statement_blocks,
    Label* merge_label) {
  // Activate a new scope to define True/False catch labels
  Scope::Activator s(global_context_, expression);

  VisitResult expression_result = expression->accept(this);
  if (expression_result.type() == GetTypeOracle().GetBitType()) {
    GenerateBranch(expression_result, statement_labels[0], statement_labels[1]);
  } else {
    if (expression_result.type() != GetTypeOracle().GetNeverType()) {
      std::stringstream s;
      s << "unexpected return type " << expression_result.type()
        << " for branch expression at "
        << global_context_.sourceFileAndLineNumber(expression);
      ReportError(s.str());
    }
  }

  return GenerateLabeledStatementBlocks(statement_blocks.begin(),
                                        statement_blocks.end(),
                                        statement_labels, merge_label);
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
