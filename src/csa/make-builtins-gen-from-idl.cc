// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <iostream>

#include "./CodeStubAssemblerBaseVisitor.h"
#include "./CodeStubAssemblerLexer.h"
#include "./antlr4-runtime.h"

namespace antlr4 {

static void ReportError(const std::string& error) {
  std::cerr << error;
  throw error;
}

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
struct SourceFileContext {
  std::string name;
  ANTLRFileStream* stream;
  CodeStubAssemblerLexer* lexer;
  CommonTokenStream* tokens;
  CodeStubAssemblerParser* parser;
  CodeStubAssemblerParser::FileContext* file;

  std::string sourceFileAndLineNumber(ParserRuleContext* ctx) {
    misc::Interval i = ctx->getSourceInterval();
    auto token = tokens->get(i.a);
    size_t line = token->getLine();
    size_t pos = token->getCharPositionInLine();
    return name + ":" + std::to_string(line) + ":" + std::to_string(pos);
  }
};

struct Type {
  size_t id;
};

static const char* TypeToString(Type t) {
  switch (t.id) {
    case CodeStubAssemblerParser::VOID_TYPE:
      return "void";
    case CodeStubAssemblerParser::TAGGED_TYPE:
      return "tagged";
    case CodeStubAssemblerParser::CONTEXT_TYPE:
      return "Context";
    case CodeStubAssemblerParser::OBJECT_TYPE:
      return "Object";
    case CodeStubAssemblerParser::VERBATIM_TYPE:
      return "verbatim";
    case CodeStubAssemblerParser::BOOL_TYPE:
      return "bool";
    default:
      return "<<unknown type>>";
  }
}

std::ostream& operator<<(std::ostream& os, Type t) {
  os << TypeToString(t);
  return os;
}

typedef std::vector<Type> TypeVector;

std::ostream& operator<<(std::ostream& os, const TypeVector& types) {
  bool first = true;
  for (auto t : types) {
    if (first) {
      first = false;
    } else {
      os << ", ";
    }
    os << t;
  }
  return os;
}

struct TypeList {
  TypeVector* types;
};

std::ostream& operator<<(std::ostream& os, const TypeList& list) {
  os << '(' << (*list.types) << ')';
  return os;
}

static bool IsAssignable(Type assign_to_type, Type value_type) {
  if (assign_to_type.id == value_type.id) return true;
  return false;
}

static bool CanCall(TypeList callee, TypeList caller) {
  if (callee.types->size() != caller.types->size()) return false;
  size_t i = 0;
  for (auto t : (*callee.types)) {
    if (!IsAssignable(t, (*caller.types)[i])) return false;
    ++i;
  }
  return true;
}

struct TypeSignature {
  Type return_type;
  TypeList parameter_types;
};

std::ostream& operator<<(std::ostream& os, const TypeSignature& sig) {
  os << sig.return_type << '(' << sig.parameter_types << ')';
  return os;
}

struct NameAndType {
  std::string name;
  Type type;
};

typedef std::vector<std::string> NameVector;

struct ParameterList {
  NameVector* names;
  TypeVector* types;
  void PushBack(const NameAndType& name_and_type) {
    (*names).push_back(name_and_type.name);
    (*types).push_back(name_and_type.type);
  }
  NameAndType GetNameAndType(size_t i) {
    return NameAndType({(*names)[i], (*types)[i]});
  }
};

std::ostream& operator<<(std::ostream& os, const ParameterList& parameters) {
  bool first = true;
  size_t i = 0;
  for (auto p : (*parameters.names)) {
    if (first) {
      first = false;
    } else {
      os << ", ";
    }
    Type t = (*parameters.types)[i++];
    os << p << ": " << t;
  }
  return os;
}

struct NameAndTypeSignature {
  Type return_type;
  ParameterList name_and_types;
};

class Declarable;
class Function;
class Builtin;
class Variable;
class Parameter;
class Verbatim;

class Scope {
 public:
  explicit Scope(GlobalContext& global_context);

  Function* DeclareFunction(ParserRuleContext* ctx, const std::string& name,
                            Scope* scope, TypeSignature signature,
                            const NameVector* parameter_names = nullptr);

  Builtin* DeclareBuiltin(ParserRuleContext* ctx, const std::string& name,
                          Scope* scope, TypeSignature signature,
                          const NameVector* parameter_names = nullptr);

  Variable* DeclareVariable(ParserRuleContext* ctx, const std::string& var,
                            Type type);

  Parameter* DeclareParameter(ParserRuleContext* ctx, const std::string& name,
                              Type type);

  void DeclareVerbatim(const std::string& name, const std::string& value);

  Declarable* Lookup(const std::string& name) {
    auto i = lookup_.find(name);
    if (i == lookup_.end()) {
      return nullptr;
    }
    return i->second;
  }

  void Stream(std::ostream& stream) const {
    stream << "scope " << std::to_string(scope_number_) << " {";
    for (auto c : lookup_) {
      stream << c.first << ",";
    }
    stream << "}";
  }

  GlobalContext& global_context() const { return global_context_; }

  class Activator;

 private:
  void CheckAlreadyDeclared(ParserRuleContext* ctx, const std::string& name,
                            const char* new_type);

  GlobalContext& global_context_;
  int scope_number_;
  std::map<std::string, Declarable*> lookup_;
};

std::ostream& operator<<(std::ostream& os, const Scope& scope) {
  scope.Stream(os);
  return os;
}

class Declarable {
 public:
  virtual ~Declarable() {}
  enum Kind { kVariable = 0, kParameter, kFunction, kBuiltin, kVerbatim };
  explicit Declarable(Kind kind) : kind_(kind) {}
  Kind kind() const { return kind_; }
  bool IsFunction() const { return kind() == kFunction; }
  bool IsBuiltin() const { return kind() == kBuiltin; }
  bool IsParameter() const { return kind() == kParameter; }
  bool IsVariable() const { return kind() == kVariable; }
  bool IsVerbatim() const { return kind() == kVerbatim; }
  bool IsValue() const { return IsVariable() || IsVerbatim() || IsParameter(); }
  virtual const char* type_name() const { return "<<unknown>>"; }

 private:
  Kind kind_;
};

#define DECLARE_DECLARABLE_BOILERPLATE(x, y)           \
  static x* cast(Declarable* declarable) {             \
    assert(declarable->Is##x());                       \
    return static_cast<x*>(declarable);                \
  }                                                    \
  static const x* cast(const Declarable* declarable) { \
    assert(declarable->Is##x());                       \
    return static_cast<const x*>(declarable);          \
  }                                                    \
  const char* type_name() const override { return #y; }

class Value : public Declarable {
 public:
  Value(Kind kind, Type type) : Declarable(kind), type_(type) {}
  virtual const std::string& value() const = 0;
  DECLARE_DECLARABLE_BOILERPLATE(Value, value);
  Type type() const { return type_; }

 private:
  Type type_;
};

class Parameter : public Value {
 public:
  Parameter(const std::string& name, Type type)
      : Value(Declarable::kParameter, type), name_(name) {}
  DECLARE_DECLARABLE_BOILERPLATE(Parameter, parameter);
  const std::string& value() const override { return name_; }

 private:
  std::string name_;
};

class Variable : public Value {
 public:
  Variable(const std::string& name, Type type)
      : Value(Declarable::kVariable, type), name_(name) {}
  DECLARE_DECLARABLE_BOILERPLATE(Variable, variable);
  const std::string& value() const override { return name_; }

 private:
  std::string name_;
};

class Verbatim : public Value {
 public:
  explicit Verbatim(const std::string& value)
      : Value(Declarable::kVerbatim,
              Type({CodeStubAssemblerParser::VERBATIM_TYPE})),
        value_(value) {}
  DECLARE_DECLARABLE_BOILERPLATE(Verbatim, verbatim);
  const std::string& value() const override { return value_; }

 private:
  std::string value_;
};

#undef DECLARE_DECLARABLE_BOILERPLATE

class Function : public Declarable {
 public:
  Function(const std::string& name, Scope* scope, TypeSignature signature,
           const NameVector* parameter_names = nullptr)
      : Function(Declarable::kFunction, name, scope, signature,
                 parameter_names) {}
  static Function* cast(Declarable* declarable) {
    assert(declarable->IsFunction() || declarable->IsBuiltin());
    return static_cast<Function*>(declarable);
  }
  static const Function* cast(const Declarable* declarable) {
    assert(declarable->IsFunction() || declarable->IsBuiltin());
    return static_cast<const Function*>(declarable);
  }
  Scope* scope() const { return scope_; }
  const std::string& name() const { return name_; }
  const TypeSignature& signature() const { return signature_; }
  const NameVector* parameter_names() const { return parameter_names_; }

 protected:
  Function(Declarable::Kind type, const std::string& name, Scope* scope,
           TypeSignature signature, const NameVector* parameter_names)
      : Declarable(type),
        name_(name),
        scope_(scope),
        signature_(signature),
        parameter_names_(parameter_names) {}

 private:
  std::string name_;
  Scope* scope_;
  TypeSignature signature_;
  const NameVector* parameter_names_;
};

std::ostream& operator<<(std::ostream& os, const Function& f) {
  os << "function " << f.signature().return_type << " " << f.name()
     << f.signature().parameter_types;
  return os;
}

class Builtin : public Function {
 public:
  Builtin(const std::string& name, Scope* scope, TypeSignature signature,
          const NameVector* parameter_names = nullptr)
      : Function(Declarable::kBuiltin, name, scope, signature,
                 parameter_names) {}
  static Builtin* cast(Declarable* declarable) {
    assert(declarable->IsBuiltin());
    return static_cast<Builtin*>(declarable);
  }
  static const Builtin* cast(const Declarable* declarable) {
    assert(declarable->IsBuiltin());
    return static_cast<const Builtin*>(declarable);
  }
};

std::ostream& operator<<(std::ostream& os, const Builtin& b) {
  os << "builtin " << b.signature().return_type << " " << b.name()
     << b.signature().parameter_types;
  return os;
}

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
      : verbose_(false),
        next_scope_number_(0),
        next_label_number_(0),
        default_module_("default-builtins", *this),
        current_source_file_context_(nullptr) {}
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
  int GetNextLabelNumber() { return next_label_number_++; }

  auto GetModules() const { return modules_; }

  Scope* GetStatementScope(
      CodeStubAssemblerParser::Statement_scopeContext* context) {
    auto i = statement_scopes_.find(context);
    if (i != statement_scopes_.end()) return i->second;
    Scope* new_scope = new Scope(*this);
    statement_scopes_[context] = new_scope;
    return new_scope;
  }

  Scope* TopScope() const { return scopes_.back(); }

  Declarable* Lookup(const std::string& name) const {
    auto e = scopes_.rend();
    auto c = scopes_.rbegin();
    while (c != e) {
      Declarable* result = (*c)->Lookup(name);
      if (result != nullptr) return result;
      ++c;
    }

    return nullptr;
  }

  void PushScope(Scope* scope) { scopes_.push_back(scope); }

  void PopScope() { scopes_.pop_back(); }

  void SetVerbose() { verbose_ = true; }
  bool verbose() const { return verbose_; }

  void SetSourceFileContext(SourceFileContext* context) {
    current_source_file_context_ = context;
  }

  std::string sourceFileAndLineNumber(ParserRuleContext* ctx) {
    return current_source_file_context_->sourceFileAndLineNumber(ctx);
  }

 private:
  bool verbose_;
  int next_scope_number_;
  int next_label_number_;
  Module default_module_;
  std::vector<Scope*> scopes_;
  SourceFileContext* current_source_file_context_;
  std::map<CodeStubAssemblerParser::Statement_scopeContext*, Scope*>
      statement_scopes_;
  std::map<std::string, Module*> modules_;
};

class Scope::Activator {
 public:
  explicit Activator(Scope* scope) : scope_(scope) {
    scope->global_context().PushScope(scope);
  }
  ~Activator() { scope_->global_context().PopScope(); }

 private:
  Scope* scope_;
};

Scope::Scope(GlobalContext& global_context)
    : global_context_(global_context),
      scope_number_(global_context.GetNextScopeNumber()) {}

Function* Scope::DeclareFunction(ParserRuleContext* ctx,
                                 const std::string& name, Scope* scope,
                                 TypeSignature signature,
                                 const NameVector* parameter_names) {
  CheckAlreadyDeclared(ctx, name, "function");
  Function* result = new Function(name, scope, signature, parameter_names);
  lookup_[name] = result;
  if (global_context_.verbose()) {
    std::cout << "declared " << *result << std::endl;
  }
  return result;
}

Builtin* Scope::DeclareBuiltin(ParserRuleContext* ctx, const std::string& name,
                               Scope* scope, TypeSignature signature,
                               const NameVector* parameter_names) {
  CheckAlreadyDeclared(ctx, name, "builtin");
  Builtin* result = new Builtin(name, scope, signature, parameter_names);
  lookup_[name] = result;
  if (global_context_.verbose()) {
    std::cout << "declared " << *result << std::endl;
  }
  return result;
}

Variable* Scope::DeclareVariable(ParserRuleContext* ctx, const std::string& var,
                                 Type type) {
  std::string name(std::string("v") + "_" + var +
                   std::to_string(scope_number_));
  CheckAlreadyDeclared(ctx, var, "variable");
  Variable* result = new Variable(name, type);
  lookup_[var] = result;
  if (global_context_.verbose()) {
    std::cout << "declared " << var << " (type " << type << ")" << std::endl;
  }
  return result;
}

Parameter* Scope::DeclareParameter(ParserRuleContext* ctx,
                                   const std::string& name, Type type) {
  CheckAlreadyDeclared(ctx, name, "parameter");
  std::string mangled_name(std::string("p_") + name);
  Parameter* result = new Parameter(mangled_name, type);
  lookup_[name] = result;
  return result;
}

void Scope::DeclareVerbatim(const std::string& name, const std::string& value) {
  if (lookup_.find(name) != lookup_.end()) {
    ReportError(name + " declared multiple times");
  }
  lookup_[name] = new Verbatim(value);
}

void Scope::CheckAlreadyDeclared(ParserRuleContext* ctx,
                                 const std::string& name,
                                 const char* new_type) {
  auto i = lookup_.find(name);
  if (i != lookup_.end()) {
    std::stringstream s;
    s << "cannot redeclare " << name << " (type " << new_type << ") at "
      << global_context_.sourceFileAndLineNumber(ctx)
      << " (it's already declared as a " << i->second->type_name() << ")"
      << std::endl;
    ReportError(s.str());
  }
}

class FileVisitor : public CodeStubAssemblerBaseVisitor {
 public:
  explicit FileVisitor(GlobalContext& global_context)
      : global_context_(global_context),
        module_(global_context.GetDefaultModule()) {
    global_context_.PushScope(module_->scope());
  }

  antlrcpp::Any visitModule_declaration(
      CodeStubAssemblerParser::Module_declarationContext* ctx) override {
    std::string module_name = ctx->ID()->getSymbol()->getText();
    Module* saved_module = module_;
    module_ = global_context_.GetModule(module_name);
    Scope::Activator activator(module_->scope());
    auto result = visitChildren(ctx);
    module_ = saved_module;
    return result;
  }

  antlrcpp::Any visitStatement_scope(
      CodeStubAssemblerParser::Statement_scopeContext* ctx) override {
    Scope* scope = global_context_.GetStatementScope(ctx);
    Scope::Activator activator(scope);
    return visitChildren(ctx);
  }

  void visitSourceFile(SourceFileContext* context) {
    global_context_.SetSourceFileContext(context);
    visitFile(context->file);
  }

  Scope* TopScope() { return global_context_.TopScope(); }

 protected:
  Module* CurrentModule() const { return module_; }

  const Value* LookupValue(const std::string& val) {
    const Declarable* declarable = global_context_.Lookup(val);
    if (declarable != nullptr) {
      if (declarable->IsValue()) {
        return Value::cast(declarable);
      }
      ReportError(val + " has the wrong type (expected {variable, verbatim})");
    }
    ReportError(val + " is not defined");
    return nullptr;
  }

  Function* LookupFunction(ParserRuleContext* ctx, const std::string& name) {
    Declarable* declarable = global_context_.Lookup(name);
    if (declarable != nullptr) {
      if (declarable->IsFunction() || declarable->IsBuiltin()) {
        return Function::cast(declarable);
      }
      ReportError(name + " referenced at " +
                  global_context_.sourceFileAndLineNumber(ctx) +
                  " is not a function or builtin");
    }
    ReportError(std::string("function or builtin ") + name + " referenced at " +
                global_context_.sourceFileAndLineNumber(ctx) +
                " is not defined");
    return nullptr;
  }

  GlobalContext& global_context_;
  Module* module_;
};

class DeclarationAndTypeCheckVisitor : public FileVisitor {
 public:
  explicit DeclarationAndTypeCheckVisitor(GlobalContext& global_context)
      : FileVisitor(global_context) {}

  antlrcpp::Any visitExternal_builtin(
      CodeStubAssemblerParser::External_builtinContext* ctx) override {
    std::string builtin_name(ctx->ID()->getSymbol()->getText());
    if (global_context_.verbose()) {
      std::cout << "beginning declration of external builtin " << builtin_name
                << " signature ";
    }
    Type return_type = ctx->type_or_void()->accept(this).as<Type>();
    TypeList parameter_types = ctx->type_list()->accept(this).as<TypeList>();
    TypeSignature signature = {return_type, parameter_types};
    TopScope()->DeclareBuiltin(ctx, builtin_name, nullptr, signature);
    return defaultResult();
  };

  antlrcpp::Any visitExternal_function(
      CodeStubAssemblerParser::External_functionContext* ctx) override {
    std::string function_name(ctx->ID()->getSymbol()->getText());
    if (global_context_.verbose()) {
      std::cout << "beginning declration of external function " << function_name
                << " signature ";
    }
    Type return_type = ctx->type_or_void()->accept(this).as<Type>();
    if (global_context_.verbose()) {
      std::cout << return_type;
    }
    TypeList parameter_types = ctx->type_list()->accept(this).as<TypeList>();
    TypeSignature signature = {return_type, parameter_types};
    TopScope()->DeclareFunction(ctx, function_name, nullptr, signature);
    return defaultResult();
  };

  antlrcpp::Any visitBuiltin_declaration(
      CodeStubAssemblerParser::Builtin_declarationContext* ctx) override {
    std::string builtin_name(ctx->ID()->getSymbol()->getText());
    if (global_context_.verbose()) {
      std::cout << "beginning declaration of builtin " << builtin_name
                << std::endl;
    }
    Scope* enclosing_scope = TopScope();
    Type return_type = ctx->type_or_void()->accept(this).as<Type>();
    if (global_context_.verbose()) {
      std::cout << "return type for " << builtin_name << " is " << return_type
                << std::endl;
    }
    Scope* new_scope = new Scope(global_context_);
    Scope::Activator s(new_scope);
    auto parameter_list_result = ctx->parameter_list()->accept(this);
    ParameterList name_and_types = parameter_list_result.as<ParameterList>();
    if (global_context_.verbose()) {
      std::cout << builtin_name << " has parameter list " << name_and_types
                << std::endl;
    }
    TypeSignature signature = {return_type, {name_and_types.types}};
    Builtin* builtin = enclosing_scope->DeclareBuiltin(
        ctx, builtin_name, new_scope, signature, name_and_types.names);
    defined_builtins_.push_back(builtin);
    return ctx->function_body()->accept(this);
  };

  antlrcpp::Any visitVerbatim_declaration(
      CodeStubAssemblerParser::Verbatim_declarationContext* ctx) override {
    std::string verbatim_name = ctx->ID()->getSymbol()->getText();
    std::string value = ctx->STRING()->getSymbol()->getText();
    TopScope()->DeclareVerbatim(verbatim_name,
                                value.substr(1, value.length() - 2));
    return visitChildren(ctx);
  }

  antlrcpp::Any visitVariable_declaration(
      CodeStubAssemblerParser::Variable_declarationContext* ctx) override {
    std::string variable_name = ctx->ID()->getSymbol()->getText();
    Type type = ctx->type()->accept(this).as<Type>();
    if (ctx->expression() != nullptr) {
      Type initializer_type = ctx->expression()->accept(this).as<Type>();
      if (!IsAssignable(type, initializer_type)) {
        std::stringstream s;
        s << "cannot initialize variable " << variable_name << " of type "
          << type << " to a value of type " << initializer_type << " at "
          << global_context_.sourceFileAndLineNumber(ctx) << std::endl;
        ReportError(s.str());
      }
    }
    TopScope()->DeclareVariable(ctx, variable_name, type);
    return type;
  }

  antlrcpp::Any visitType_list(
      CodeStubAssemblerParser::Type_listContext* ctx) override {
    auto result_untyped = FileVisitor::visitType_list(ctx);
    TypeList result;
    if (result_untyped.isNull()) {
      result.types = new TypeVector();
    } else if (result_untyped.is<Type>()) {
      result.types = new TypeVector();
      result.types->push_back(result_untyped.as<Type>());
    } else {
      result = result_untyped.as<TypeList>();
    }
    if (global_context_.verbose()) {
      std::cout << result << std::endl;
    }
    return result;
  }

  antlrcpp::Any visitArgument_list(
      CodeStubAssemblerParser::Argument_listContext* ctx) override {
    auto result_untyped = FileVisitor::visitArgument_list(ctx);
    TypeList result;
    if (result_untyped.isNull()) {
      result.types = new TypeVector();
    } else if (result_untyped.is<Type>()) {
      result.types = new TypeVector();
      result.types->push_back(result_untyped.as<Type>());
    } else {
      result = result_untyped.as<TypeList>();
    }
    if (global_context_.verbose()) {
      std::cout << result << std::endl;
    }
    return result;
  }

  antlrcpp::Any visitType(CodeStubAssemblerParser::TypeContext* ctx) override {
    assert(antlrcpp::is<tree::TerminalNode*>(ctx->children[0]));
    tree::TerminalNode* tnode =
        dynamic_cast<tree::TerminalNode*>(ctx->children[0]);
    Token* symbol = tnode->getSymbol();
    return Type({symbol->getType()});
  }

  antlrcpp::Any visitType_or_void(
      CodeStubAssemblerParser::Type_or_voidContext* ctx) override {
    if (ctx->type() != nullptr) {
      return ctx->type()->accept(this);
    } else {
      return Type({ctx->VOID_TYPE()->getSymbol()->getType()});
    }
  }

  antlrcpp::Any visitParameter(
      CodeStubAssemblerParser::ParameterContext* ctx) override {
    Type type = ctx->type() != nullptr
                    ? ctx->type()->accept(this).as<Type>()
                    : Type({CodeStubAssemblerParser::TAGGED_TYPE});
    std::string name(ctx->ID()->getSymbol()->getText());
    TopScope()->DeclareParameter(ctx, name, type);
    NameAndType result({name, type});
    return result;
  }

  antlrcpp::Any visitParameter_list(
      CodeStubAssemblerParser::Parameter_listContext* ctx) override {
    auto result_untyped = FileVisitor::visitParameter_list(ctx);
    ParameterList result;
    if (result_untyped.isNull()) {
      result.names = new std::vector<std::string>();
      result.types = new TypeVector();
    } else if (result_untyped.is<NameAndType>()) {
      NameAndType name_and_type = result_untyped.as<NameAndType>();
      result.names = new std::vector<std::string>();
      result.types = new TypeVector();
      result.names->push_back(name_and_type.name);
      result.types->push_back(name_and_type.type);
    } else {
      result = result_untyped.as<ParameterList>();
    }
    if (global_context_.verbose()) {
      std::cout << result << std::endl;
    }
    return result;
  }

  antlrcpp::Any visitValue(
      CodeStubAssemblerParser::ValueContext* ctx) override {
    std::string variable_name = ctx->ID()->getSymbol()->getText();
    return LookupValue(variable_name)->type();
  }

  antlrcpp::Any visitContext(
      CodeStubAssemblerParser::ContextContext* ctx) override {
    return Type({CodeStubAssemblerParser::CONTEXT_TYPE});
  }

  antlrcpp::Any visitFunction_call_statement(
      CodeStubAssemblerParser::Function_call_statementContext* ctx) override {
    auto result = FileVisitor::visitFunction_call_statement(ctx);
    Function* function =
        LookupFunction(ctx, ctx->function_call()->ID()->getSymbol()->getText());
    if (function->signature().return_type.id !=
            CodeStubAssemblerParser::VOID_TYPE &&
        ctx->non_void_ignore() == nullptr) {
      std::stringstream stream;
      stream << "return value of call to " << function->name() << " is ("
             << function->signature().return_type << ") and ignored at "
             << global_context_.sourceFileAndLineNumber(ctx);
      ReportError(stream.str());
    }
    return result;
  }

  antlrcpp::Any visitFunction_call(
      CodeStubAssemblerParser::Function_callContext* ctx) override {
    Function* function = LookupFunction(ctx, ctx->ID()->getSymbol()->getText());
    if (global_context_.verbose()) {
      std::cout << "checking types to function call " << function->name()
                << " with argument types ";
    }
    auto parameter_list = ctx->argument_list()->accept(this).as<TypeList>();
    if (!CanCall(parameter_list, function->signature().parameter_types)) {
      std::stringstream stream;
      stream << *function << " cannot be called with parameter types "
             << parameter_list << " at "
             << global_context_.sourceFileAndLineNumber(ctx);
      ReportError(stream.str());
    }
    return function->signature().return_type;
  }

  antlrcpp::Any aggregateResult(antlrcpp::Any aggregate,
                                const antlrcpp::Any& next) override {
    if (next.is<Type>() || next.is<TypeList>()) {
      TypeList type_list({nullptr});
      if (aggregate.isNull()) {
        if (next.is<Type>()) return next;
        type_list.types = new TypeVector();
      } else {
        if (aggregate.is<Type>()) {
          type_list.types = new TypeVector();
          type_list.types->push_back(aggregate.as<Type>());
        } else {
          type_list = aggregate.as<TypeList>();
        }
      }
      antlrcpp::Any next_copy = next;
      if (next.is<TypeList>()) {
        for (auto t : *(next_copy.as<TypeList>().types)) {
          type_list.types->push_back(t);
        }
      } else {
        type_list.types->push_back(next_copy.as<Type>());
      }
      return type_list;
    } else if (next.is<NameAndType>() || next.is<ParameterList>()) {
      ParameterList name_and_types;
      if (aggregate.isNull()) {
        if (next.is<NameAndType>()) return next;
        name_and_types.types = new TypeVector();
        name_and_types.names = new NameVector();
      } else {
        if (aggregate.is<NameAndType>()) {
          name_and_types.types = new TypeVector();
          name_and_types.names = new NameVector();
          name_and_types.PushBack(aggregate.as<NameAndType>());
        } else {
          name_and_types = aggregate.as<ParameterList>();
        }
      }
      antlrcpp::Any next_copy = next;
      if (next.is<ParameterList>()) {
        ParameterList list(next_copy.as<ParameterList>());
        for (size_t i = 0; i < list.types->size(); ++i) {
          NameAndType name_and_type({(*list.names)[i], (*list.types)[i]});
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
      new_contents_stream << "TFS(" << builtin->name();
      for (auto parameter : (*builtin->parameter_names())) {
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
  std::vector<Builtin*> defined_builtins_;
};

class BuiltinImplementationVisitor : public FileVisitor {
 public:
  explicit BuiltinImplementationVisitor(GlobalContext& global_context)
      : FileVisitor(global_context) {}

  antlrcpp::Any visitBuiltin_declaration(
      CodeStubAssemblerParser::Builtin_declarationContext* ctx) override {
    std::string builtin_name = ctx->ID()->getSymbol()->getText();
    out() << "TF_BUILTIN(" << builtin_name << ", "
          << CamelifyString(CurrentModule()->name()) << "BuiltinsAssembler) {"
          << std::endl;
    Function* builtin = LookupFunction(ctx, builtin_name);
    Scope::Activator activate(builtin->scope());
    visitChildren(ctx);
    out() << "}" << std::endl << std::endl;
    return defaultResult();
  }

  antlrcpp::Any visitModule_declaration(
      CodeStubAssemblerParser::Module_declarationContext* ctx) override {
    std::string module_name = ctx->ID()->getSymbol()->getText();
    Module* module = global_context_.GetModule(module_name);

    std::ostream& o = module->implementation_stream();

    o << "#include \"src/builtins/builtins-" << module_name << "-gen.h\""
      << std::endl;
    o << "#include \"src/builtins/builtins-utils-gen.h\"" << std::endl;
    o << "#include \"src/builtins/builtins.h\"" << std::endl;
    o << "#include \"src/code-factory.h\"" << std::endl;
    o << "#include \"src/factory-inl.h\"" << std::endl;
    o << "#include \"src/objects.h\"" << std::endl << std::endl;

    o << "namespace v8 {" << std::endl
      << "namespace internal {" << std::endl
      << std::endl;

    FileVisitor::visitModule_declaration(ctx);

    o << "}  // namepsace internal" << std::endl
      << "}  // namespace v8" << std::endl
      << std::endl;

    return defaultResult();
  }

  antlrcpp::Any visitParameter(
      CodeStubAssemblerParser::ParameterContext* ctx) override {
    antlrcpp::Any result = visitChildren(ctx);
    std::string parameter_name = ctx->ID()->getSymbol()->getText();
    std::string var = LookupValue(parameter_name)->value();
    out() << "  Node* " << var << " = Parameter(Descriptor::k"
          << CamelifyString(parameter_name) << ");" << std::endl;
    return defaultResult();
  }

  antlrcpp::Any visitVariable_declaration(
      CodeStubAssemblerParser::Variable_declarationContext* ctx) override {
    std::string variable_name = ctx->ID()->getSymbol()->getText();
    const Variable* variable = Variable::cast(LookupValue(variable_name));
    out() << "  VARIABLE(" << variable->value()
          << ", MachineRepresentation::kTagged";
    if (ctx->expression() != nullptr) {
      out() << ", ";
      ctx->expression()->accept(this);
    }
    out() << ");" << std::endl;
    return defaultResult();
  }

  antlrcpp::Any visitValue(
      CodeStubAssemblerParser::ValueContext* ctx) override {
    std::string value_name = ctx->ID()->getSymbol()->getText();
    const Value* value = LookupValue(value_name);
    out() << value->value();
    if (value->IsVariable()) {
      out() << ".value()";
    }
    antlrcpp::Any result = visitChildren(ctx);
    return result;
  }

  antlrcpp::Any visitContext(
      CodeStubAssemblerParser::ContextContext* ctx) override {
    out() << "Parameter(Descriptor::kContext)";
    visitChildren(ctx);
    return defaultResult();
  }

  antlrcpp::Any visitFunction_call_statement(
      CodeStubAssemblerParser::Function_call_statementContext* ctx) override {
    out() << "  ";
    FileVisitor::visitFunction_call_statement(ctx);
    out() << ";" << std::endl;
    return defaultResult();
  }

  antlrcpp::Any visitFunction_call(
      CodeStubAssemblerParser::Function_callContext* ctx) override {
    Function* function = LookupFunction(ctx, ctx->ID()->getSymbol()->getText());
    out() << function->name() << "(";
    bool first = true;
    for (auto arg : ctx->argument_list()->argument()) {
      if (first) {
        first = false;
      } else {
        out() << ", ";
      }
      arg->accept(this);
    }
    out() << ")";
    return defaultResult();
  }

  antlrcpp::Any visitAssignment(
      CodeStubAssemblerParser::AssignmentContext* ctx) override {
    std::string value_name = ctx->ID()->getSymbol()->getText();
    const Value* value = LookupValue(value_name);
    if (!value->IsVariable()) {
      std::stringstream s;
      s << "left hand side of assignment (" << value_name
        << ") must be variable at "
        << global_context_.sourceFileAndLineNumber(ctx) << std::endl;
      ReportError(s.str());
    }
    out() << "  " << value->value() << ".Bind(";
    auto result = ctx->expression()->accept(this);
    out() << ");" << std::endl;
    return result;
  }

  antlrcpp::Any visitIf_statement(
      CodeStubAssemblerParser::If_statementContext* ctx) override {
    int label_number = global_context_.GetNextLabelNumber();
    std::string label_true("label_true");
    label_true += std::to_string(label_number);
    std::string label_false("label_false");
    label_false += std::to_string(label_number);
    std::string label_done("label_done");
    label_done += std::to_string(label_number);

    bool has_else = ctx->statement_scope().size() == 2;

    out() << "  Label " << label_true << "(this);" << std::endl;
    out() << "  Label " << label_false << "(this);" << std::endl;
    out() << "  Label " << label_done << "(this);" << std::endl;
    if (has_else) {
      out() << "  Branch(";
      ctx->expression()->accept(this);
      out() << ", &" << label_true << ", &" << label_false << ");" << std::endl;
      out() << "  BIND(&" << label_true << ");" << std::endl;
    } else {
      out() << "  GotoIfNot(";
      ctx->expression()->accept(this);
      out() << ", &" << label_done << ");" << std::endl;
    }

    ctx->statement_scope()[0]->accept(this);

    if (has_else) {
      out() << "  Goto(&" << label_done << ");" << std::endl;
      out() << "  BIND(&" << label_true << ");" << std::endl;
      ctx->statement_scope()[1]->accept(this);
    }
    out() << "  Goto(&" << label_done << ");" << std::endl;
    out() << "  BIND(&" << label_done << ");" << std::endl;

    return defaultResult();
  }

  void GenerateImplementation(const std::string& dir, Module* module) {
    std::string new_contents(module->implementation());
    std::string file_name =
        dir + "/builtins-" + module->name() + "-from-idl-gen.cc";
    ReplaceFileContentsIfDifferent(file_name, new_contents);
  }

 private:
  std::ostream& out() { return module_->implementation_stream(); }
};

class FailedParseErrorStrategy : public DefaultErrorStrategy {
 public:
  FailedParseErrorStrategy() : DefaultErrorStrategy(), failed_(false) {}
  void reportError(Parser* recognizer, const RecognitionException& e) override {
    DefaultErrorStrategy::reportError(recognizer, e);
    failed_ = true;
  }

  bool FailedParse() const { return failed_; }

 public:
  bool failed_;
};

int WrappedMain(int argc, const char** argv) {
  try {
    GlobalContext global_context;
    std::string output_directory;
    std::vector<antlr4::SourceFileContext> file_contexts;
    SourceFileContext context;
    size_t lexer_errors = 0;
    auto error_strategy = std::make_shared<FailedParseErrorStrategy>();
    for (int i = 1; i < argc; ++i) {
      // Check for options
      if (!strcmp("-o", argv[i])) {
        output_directory = argv[++i];
        continue;
      }
      if (!strcmp("-v", argv[i])) {
        global_context.SetVerbose();
        continue;
      }

      // Otherwise it's a .csa file, parse it and remember the
      // syntax tree
      context.name = argv[i];
      context.stream = new ANTLRFileStream(context.name.c_str());
      context.lexer = new CodeStubAssemblerLexer(context.stream);
      context.tokens = new CommonTokenStream(context.lexer);
      context.tokens->fill();
      lexer_errors += context.lexer->getNumberOfSyntaxErrors();
      context.parser = new CodeStubAssemblerParser(context.tokens);
      context.parser->setErrorHandler(error_strategy);
      context.file = context.parser->file();
      file_contexts.push_back(context);
    }

    if (lexer_errors != 0 || error_strategy->FailedParse()) {
      return -1;
    }

    if (output_directory.length() != 0) {
      {
        DeclarationAndTypeCheckVisitor visitor(global_context);
        for (auto context : file_contexts) {
          visitor.visitSourceFile(&context);
          if (global_context.verbose()) {
            std::cout << "done declaring and type checking " << context.name
                      << std::endl;
          }
        }
        std::string output_header_path = output_directory;
        output_header_path += "/builtin-definitions-from-idl.h";
        visitor.GenerateHeader(output_header_path);
      }

      {
        BuiltinImplementationVisitor visitor(global_context);
        for (auto context : file_contexts) {
          visitor.visitSourceFile(&context);
        }

        for (auto& module : global_context.GetModules()) {
          visitor.GenerateImplementation(output_directory, module.second);
        }
      }
    }
  } catch (...) {
    return -1;
  }
  return 0;
}

}  // namespace antlr4

int main(int argc, const char** argv) { antlr4::WrappedMain(argc, argv); }
