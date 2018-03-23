// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_DECLARATION_VISITOR_H_
#define V8_TORQUE_DECLARATION_VISITOR_H_

#include <set>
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

  void Visit(const Ast& ast) {
    for (const Declaration& decl : ast.declarations()) Visit(decl);
  }

  template <class Result>
  struct VisitFunctor {
    DeclarationVisitor* visitor;
    template <class T>
    Result operator()(T& node) {
      return visitor->Visit(node);
    }
  };

  void Visit(const Expression& expr) {
    return expr.TypeSwitch(VisitFunctor<void>{this});
  }
  void Visit(const LocationExpression& expr) {
    return expr.TypeSwitch(VisitFunctor<void>{this});
  }
  void Visit(const Statement& stmt) {
    return stmt.TypeSwitch(VisitFunctor<void>{this});
  }
  void Visit(const Declaration& decl) {
    return decl.TypeSwitch(VisitFunctor<void>{this});
  }

  void Visit(const ModuleDeclaration& decl) {
    Module* saved_module = module_;
    module_ = global_context_.GetModule(decl.name);
    Scope::Activator activator(module_->scope());
    for (const Declaration& child : decl.declarations) Visit(child);
    module_ = saved_module;
  }

  void Visit(const IdentifierExpression& expr) {}
  void Visit(const NumberLiteralExpression& expr) {}
  void Visit(const StringLiteralExpression& expr) {}
  void Visit(const CallExpression& expr) {
    for (const Expression& arg : expr.arguments) Visit(arg);
  }
  void Visit(const ElementAccessExpression& expr) {
    Visit(expr.array);
    Visit(expr.index);
  }
  void Visit(const FieldAccessExpression& expr) { Visit(expr.object); }
  void Visit(const CastExpression& expr) { Visit(expr.value); }
  void Visit(const BlockStatement& expr) {
    Scope::Activator s(global_context_, &expr);
    for (const Statement& stmt : expr.statements) Visit(stmt);
  }
  void Visit(const ExpressionStatement& stmt) { Visit(stmt.expression); }
  void Visit(const TailCallStatement& stmt) { Visit(stmt.call); }

  void Visit(const TypeDeclaration& decl) {
    std::string generates_class_name =
        decl.generates ? *decl.generates : decl.name;
    GetTypeOracle().RegisterTypeImpl(decl.name, generates_class_name,
                                     decl.extends ? &*decl.extends : nullptr);
  }

  void Visit(const ExternalBuiltinDeclaration& decl) {
    if (global_context_.verbose()) {
      std::cout << "found declaration of external builtin " << decl.name
                << " with signature ";
    }

    Signature signature = MakeSignature(decl.parameters, decl.return_type, {});

    if (signature.parameter_types.size() == 0 ||
        !signature.parameter_types[0].Is(CONTEXT_TYPE_STRING)) {
      std::stringstream stream;
      stream << "first parameter to builtin " << decl.name
             << " is not a context but should be at "
             << PositionAsString(decl.pos);
      ReportError(stream.str());
    }
    if (decl.javascript_linkage != decl.parameters.has_varargs) {
      if (decl.javascript_linkage) {
        std::stringstream stream;
        stream << "JavaScript builtin " << decl.name
               << " must have var args at " << PositionAsString(decl.pos);
        ReportError(stream.str());
      } else {
        std::stringstream stream;
        stream << "builtin " << decl.name
               << " with var args must be a JavaScript builtin at "
               << PositionAsString(decl.pos);
        ReportError(stream.str());
      }
    }
    TopScope()->DeclareBuiltin(decl.pos, decl.name, decl.javascript_linkage,
                               nullptr, signature);
  }

  void Visit(const ExternalRuntimeDeclaration& decl) {
    if (global_context_.verbose()) {
      std::cout << "found declaration of external runtime " << decl.name
                << " with signature ";
    }
    Type return_type = GetType(decl.return_type);
    TypeVector parameter_types = GetTypeVector(decl.parameters.types);
    if (parameter_types.size() == 0 ||
        !parameter_types[0].Is(CONTEXT_TYPE_STRING)) {
      std::stringstream stream;
      stream << "first parameter to runtime " << decl.name
             << " is not a context but should be at "
             << PositionAsString(decl.pos);
      ReportError(stream.str());
    }

    Signature signature{{}, std::move(parameter_types), return_type, {}, {}};
    TopScope()->DeclareRuntime(decl.pos, decl.name, nullptr,
                               std::move(signature));
  }

  void Visit(const ExternalMacroDeclaration& decl) {
    if (global_context_.verbose()) {
      std::cout << "found declaration of external macro " << decl.name
                << " with signature ";
    }

    Signature signature =
        MakeSignature(decl.parameters, decl.return_type, decl.throwing);

    TopScope()->DeclareMacro(decl.pos, decl.name, nullptr, signature);
    if (decl.op) {
      OperationHandler handler(
          {decl.name, signature.parameter_types, signature.return_type});
      auto i = global_context_.op_handlers_.find(*decl.op);
      if (i == global_context_.op_handlers_.end()) {
        global_context_.op_handlers_[*decl.op] =
            std::vector<OperationHandler>();
        i = global_context_.op_handlers_.find(*decl.op);
      }
      i->second.push_back(handler);
    }

    if (decl.implicit) {
      if (!decl.op || *decl.op != "cast<>") {
        std::stringstream s;
        s << "implicit can only be used with cast<> operator at "
          << PositionAsString(decl.pos) << "\n";
        ReportError(s.str());
      }

      const TypeVector& parameter_types = signature.parameter_types;
      if (parameter_types.size() != 1) {
        std::stringstream s;
        s << "implicit cast operators doesn't only have a single parameter at "
          << PositionAsString(decl.pos) << "\n";
        ReportError(s.str());
      }
      GetTypeOracle().RegisterImplicitConversion(signature.return_type,
                                                 parameter_types[0]);
    }
  }

  void Visit(const BuiltinDeclaration& decl);
  void Visit(const MacroDeclaration& decl);
  void Visit(const ReturnStatement& stmt);

  void Visit(const VarDeclarationStatement& stmt) {
    std::string variable_name = stmt.name;
    Type type = GetType(stmt.type);
    TopScope()->DeclareVariable(stmt.pos, variable_name, type);
    if (global_context_.verbose()) {
      std::cout << "declared variable " << variable_name << " with type "
                << type << "\n";
    }
    if (stmt.initializer) {
      Visit(*stmt.initializer);
      if (global_context_.verbose()) {
        std::cout << "variable has initialization expression at "
                  << PositionAsString(stmt.pos) << "\n";
      }
    }
  }

  void Visit(const ConstDeclaration& decl) {
    TopScope()->DeclareConstant(decl.name, GetType(decl.type), decl.literal);
  }

  void Visit(const LogicalOrExpression& expr) {
    {
      Scope::Activator s(global_context_, &*expr.left);
      TopScope()->DeclareLabel(expr.pos, kFalseExceptionName);
      Visit(expr.left);
    }
    Visit(expr.right);
  }

  void Visit(const LogicalAndExpression& expr) {
    {
      Scope::Activator s(global_context_, &*expr.left);
      TopScope()->DeclareLabel(expr.pos, kTrueExceptionName);
      Visit(expr.left);
    }
    Visit(expr.right);
  }

  template <class T>
  void DeclareExpressionForBranch(const T& node) {
    Scope::Activator s(global_context_, &*node);
    TopScope()->DeclareLabel(node->pos, kTrueExceptionName);
    TopScope()->DeclareLabel(node->pos, kFalseExceptionName);
    Visit(node);
  }

  void Visit(const ConditionalExpression& expr) {
    DeclareExpressionForBranch(expr.condition);
    PushControlSplit();
    Visit(expr.if_true);
    Visit(expr.if_false);
    auto changed_vars = PopControlSplit();
    global_context_.AddControlSplitChangedVariables(&expr, changed_vars);
  }

  void Visit(const IfStatement& stmt) {
    PushControlSplit();
    DeclareExpressionForBranch(stmt.condition);
    Visit(stmt.if_true);
    if (stmt.if_false) Visit(*stmt.if_false);
    auto changed_vars = PopControlSplit();
    global_context_.AddControlSplitChangedVariables(&stmt, changed_vars);
  }

  void Visit(const WhileStatement& stmt) {
    Scope::Activator s(global_context_, &stmt);
    DeclareExpressionForBranch(stmt.condition);
    PushControlSplit();
    Visit(stmt.body);
    auto changed_vars = PopControlSplit();
    global_context_.AddControlSplitChangedVariables(&stmt, changed_vars);
  }

  void Visit(const ForOfLoopStatement& stmt);

  void Visit(const AssignmentExpression& expr) {
    MarkLocationModified(expr.location);
    Visit(expr.location);
    Visit(expr.value);
  }

  void Visit(const BreakStatement& stmt) {}
  void Visit(const ContinueStatement& stmt) {}
  void Visit(const ThrowStatement& expr) {}

  void Visit(const ForLoopStatement& stmt) {
    Scope::Activator s(global_context_, &stmt);
    if (stmt.var_declaration) Visit(*stmt.var_declaration);
    PushControlSplit();
    DeclareExpressionForBranch(stmt.test);
    Visit(stmt.body);
    Visit(stmt.action);
    auto changed_vars = PopControlSplit();
    global_context_.AddControlSplitChangedVariables(&stmt, changed_vars);
  }

  void Visit(const IncrementDecrementExpression& expr) {
    MarkLocationModified(expr.location);
    Visit(expr.location);
  }

  void Visit(const TryCatchStatement& stmt);

  void GenerateHeader(std::string& file_name) {
    std::stringstream new_contents_stream;
    new_contents_stream
        << "#ifndef V8_BUILTINS_BUILTIN_DEFINITIONS_FROM_IDL_H_\n"
           "#define V8_BUILTINS_BUILTIN_DEFINITIONS_FROM_IDL_H_\n"
           "\n"
           "#define BUILTIN_LIST_FROM_IDL(CPP, API, TFJ, TFC, TFS, TFH, ASM) "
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
      new_contents_stream << ") \\\n";
    }
    new_contents_stream
        << "\n"
           "#endif  // V8_BUILTINS_BUILTIN_DEFINITIONS_FROM_IDL_H_\n";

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

  void MarkLocationModified(const LocationExpression& location) {
    if (const IdentifierExpression* id = location) {
      const Value* value = LookupValue(id->pos, id->name);
      if (value->IsVariable()) {
        const Variable* variable = Variable::cast(value);
        bool was_live = MarkVariableModified(variable);
        if (was_live && global_context_.verbose()) {
          std::cout << *variable << " was modified in control split at "
                    << PositionAsString(id->pos) << "\n";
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

  void DeclareParameterList(SourcePosition pos, const Signature& signature) {
    auto name_iterator = signature.parameter_names.begin();
    for (auto t : signature.parameter_types) {
      const std::string& name(*name_iterator++);
      TopScope()->DeclareParameter(pos, name,
                                   GetParameterVariableFromName(name), t);
    }
    size_t i = 0;
    for (auto e : signature.exceptions) {
      TopScope()->DeclareLabel(pos, e, signature.exception_labels[i++]);
    }
  }

  std::vector<Builtin*> defined_builtins_;
  std::vector<LiveAndChanged> live_and_changed_variables_;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_DECLARATION_VISITOR_H_
