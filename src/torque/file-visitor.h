// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_FILE_VISITOR_H_
#define V8_TORQUE_FILE_VISITOR_H_

#include <string>

#include "src/torque/CodeStubAssemblerBaseVisitor.h"
#include "src/torque/global-context.h"
#include "src/torque/types.h"
#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

class FileVisitor : public CodeStubAssemblerBaseVisitor {
 public:
  explicit FileVisitor(GlobalContext& global_context)
      : global_context_(global_context),
        module_(global_context.GetDefaultModule()) {
    global_context_.PushScope(module_->scope());
  }

  antlrcpp::Any visitParameter(
      CodeStubAssemblerParser::ParameterContext* context) override {
    Type type = context->type()->accept(this).as<Type>();
    std::string name(context->IDENTIFIER()->getSymbol()->getText());
    return NameAndType({name, type});
  }

  antlrcpp::Any visitParameterList(
      CodeStubAssemblerParser::ParameterListContext* context) override {
    ParameterList result;
    for (auto parameter : context->parameter()) {
      NameAndType name_and_type = parameter->accept(this);
      result.PushBack(name_and_type);
    }
    return result;
  }

  antlrcpp::Any visitModuleDeclaration(
      CodeStubAssemblerParser::ModuleDeclarationContext* context) override;

  antlrcpp::Any visitType(
      CodeStubAssemblerParser::TypeContext* context) override;

  antlrcpp::Any visitStatementScope(
      CodeStubAssemblerParser::StatementScopeContext* context) override;

  antlrcpp::Any visitMacroDeclaration(
      CodeStubAssemblerParser::MacroDeclarationContext* context) override;

  void visitSourceFile(SourceFileContext* context);

  Scope* TopScope() { return global_context_.TopScope(); }

  antlrcpp::Any aggregateResult(antlrcpp::Any aggregate,
                                const antlrcpp::Any& next) override {
    if (next.is<Type>() || next.is<TypeVector>()) {
      TypeVector type_list;
      if (aggregate.isNull()) {
        if (next.is<Type>()) return next;
      } else {
        if (aggregate.is<Type>()) {
          type_list.push_back({aggregate.as<Type>()});
        } else {
          type_list = aggregate.as<TypeVector>();
        }
      }
      antlrcpp::Any next_copy = next;
      if (next.is<TypeVector>()) {
        for (auto t : next_copy.as<TypeVector>()) {
          type_list.push_back(t);
        }
      } else {
        type_list.push_back(next_copy.as<Type>());
      }
      return type_list;
    } else if (next.is<NameAndType>() || next.is<ParameterList>()) {
      ParameterList name_and_types;
      if (aggregate.isNull()) {
        if (next.is<NameAndType>()) return next;
      } else {
        if (aggregate.is<NameAndType>()) {
          name_and_types.PushBack(aggregate.as<NameAndType>());
        } else {
          name_and_types = aggregate.as<ParameterList>();
        }
      }
      antlrcpp::Any next_copy = next;
      if (next.is<ParameterList>()) {
        ParameterList list(next_copy.as<ParameterList>());
        for (size_t i = 0; i < list.types_.size(); ++i) {
          NameAndType name_and_type({list.names_[i], list.types_[i]});
          name_and_types.PushBack(name_and_type);
        }
      } else {
        name_and_types.PushBack(next_copy.as<NameAndType>());
      }
      return name_and_types;
    }
    if (aggregate.isNull()) {
      return next;
    } else {
      return aggregate;
    }
  }

 protected:
  static constexpr const char* kTrueExceptionName = "True";
  static constexpr const char* kFalseExceptionName = "False";
  static constexpr const char* kReturnValueVariable = "_return";
  static constexpr const char* kBreakLabelName = "_break";
  static constexpr const char* kDoneLabelName = "_done";
  static constexpr const char* kContinueLabelName = "_continue";
  static constexpr const char* kForIndexValueVariable = "_for_index";

  Module* CurrentModule() const { return module_; }

  TypeOracle& GetTypeOracle() { return global_context_.GetTypeOracle(); }

  bool IsValueDeclared(antlr4::ParserRuleContext* context,
                       const std::string& id) {
    return global_context_.Lookup(id) != nullptr;
  }

  Value* LookupValue(antlr4::ParserRuleContext* context,
                     const std::string& id) {
    Declarable* declarable = global_context_.Lookup(id);
    if (declarable != nullptr) {
      if (declarable->IsValue()) {
        return Value::cast(declarable);
      }
      ReportError(id + " referenced at " +
                  global_context_.sourceFileAndLineNumber(context) +
                  " is not a variable, parameter or verbatim");
    }
    ReportError(std::string("identifier ") + id + " referenced at " +
                global_context_.sourceFileAndLineNumber(context) +
                " is not defined");
    return nullptr;
  }

  Callable* LookupCall(antlr4::ParserRuleContext* context,
                       const std::string& name,
                       const TypeVector& parameter_types) {
    Declarable* declarable = global_context_.Lookup(name);
    if (declarable != nullptr) {
      if (declarable->IsBuiltin()) {
        return Builtin::cast(declarable);
      } else if (declarable->IsRuntime()) {
        return Runtime::cast(declarable);
      } else if (declarable->IsMacroList()) {
        for (auto m : MacroList::cast(declarable)->list()) {
          if (GetTypeOracle().IsCompatableSignature(
                  m->signature().parameter_types, parameter_types)) {
            return m;
          }
        }
      }
    }
    std::stringstream stream;
    stream << "cannot find macro, builtin or runtime call " << name
           << " matching parameter types " << parameter_types;
    ReportError(stream.str());
    return nullptr;
  }

  Macro* LookupMacro(antlr4::ParserRuleContext* context,
                     const std::string& name,
                     const TypeVector& parameter_types) {
    Declarable* declarable = global_context_.Lookup(name);
    if (declarable != nullptr) {
      if (declarable->IsMacroList()) {
        for (auto m : MacroList::cast(declarable)->list()) {
          if (m->signature().parameter_types == parameter_types) {
            return m;
          }
        }
      }
    }
    std::stringstream stream;
    stream << "macro " << name << " with parameter types " << parameter_types
           << " referenced at "
           << global_context_.sourceFileAndLineNumber(context)
           << " is not defined";
    ReportError(stream.str());
    return nullptr;
  }

  Builtin* LookupBuiltin(antlr4::ParserRuleContext* context,
                         const std::string& name) {
    Declarable* declarable = global_context_.Lookup(name);
    if (declarable != nullptr) {
      if (declarable->IsBuiltin()) {
        return Builtin::cast(declarable);
      }
      ReportError(name + " referenced at " +
                  global_context_.sourceFileAndLineNumber(context) +
                  " is not a builtin");
    }
    ReportError(std::string("builtin ") + name + " referenced at " +
                global_context_.sourceFileAndLineNumber(context) +
                " is not defined");
    return nullptr;
  }

  std::string GetLabelFromException(const std::string& exception) {
    return std::string("exception_") + exception;
  }

  std::string GetParameterVariableFromName(const std::string& name) {
    return std::string("p_") + name;
  }

  FullSignature AcceptFullSignature(
      CodeStubAssemblerParser::ParameterListContext* parameters,
      CodeStubAssemblerParser::TypeListContext* types,
      CodeStubAssemblerParser::OptionalTypeContext* optional_return,
      CodeStubAssemblerParser::OptionalThrowsContext* exceptions);

  GlobalContext& global_context_;
  Callable* current_callable_;
  Module* module_;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_FILE_VISITOR_H_
