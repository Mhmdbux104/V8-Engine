// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <iostream>

#include "CodeStubAssemblerBaseVisitor.h"
#include "CodeStubAssemblerLexer.h"
#include "antlr4-runtime.h"

using namespace antlr4;

static std::string CamelifyString(std::string underscore_string) {
  std::string result;
  bool word_beginning = true;
  for (auto current : underscore_string) {
    if (current == '_' || current == '-') {
      word_beginning = true;
      continue;
    }
    if (word_beginning) {
      current = toupper(current);
    }
    result += current;
    word_beginning = false;
  }
  return result;
}

static void ReplaceFileContentsIfDifferent(std::string& file_path,
                                           std::string& contents) {
  std::ifstream old_contents_stream(file_path.c_str());
  std::string old_contents;
  if (old_contents_stream.good()) {
    std::istreambuf_iterator<char> eos;
    old_contents =
        std::string(std::istreambuf_iterator<char>(old_contents_stream), eos);
    old_contents_stream.close();
  }
  if (old_contents.length() == 0 || old_contents != contents) {
    std::ofstream new_contents_stream;
    new_contents_stream.open(file_path.c_str());
    new_contents_stream << contents;
    new_contents_stream.close();
  }
}

class GlobalContext;

class Scope {
 public:
  Scope(GlobalContext& context);

  std::string DeclareVariable(const std::string& name) {
    std::string result(std::string("v") + std::to_string(scope_number_) + "_" +
                       name);
    lookup_[name] = result;
    return result;
  }
  void DeclareVerbatim(const std::string& name, const std::string& value) {
    lookup_[name] = value;
  }
  const std::string* Lookup(const std::string& name) {
    auto i = lookup_.find(name);
    if (i == lookup_.end()) {
      return nullptr;
    }
    return &(i->second);
  }

 private:
  int scope_number_;
  std::map<std::string, std::string> lookup_;
};

class Module {
 public:
  Module(const std::string& name, GlobalContext& context)
      : name_(name), scope_(context) {}
  const std::string& name() const { return name_; }
  std::ostream& implementation_stream() { return implementation_stream_; }
  std::string implementation() { return implementation_stream_.str(); }
  Scope* scope() { return &scope_; }

 private:
  std::string name_;
  Scope scope_;
  std::stringstream implementation_stream_;
};

class GlobalContext {
 public:
  GlobalContext()
      : next_scope_number_(0), default_module_("default-builtins", *this){};
  Module* GetDefaultModule() { return &default_module_; }
  Module* GetModule(std::string& name) {
    auto i = modules_.find(name);
    if (i != modules_.end()) {
      return i->second;
    }
    Module* module = new Module(name, *this);
    modules_[name] = module;
    return module;
  }
  int GetNextScopeNumber() { return next_scope_number_++; }

  auto GetModules() const { return modules_; }

 private:
  int next_scope_number_;
  Module default_module_;
  std::map<std::string, Module*> modules_;
};

Scope::Scope(GlobalContext& context)
    : scope_number_(context.GetNextScopeNumber()) {}

class BuiltinDeclarationVisitor : public CodeStubAssemblerBaseVisitor {
 public:
  BuiltinDeclarationVisitor(GlobalContext& global_context)
      : global_context_(global_context) {}

  virtual antlrcpp::Any visitBuiltin_declaration(
      CodeStubAssemblerParser::Builtin_declarationContext* ctx) override {
    std::string builtin_name(ctx->ID()->getSymbol()->getText());
    std::vector<std::string> parameters;
    for (auto parameter : ctx->parameter_list()->parameter()) {
      parameters.push_back(parameter->ID()->getSymbol()->getText());
    }
    BuiltinDescriptor builtin = {builtin_name, parameters};
    builtins_.push_back(builtin);
    auto body = ctx->function_body();
    return visitFunction_body(body);
  }

  virtual antlrcpp::Any visitModule_declaration(
      CodeStubAssemblerParser::Module_declarationContext* ctx) override {
    std::string module_name = ctx->ID()->getSymbol()->getText();
    global_context_.GetModule(module_name);
    return visitChildren(ctx);
  }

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
    for (auto builtin : builtins_) {
      new_contents_stream << "TFS(" << builtin.name;
      for (auto parameter : builtin.parameters) {
        new_contents_stream << ", k" << CamelifyString(parameter);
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
  GlobalContext& global_context_;

  struct BuiltinDescriptor {
    std::string name;
    std::vector<std::string> parameters;
  };

  std::vector<BuiltinDescriptor> builtins_;
};

class BuiltinImplementationVisitor : public CodeStubAssemblerBaseVisitor {
 public:
  BuiltinImplementationVisitor(GlobalContext& global_context)
      : global_context_(global_context),
        module_(global_context.GetDefaultModule()),
        current_scope_(module_->scope()) {}

  virtual antlrcpp::Any visitBuiltin_declaration(
      CodeStubAssemblerParser::Builtin_declarationContext* ctx) override {
    std::string builtin_name = ctx->ID()->getSymbol()->getText();
    out() << "TF_BUILTIN(" << builtin_name << ", "
          << CamelifyString(CurrentModule()->name()) << "BuiltinsAssembler) {"
          << std::endl;
    antlrcpp::Any result = visitChildren(ctx);
    out() << "}" << std::endl << std::endl;
    return result;
  }

  virtual antlrcpp::Any visitModule_declaration(
      CodeStubAssemblerParser::Module_declarationContext* ctx) override {
    std::string module_name = ctx->ID()->getSymbol()->getText();
    Module* saved_module = module_;
    module_ = global_context_.GetModule(module_name);

    out() << "#include \"src/builtins/builtins-" << module_name << "-gen.h\""
          << std::endl;
    out() << "#include \"src/builtins/builtins-utils-gen.h\"" << std::endl;
    out() << "#include \"src/builtins/builtins.h\"" << std::endl;
    out() << "#include \"src/code-factory.h\"" << std::endl;
    out() << "#include \"src/factory-inl.h\"" << std::endl;
    out() << "#include \"src/objects.h\"" << std::endl << std::endl;

    out() << "namespace v8 {" << std::endl
          << "namespace internal {" << std::endl
          << std::endl;

    antlrcpp::Any result = visitChildren(ctx);

    out() << "}  // namepsace internal" << std::endl
          << "}  // namespace v8" << std::endl
          << std::endl;

    module_ = saved_module;

    return result;
  }

  virtual antlrcpp::Any visitParameter(
      CodeStubAssemblerParser::ParameterContext* ctx) override {
    antlrcpp::Any result = visitChildren(ctx);
    std::string parameter_name = ctx->ID()->getSymbol()->getText();
    std::string variable = current_scope_->DeclareVariable(parameter_name);
    out() << "  Node* " << variable << " = Parameter(Descriptor::k"
          << CamelifyString(parameter_name) << ");" << std::endl;
    return result;
  }

  virtual antlrcpp::Any visitVerbatim_declaration(
      CodeStubAssemblerParser::Verbatim_declarationContext* ctx) override {
    std::string verbatim_name = ctx->ID()->getSymbol()->getText();
    std::string value = ctx->STRING()->getSymbol()->getText();
    current_scope_->DeclareVerbatim(verbatim_name,
                                    value.substr(1, value.length() - 2));
    antlrcpp::Any result = visitChildren(ctx);
    return result;
  }

  virtual antlrcpp::Any visitVariable(
      CodeStubAssemblerParser::VariableContext* ctx) override {
    std::string variable_name = ctx->ID()->getSymbol()->getText();
    std::string value = LookupVariable(variable_name);
    out() << value;
    antlrcpp::Any result = visitChildren(ctx);
    return result;
  }

  virtual antlrcpp::Any visitContext(
      CodeStubAssemblerParser::ContextContext* ctx) override {
    out() << "Parameter(Descriptor::kContext)";
    antlrcpp::Any result = visitChildren(ctx);
    return result;
  }

  virtual antlrcpp::Any visitFunction_call(
      CodeStubAssemblerParser::Function_callContext* ctx) override {
    std::string call_name = ctx->ID()->getSymbol()->getText();
    out() << "  " << call_name << "(";
    bool first = true;
    for (auto arg : ctx->argument_list()->argument()) {
      if (first) {
        first = false;
      } else {
        out() << ", ";
      }
      arg->accept(this);
    }
    out() << ");" << std::endl;
    return defaultResult();
  }

  void GenerateImplementation(const std::string& dir, Module* module) {
    std::string new_contents(module->implementation());
    std::string file_name =
        dir + "/builtins-" + module->name() + "-from-idl-gen.cc";
    ReplaceFileContentsIfDifferent(file_name, new_contents);
  }

 private:
  Module* CurrentModule() const { return module_; }
  const std::string& LookupVariable(const std::string& name) {
    static std::string unknown("<<unknown>>");
    const std::string* result = current_scope_->Lookup(name);
    if (result == nullptr) {
      return unknown;
    }
    return *result;
  }

  std::ostream& out() { return module_->implementation_stream(); }

  GlobalContext& global_context_;
  Module* module_;
  Scope* current_scope_;
};

class FailedParseErrorStrategy : public DefaultErrorStrategy {
 public:
  FailedParseErrorStrategy() : DefaultErrorStrategy(), failed_(false) {}
  virtual void reportError(Parser* recognizer,
                           const RecognitionException& e) override {
    DefaultErrorStrategy::reportError(recognizer, e);
    failed_ = true;
  }

  bool FailedParse() const { return failed_; }

 public:
  bool failed_;
};

int main(int argc, const char** argv) {
  GlobalContext global_context;
  std::string output_directory;
  std::vector<ANTLRFileStream*> streams;
  std::vector<CodeStubAssemblerLexer*> lexers;
  std::vector<CodeStubAssemblerParser*> parsers;
  std::vector<CodeStubAssemblerParser::FileContext*> files;
  size_t lexer_errors = 0;
  auto error_strategy = std::make_shared<FailedParseErrorStrategy>();
  for (int i = 1; i < argc; ++i) {
    // Check for options
    if (!strcmp("-o", argv[i])) {
      output_directory = argv[++i];
      continue;
    }

    // Otherwise it's a .csa file, parse it and remember the
    // syntax tree
    ANTLRFileStream* input = new ANTLRFileStream(argv[i]);
    streams.push_back(input);
    CodeStubAssemblerLexer* lexer = new CodeStubAssemblerLexer(input);
    lexers.push_back(lexer);
    CommonTokenStream* tokens = new CommonTokenStream(lexer);
    tokens->fill();
    lexer_errors += lexer->getNumberOfSyntaxErrors();
    CodeStubAssemblerParser* parser = new CodeStubAssemblerParser(tokens);
    parser->setErrorHandler(error_strategy);
    parsers.push_back(parser);
    auto context = parser->file();
    files.push_back(context);
  }

  if (lexer_errors != 0 || error_strategy->FailedParse()) {
    return -1;
  }

  if (output_directory.length() != 0) {
    {
      BuiltinDeclarationVisitor visitor(global_context);
      for (auto file : files) {
        visitor.visitFile(file);
      }
      std::string output_header_path = output_directory;
      output_header_path += "/builtin-definitions-from-idl.h";
      visitor.GenerateHeader(output_header_path);
    }

    {
      BuiltinImplementationVisitor visitor(global_context);
      for (auto file : files) {
        visitor.visitFile(file);
      }

      for (auto& module : global_context.GetModules()) {
        visitor.GenerateImplementation(output_directory, module.second);
      }
    }
  }

  return 0;
}
