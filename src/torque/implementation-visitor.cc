// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/implementation-visitor.h"

namespace v8 {
namespace internal {
namespace torque {

antlrcpp::Any ImplementationVisitor::visitBuiltinDeclaration(
    CodeStubAssemblerParser::BuiltinDeclarationContext* context) {
  std::string builtin_name = context->IDENTIFIER()->getSymbol()->getText();
  out() << "TF_BUILTIN(" << builtin_name << ", "
        << CamelifyString(CurrentModule()->name()) << "BuiltinsAssembler) {"
        << std::endl;
  Builtin* builtin = LookupBuiltin(context, builtin_name);
  if (builtin->IsJavaScript()) {
    GenerateIndent();
    out() << "Node* argc = Parameter(BuiltinDescriptor::kArgumentsCount);"
          << std::endl;
    GenerateIndent();
    out() << "CodeStubArguments args(this, ChangeInt32ToIntPtr(argc));"
          << std::endl;
    GenerateIndent();
    out() << "Node* receiver = args.GetReceiver();" << std::endl;
    GenerateIndent();
    out() << "auto args_ptr = &args;" << std::endl;
    GenerateIndent();
    out() << "USE(args_ptr);" << std::endl;
    GenerateIndent();
    out() << "USE(receiver);" << std::endl;
  }

  GlobalContext::CurrentCallActivator activator(global_context_, builtin);
  Scope::Activator activate(builtin->scope());
  context->parameterList()->accept(this);
  context->helperBody()->accept(this);
  out() << "}" << std::endl << std::endl;

  return defaultResult();
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
