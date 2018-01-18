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

antlrcpp::Any ImplementationVisitor::visitMacroDeclaration(
    CodeStubAssemblerParser::MacroDeclarationContext* context) {
  std::string macro_name = context->IDENTIFIER()->getSymbol()->getText();

  FullSignature signature =
      FileVisitor::visitMacroDeclaration(context).as<FullSignature>();
  TypeList list = {signature.parameter_types};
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
    source_out() << signature.return_type.GetGeneratedTNodeTypeName();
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
      GenerateIndent();
      source_out() << "Return(" << return_result.variable() << ");"
                   << std::endl;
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

  auto type_iterator = macro->signature().parameter_types.types->begin();
  bool first = true;
  for (auto name : (*macro->parameter_names())) {
    if (!first) {
      o << ", ";
    }
    const Value* parameter = LookupValue(context, name);
    o << type_iterator->GetGeneratedTypeName() << " " << parameter->value();
    type_iterator++;
    first = false;
  }

  o << ")";
}

antlrcpp::Any ImplementationVisitor::visitForOfLoop(
    CodeStubAssemblerParser::ForOfLoopContext* context) {
  Scope::Activator s(global_context_, context);
  VisitResult variable_result = context->variableDeclaration()->accept(this);
  VisitResult expression_result = context->expression()->accept(this);
  VisitResultPair range = context->forOfRange()->accept(this);
  if (range.first.type().IsVoid()) {
    range.first =
        VisitResult(GetTypeOracle().GetIntPtrType(), "IntPtrConstant(0)");
  }
  if (range.second.type().IsVoid()) {
    std::vector<VisitResult> parameters({expression_result});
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
               << "," << std::endl;
  GenerateIndent();
  source_out() << "[=](Node* index) {" << std::endl;

  GenerateIndent();
  source_out() << "TNode<IntPtrT> cast_index = UncheckedCast<IntPtrT>(index);"
               << std::endl;

  std::vector<VisitResult> parameters(
      {expression_result,
       VisitResult(GetTypeOracle().GetIntPtrType(), "cast_index")});
  VisitResult element_result = GenerateOperation(context, "[]", parameters);
  GenerateVariableDeclaration(
      context, VisitResult(variable_result.type(), variable_result.variable()),
      &element_result);

  context->statementBlock()->accept(this);

  GenerateIndent();
  source_out() << "}," << std::endl;
  GenerateIndent();
  source_out() << "1, CodeStubAssembler::INTPTR_PARAMETERS, "
                  "IndexAdvanceMode::kPost);"
               << std::endl;
  return GetTypeOracle().GetVoidType();
}

antlrcpp::Any ImplementationVisitor::visitTryCatch(
    CodeStubAssemblerParser::TryCatchContext* context) {
  Type try_result = GetTypeOracle().GetNeverType();
  std::vector<const Label*> catch_labels;
  // Output labels for the catch handlers and for the merge after the catch.
  {
    // Activate a new scope to see catch handler labels
    Scope::Activator s(global_context_, context);
    GenerateIndent();
    source_out() << "Label try_catch_done(this);" << std::endl;
    for (size_t i = 0; i < context->IDENTIFIER().size(); ++i) {
      std::string id = context->IDENTIFIER()[i]->getSymbol()->getText();
      const Label* label = Label::cast(LookupValue(context, id));
      catch_labels.push_back(label);
      GenerateIndent();
      source_out() << "Label " << label->value() << "_impl(this);" << std::endl;
      GenerateIndent();
      source_out() << "Label* " << label->value() << " = &" << label->value()
                   << "_impl;" << std::endl;
    }

    // Visit try
    ScopedIndent indent(*this);
    if (!context->statementBlock()[0]->accept(this).as<Type>().IsNever()) {
      try_result = GetTypeOracle().GetVoidType();
      GenerateIndent();
      source_out() << "Goto(&try_catch_done);" << std::endl;
    }
    USE(try_result);
  }

  // Visit and output the code for each catch block, one-by-one.
  for (size_t i = 1; i < context->statementBlock().size(); ++i) {
    const Label* label = catch_labels[i - 1];
    GenerateIndent();
    source_out() << "BIND(" << label->value() << ");" << std::endl;
    if (!context->statementBlock()[i]->accept(this).as<Type>().IsNever()) {
      try_result = GetTypeOracle().GetVoidType();
      GenerateIndent();
      source_out() << "Goto(&try_catch_done);" << std::endl;
    }
  }

  GenerateIndent();
  source_out() << "BIND(&try_catch_done);" << std::endl;
  return try_result;
  ;
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
