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
  throw - 1;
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

typedef struct Type {
  size_t id;
  bool operator==(const Type& other) const { return id == other.id; }
  bool operator!=(const Type& other) const { return id != other.id; }
} Type;

static const Type LIVE_TYPE = {CodeStubAssemblerParser::LIVE};
static const Type NOT_LIVE_TYPE{CodeStubAssemblerParser::NOT_LIVE};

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
    case CodeStubAssemblerParser::BOOLEAN_TYPE:
      return "Boolean";
    case CodeStubAssemblerParser::STRING_TYPE:
      return "String";
    case CodeStubAssemblerParser::NUMBER_TYPE:
      return "number";
    case CodeStubAssemblerParser::SMI_TYPE:
      return "smi";
    case CodeStubAssemblerParser::DECIMAL_TYPE:
      return "decimal";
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
  switch (assign_to_type.id) {
    case CodeStubAssemblerParser::OBJECT_TYPE:
      switch (value_type.id) {
        case CodeStubAssemblerParser::TAGGED_TYPE:
        case CodeStubAssemblerParser::CONTEXT_TYPE:
        case CodeStubAssemblerParser::BOOLEAN_TYPE:
        case CodeStubAssemblerParser::STRING_TYPE:
        case CodeStubAssemblerParser::NUMBER_TYPE:
        case CodeStubAssemblerParser::SMI_TYPE:
          return true;
        default:
          break;
      }
      break;
    case CodeStubAssemblerParser::TAGGED_TYPE:
      switch (value_type.id) {
        case CodeStubAssemblerParser::CONTEXT_TYPE:
        case CodeStubAssemblerParser::BOOLEAN_TYPE:
        case CodeStubAssemblerParser::STRING_TYPE:
          return true;
        default:
          break;
      }
      break;
    default:
      break;
  }
  return false;
}

static bool IsComparable(Type left, Type right) {
  return IsAssignable(left, right) || IsAssignable(right, left);
}

struct TypeSignature {
  Type return_type;
  TypeList parameter_types;
};

std::ostream& operator<<(std::ostream& os, const TypeSignature& sig) {
  os << sig.return_type << sig.parameter_types;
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
  os << "(";
  for (auto p : (*parameters.names)) {
    if (first) {
      first = false;
    } else {
      os << ", ";
    }
    Type t = (*parameters.types)[i++];
    os << p << ": " << t;
  }
  os << ")";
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

  void AddLiveVariables(std::set<const Variable*>& set);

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
  Variable(const std::string& name, const std::string& value, Type type)
      : Value(Declarable::kVariable, type), name_(name), value_(value) {}
  DECLARE_DECLARABLE_BOILERPLATE(Variable, variable);
  const std::string& name() const { return name_; }
  const std::string& value() const override { return value_; }

 private:
  std::string name_;
  std::string value_;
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

std::ostream& operator<<(std::ostream& os, const Variable& v) {
  os << "variable " << v.name() << ": " << v.type();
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
      CodeStubAssemblerParser::StatementScopeContext* context) {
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

  std::set<const Variable*> GetLiveVariables() {
    std::set<const Variable*> result;
    for (auto scope : scopes_) {
      scope->AddLiveVariables(result);
    }
    return result;
  }

  void SetVerbose() { verbose_ = true; }
  bool verbose() const { return verbose_; }

  void SetSourceFileContext(SourceFileContext* context) {
    current_source_file_context_ = context;
  }

  std::string sourceFileAndLineNumber(ParserRuleContext* ctx) {
    return current_source_file_context_->sourceFileAndLineNumber(ctx);
  }

  void AddControlSplitChangedVariables(ParserRuleContext* ctx,
                                       const std::set<const Variable*>& vars) {
    control_split_changed_variables_[ctx] = vars;
  }

  const std::set<const Variable*>& GetControlSplitChangedVariables(
      ParserRuleContext* ctx) {
    return control_split_changed_variables_.find(ctx)->second;
  }

  class CurrentFunctionActivator {
   public:
    CurrentFunctionActivator(GlobalContext& context, Function* function)
        : context_(context) {
      context_.current_function_ = function;
    }
    ~CurrentFunctionActivator() { context_.current_function_ = nullptr; }

   private:
    GlobalContext& context_;
  };

  Function* GetCurrentFunction() const { return current_function_; }

 private:
  bool verbose_;
  int next_scope_number_;
  int next_label_number_;
  Module default_module_;
  std::vector<Scope*> scopes_;
  Function* current_function_;
  SourceFileContext* current_source_file_context_;
  std::map<ParserRuleContext*, std::set<const Variable*>>
      control_split_changed_variables_;
  std::map<CodeStubAssemblerParser::StatementScopeContext*, Scope*>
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
  Variable* result = new Variable(var, name, type);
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

void Scope::AddLiveVariables(std::set<const Variable*>& set) {
  for (auto current : lookup_) {
    if (current.second->IsVariable()) {
      set.insert(Variable::cast(current.second));
    }
  }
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

  antlrcpp::Any visitModuleDeclaration(
      CodeStubAssemblerParser::ModuleDeclarationContext* ctx) override {
    std::string module_name = ctx->IDENTIFIER()->getSymbol()->getText();
    Module* saved_module = module_;
    module_ = global_context_.GetModule(module_name);
    Scope::Activator activator(module_->scope());
    auto result = visitChildren(ctx);
    module_ = saved_module;
    return result;
  }

  antlrcpp::Any visitType(CodeStubAssemblerParser::TypeContext* ctx) override {
    assert(antlrcpp::is<tree::TerminalNode*>(ctx->children[0]));
    tree::TerminalNode* tnode =
        dynamic_cast<tree::TerminalNode*>(ctx->children[0]);
    Token* symbol = tnode->getSymbol();
    return Type({symbol->getType()});
  }

  antlrcpp::Any visitTypeOrVoid(
      CodeStubAssemblerParser::TypeOrVoidContext* ctx) override {
    if (ctx->type() != nullptr) {
      return ctx->type()->accept(this);
    } else {
      return Type({ctx->VOID_TYPE()->getSymbol()->getType()});
    }
  }

  antlrcpp::Any visitStatementScope(
      CodeStubAssemblerParser::StatementScopeContext* ctx) override {
    Scope* scope = global_context_.GetStatementScope(ctx);
    Scope::Activator activator(scope);
    return ctx->statementList()->accept(this);
  }

  void visitSourceFile(SourceFileContext* context) {
    global_context_.SetSourceFileContext(context);
    visitFile(context->file);
  }

  Scope* TopScope() { return global_context_.TopScope(); }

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

 protected:
  Module* CurrentModule() const { return module_; }

  const Value* LookupValue(ParserRuleContext* ctx, const std::string& id) {
    const Declarable* declarable = global_context_.Lookup(id);
    if (declarable != nullptr) {
      if (declarable->IsValue()) {
        return Value::cast(declarable);
      }
      ReportError(id + " referenced at " +
                  global_context_.sourceFileAndLineNumber(ctx) +
                  " is not a variable, parameter or verbatim");
    }
    ReportError(std::string("identifier ") + id + " referenced at " +
                global_context_.sourceFileAndLineNumber(ctx) +
                " is not defined");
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

class DeclarationVisitor : public FileVisitor {
 public:
  explicit DeclarationVisitor(GlobalContext& global_context)
      : FileVisitor(global_context) {}

  antlrcpp::Any visitExternalBuiltin(
      CodeStubAssemblerParser::ExternalBuiltinContext* ctx) override {
    std::string builtin_name(ctx->IDENTIFIER()->getSymbol()->getText());
    if (global_context_.verbose()) {
      std::cout << "found declaration of external builtin " << builtin_name
                << " with signature ";
    }
    Type return_type = ctx->typeOrVoid()->accept(this).as<Type>();
    TypeList parameter_types = ctx->typeList()->accept(this).as<TypeList>();
    if (parameter_types.types->size() == 0 ||
        (*parameter_types.types)[0].id !=
            CodeStubAssemblerParser::CONTEXT_TYPE) {
      std::stringstream stream;
      stream << "first parameter to builtin " << builtin_name
             << " is not a context but should be at "
             << global_context_.sourceFileAndLineNumber(ctx);
      ReportError(stream.str());
    }
    TypeSignature signature = {return_type, parameter_types};
    TopScope()->DeclareBuiltin(ctx, builtin_name, nullptr, signature);
    return defaultResult();
  };

  antlrcpp::Any visitExternalFunction(
      CodeStubAssemblerParser::ExternalFunctionContext* ctx) override {
    std::string function_name(ctx->IDENTIFIER()->getSymbol()->getText());
    if (global_context_.verbose()) {
      std::cout << "found declaration of external function " << function_name
                << " with signature ";
    }
    Type return_type = ctx->typeOrVoid()->accept(this).as<Type>();
    TypeList parameter_types = ctx->typeList()->accept(this).as<TypeList>();
    TypeSignature signature = {return_type, parameter_types};
    if (global_context_.verbose()) {
      std::cout << signature << std::endl;
    }
    TopScope()->DeclareFunction(ctx, function_name, nullptr, signature);
    return defaultResult();
  };

  antlrcpp::Any visitBuiltinDeclaration(
      CodeStubAssemblerParser::BuiltinDeclarationContext* ctx) override {
    std::string builtin_name(ctx->IDENTIFIER()->getSymbol()->getText());
    if (global_context_.verbose()) {
      std::cout << "found declaration of builtin " << builtin_name;
    }
    Scope* enclosing_scope = TopScope();
    Type return_type = ctx->typeOrVoid()->accept(this).as<Type>();
    Scope* new_scope = new Scope(global_context_);
    Scope::Activator s(new_scope);
    auto parameter_list_result = ctx->parameterList()->accept(this);
    ParameterList name_and_types = parameter_list_result.as<ParameterList>();
    if (name_and_types.types->size() == 0 ||
        (*name_and_types.types)[0].id !=
            CodeStubAssemblerParser::CONTEXT_TYPE) {
      std::stringstream stream;
      stream << "first parameter to builtin " << builtin_name
             << " is not a context but should be at "
             << global_context_.sourceFileAndLineNumber(ctx);
      ReportError(stream.str());
    }
    if (global_context_.verbose()) {
      std::cout << builtin_name << " with parameter list " << name_and_types;
    }
    TypeSignature signature = {return_type, {name_and_types.types}};
    if (global_context_.verbose()) {
      std::cout << " resulting in signature " << signature << std::endl;
    }
    defined_builtins_.push_back(enclosing_scope->DeclareBuiltin(
        ctx, builtin_name, new_scope, signature, name_and_types.names));
    ctx->functionBody()->accept(this);
    return defaultResult();
  };

  antlrcpp::Any visitTypeList(
      CodeStubAssemblerParser::TypeListContext* ctx) override {
    auto result_untyped = FileVisitor::visitTypeList(ctx);
    TypeList result;
    if (result_untyped.isNull()) {
      result.types = new TypeVector();
    } else if (result_untyped.is<Type>()) {
      result.types = new TypeVector();
      result.types->push_back(result_untyped.as<Type>());
    } else {
      result = result_untyped.as<TypeList>();
    }
    return result;
  }

  antlrcpp::Any visitParameter(
      CodeStubAssemblerParser::ParameterContext* ctx) override {
    Type type = ctx->type() != nullptr
                    ? ctx->type()->accept(this).as<Type>()
                    : Type({CodeStubAssemblerParser::TAGGED_TYPE});
    std::string name(ctx->IDENTIFIER()->getSymbol()->getText());
    TopScope()->DeclareParameter(ctx, name, type);
    NameAndType result({name, type});
    return result;
  }

  antlrcpp::Any visitParameterList(
      CodeStubAssemblerParser::ParameterListContext* ctx) override {
    auto result_untyped = FileVisitor::visitParameterList(ctx);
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
    return result;
  }

  antlrcpp::Any visitVariableDeclaration(
      CodeStubAssemblerParser::VariableDeclarationContext* ctx) override {
    std::string variable_name = ctx->IDENTIFIER()->getSymbol()->getText();
    Type type = ctx->type() != nullptr
                    ? ctx->type()->accept(this).as<Type>()
                    : Type({CodeStubAssemblerParser::TAGGED_TYPE});
    TopScope()->DeclareVariable(ctx, variable_name, type);
    return defaultResult();
  }

  antlrcpp::Any visitVerbatimDeclaration(
      CodeStubAssemblerParser::VerbatimDeclarationContext* ctx) override {
    std::string verbatim_name = ctx->IDENTIFIER()->getSymbol()->getText();
    std::string value = ctx->STRING_LITERAL()->getSymbol()->getText();
    TopScope()->DeclareVerbatim(verbatim_name,
                                value.substr(1, value.length() - 2));
    visitChildren(ctx);
    return defaultResult();
  }

  antlrcpp::Any visitIfStatement(
      CodeStubAssemblerParser::IfStatementContext* ctx) override {
    PushControlSplit();
    auto result = visitChildren(ctx);
    auto changed_vars = PopControlSplit();
    global_context_.AddControlSplitChangedVariables(ctx, changed_vars);
    return defaultResult();
  }

  antlrcpp::Any visitAssignment(
      CodeStubAssemblerParser::AssignmentContext* ctx) override {
    std::string value_name = ctx->IDENTIFIER()->getSymbol()->getText();
    const Value* value = LookupValue(ctx, value_name);
    if (value->IsVariable()) {
      const Variable* variable = Variable::cast(value);
      bool was_live = MarkVariableModified(variable);
      if (was_live && global_context_.verbose()) {
        std::cout << *variable << " was modified in control split at "
                  << global_context_.sourceFileAndLineNumber(ctx) << std::endl;
      }
    }
    visitChildren(ctx);
    return defaultResult();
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
      bool first = true;
      new_contents_stream << "TFS(" << builtin->name();
      for (auto parameter : (*builtin->parameter_names())) {
        if (first) {
          first = false;
        } else {
          new_contents_stream << ", k" << CamelifyString(parameter);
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
    live_and_changed.live = global_context_.GetLiveVariables();
    live_and_changed_variables_.push_back(live_and_changed);
  }

  std::set<const Variable*> PopControlSplit() {
    auto result = live_and_changed_variables_.back().changed;
    live_and_changed_variables_.pop_back();
    return result;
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

 private:
  std::vector<Builtin*> defined_builtins_;
  std::vector<LiveAndChanged> live_and_changed_variables_;
};

class BuiltinImplementationVisitor : public FileVisitor {
 public:
  explicit BuiltinImplementationVisitor(GlobalContext& global_context)
      : FileVisitor(global_context) {
    current_out_ = nullptr;
  }

  bool ConvertToType(Type assign_to_type, Type value_type,
                     const std::string& value) {
    switch (assign_to_type.id) {
      case CodeStubAssemblerParser::OBJECT_TYPE:
        switch (value_type.id) {
          case CodeStubAssemblerParser::DECIMAL_TYPE:
            out() << "AllocateHeapNumberWithValue(Float64Constant(" << value
                  << "))";
            return true;
          default:
            break;
        }
        break;
      default:
        break;
    }
    return false;
  }

  antlrcpp::Any visitBuiltinDeclaration(
      CodeStubAssemblerParser::BuiltinDeclarationContext* ctx) override {
    std::string builtin_name = ctx->IDENTIFIER()->getSymbol()->getText();
    out() << "TF_BUILTIN(" << builtin_name << ", "
          << CamelifyString(CurrentModule()->name()) << "BuiltinsAssembler) {"
          << std::endl;
    Function* builtin = LookupFunction(ctx, builtin_name);
    GlobalContext::CurrentFunctionActivator activator(global_context_, builtin);
    Scope::Activator activate(builtin->scope());
    visitChildren(ctx);
    out() << "}" << std::endl << std::endl;
    return defaultResult();
  }

  antlrcpp::Any visitModuleDeclaration(
      CodeStubAssemblerParser::ModuleDeclarationContext* ctx) override {
    std::string module_name = ctx->IDENTIFIER()->getSymbol()->getText();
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

    FileVisitor::visitModuleDeclaration(ctx);

    o << "}  // namepsace internal" << std::endl
      << "}  // namespace v8" << std::endl
      << std::endl;

    return defaultResult();
  }

  antlrcpp::Any visitParameter(
      CodeStubAssemblerParser::ParameterContext* ctx) override {
    antlrcpp::Any result = visitChildren(ctx);
    std::string parameter_name = ctx->IDENTIFIER()->getSymbol()->getText();
    const Value* val = LookupValue(ctx, parameter_name);
    std::string var = val->value();
    if (val->type().id == CodeStubAssemblerParser::CONTEXT_TYPE) {
      out() << "  Node* " << var << " = Parameter(Descriptor::kContext);"
            << std::endl;
    } else {
      out() << "  Node* " << var << " = Parameter(Descriptor::k"
            << CamelifyString(parameter_name) << ");" << std::endl;
    }
    out() << "USE(" << var << ");" << std::endl;
    return defaultResult();
  }

  antlrcpp::Any visitVariableDeclaration(
      CodeStubAssemblerParser::VariableDeclarationContext* ctx) override {
    std::string variable_name = ctx->IDENTIFIER()->getSymbol()->getText();
    const Variable* variable = Variable::cast(LookupValue(ctx, variable_name));
    out() << "  VARIABLE(" << variable->value()
          << ", MachineRepresentation::kTagged";
    if (ctx->expression() != nullptr) {
      out() << ", ";
      GenerateExpressionForType(ctx->expression(), variable->type());
    }
    out() << ");" << std::endl;
    return LIVE_TYPE;
  }

  antlrcpp::Any visitFunctionCallStatement(
      CodeStubAssemblerParser::FunctionCallStatementContext* ctx) override {
    out() << "  ";
    FileVisitor::visitFunctionCallStatement(ctx);
    Function* function = LookupFunction(
        ctx, ctx->functionCall()->IDENTIFIER()->getSymbol()->getText());
    if (function->signature().return_type.id !=
            CodeStubAssemblerParser::VOID_TYPE &&
        ctx->nonVoidIgnore() == nullptr) {
      std::stringstream stream;
      stream << "return value of call to " << function->name() << " is "
             << function->signature().return_type << " and ignored at "
             << global_context_.sourceFileAndLineNumber(ctx);
      ReportError(stream.str());
    }
    out() << ";" << std::endl;
    return LIVE_TYPE;
  }

  antlrcpp::Any visitFunctionCall(
      CodeStubAssemblerParser::FunctionCallContext* ctx) override {
    Function* function =
        LookupFunction(ctx, ctx->IDENTIFIER()->getSymbol()->getText());
    if (global_context_.verbose()) {
      std::cout << "checking types to function call " << function->name()
                << " with argument types ";
    }
    if (function->IsBuiltin()) {
      out() << "CallBuiltin(Builtins::k" << function->name() << ", ";
    } else {
      out() << function->name() << "(";
    }
    size_t caller_size = ctx->argumentList()->argument().size();
    size_t callee_size = function->signature().parameter_types.types->size();
    if (caller_size != callee_size) {
      std::stringstream stream;
      stream << "parameter count mismatch calling " << *function
             << ": expected " << std::to_string(callee_size) << ", found "
             << std::to_string(caller_size) << ")" << std::endl;
      ReportError(stream.str());
    }

    bool first = true;
    TypeList parameter_list;
    parameter_list.types = new TypeVector();
    int i = 0;
    for (auto arg : ctx->argumentList()->argument()) {
      if (first) {
        first = false;
      } else {
        out() << ", ";
      }
      GenerateExpressionForType(
          arg, (*function->signature().parameter_types.types)[i++]);
    }
    out() << ")";
    if (global_context_.verbose()) {
      std::cout << "finished checking type to function call "
                << function->name() << " with argument types " << parameter_list
                << std::endl;
    }
    return function->signature().return_type;
  }

  antlrcpp::Any visitArgumentList(
      CodeStubAssemblerParser::ArgumentListContext* ctx) override {
    out() << "visitArgumentList";
    auto result_untyped = FileVisitor::visitArgumentList(ctx);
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
      std::cout << "arguments list determined to be " << result << std::endl;
    }
    return result;
  }

  antlrcpp::Any visitExpression(
      CodeStubAssemblerParser::ExpressionContext* ctx) override {
    if (global_context_.verbose()) {
      std::cout << "type checking expression at "
                << global_context_.sourceFileAndLineNumber(ctx) << std::endl;
    }
    auto result = visitChildren(ctx);
    if (global_context_.verbose()) {
      std::cout << "expression at "
                << global_context_.sourceFileAndLineNumber(ctx) << " has type "
                << result.as<Type>() << std::endl;
    }
    return result;
  }

  antlrcpp::Any visitAssignmentExpression(
      CodeStubAssemblerParser::AssignmentExpressionContext* context) override {
    return context->conditionalExpression()->accept(this);
  }

  antlrcpp::Any visitConditionalExpression(
      CodeStubAssemblerParser::ConditionalExpressionContext* context) override {
    return context->logicalORExpression()->accept(this);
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
      CodeStubAssemblerParser::EqualityExpressionContext* ctx) override {
    Type left_type;
    std::string left_string;
    {
      ScopedStringStreamOutput left_stream(*this);
      left_type = ctx->relationalExpression()->accept(this).as<Type>();
      left_string = left_stream.str();
    }

    if (ctx->EQUAL() != nullptr || ctx->NOT_EQUAL() != nullptr) {
      Type right_type;
      std::string right_string;
      {
        ScopedStringStreamOutput right_stream(*this);
        right_type = ctx->equalityExpression()->accept(this).as<Type>();
        right_string = right_stream.str();
      }
      if (!IsComparable(left_type, right_type)) {
        std::stringstream s;
        s << "cannot compare types " << left_type << " and " << right_type
          << " for equality at " << global_context_.sourceFileAndLineNumber(ctx)
          << std::endl;
        ReportError(s.str());
      }
      const char* op = "<<unknown>>";
      if (ctx->EQUAL() != nullptr) {
        op = "WordEqual";
      } else {
        op = "WordNotEqual";
      }
      out() << op << "(" << left_string << ", " << right_string << ")";
      return Type({CodeStubAssemblerParser::BOOL_TYPE});
    } else {
      out() << left_string;
      return left_type;
    }
  }

  antlrcpp::Any visitRelationalExpression(
      CodeStubAssemblerParser::RelationalExpressionContext* context) override {
    return context->shiftExpression()->accept(this);
  }

  antlrcpp::Any visitShiftExpression(
      CodeStubAssemblerParser::ShiftExpressionContext* context) override {
    return context->additiveExpression()->accept(this);
  }

  antlrcpp::Any visitAdditiveExpression(
      CodeStubAssemblerParser::AdditiveExpressionContext* context) override {
    return context->multiplicativeExpression()->accept(this);
  }

  antlrcpp::Any visitMultiplicativeExpression(
      CodeStubAssemblerParser::MultiplicativeExpressionContext* context)
      override {
    return context->unaryExpression()->accept(this);
  }

  antlrcpp::Any visitUnaryExpression(
      CodeStubAssemblerParser::UnaryExpressionContext* ctx) override {
    return ctx->primaryExpression()->accept(this);
  }

  antlrcpp::Any visitPrimaryExpression(
      CodeStubAssemblerParser::PrimaryExpressionContext* ctx) override {
    Type result;
    if (ctx->IDENTIFIER() != nullptr) {
      std::string value_name = ctx->IDENTIFIER()->getSymbol()->getText();
      const Value* value = LookupValue(ctx, value_name);
      out() << value->value();
      if (value->IsVariable()) {
        out() << ".value()";
      }
      result = value->type();
    } else if (ctx->CAST() != nullptr) {
      Type casted_type = ctx->type()->accept(this).as<Type>();
      Type uncasted_type;
      std::string expression_string;
      {
        ScopedStringStreamOutput scope(*this);
        uncasted_type = ctx->expression()->accept(this).as<Type>();
        expression_string = scope.str();
      }
      if (casted_type.id == CodeStubAssemblerParser::BOOLEAN_TYPE) {
        if (uncasted_type.id == CodeStubAssemblerParser::BOOL_TYPE) {
          out() << "SelectBooleanConstant(" << expression_string << ")";
          return casted_type;
        }
      }
      std::stringstream s;
      s << "illegal cast from " << uncasted_type << " to " << casted_type
        << " at " << global_context_.sourceFileAndLineNumber(ctx) << std::endl;
      ReportError(s.str());
    } else if (ctx->TRUE() != nullptr) {
      out() << "TrueConstant()";
      return Type({CodeStubAssemblerParser::BOOLEAN_TYPE});
    } else if (ctx->FALSE() != nullptr) {
      out() << "FalseConstant()";
      return Type({CodeStubAssemblerParser::BOOLEAN_TYPE});
    } else if (ctx->UNDEFINED() != nullptr) {
      out() << "UndefinedConstant()";
      return Type({CodeStubAssemblerParser::OBJECT_TYPE});
    } else if (ctx->NULL_OBJECT() != nullptr) {
      out() << "NullConstant()";
      return Type({CodeStubAssemblerParser::OBJECT_TYPE});
    } else if (ctx->expression() != nullptr) {
      result = ctx->expression()->accept(this).as<Type>();
    } else if (ctx->functionCall() != nullptr) {
      result = ctx->functionCall()->accept(this).as<Type>();
    } else if (ctx->DECIMAL_LITERAL() != nullptr) {
      out() << ctx->DECIMAL_LITERAL()->getSymbol()->getText();
      result = Type({CodeStubAssemblerParser::DECIMAL_TYPE});
    } else if (ctx->STRING_LITERAL() != nullptr) {
      out() << "HeapConstant(isolate()->factory()->NewStringFromAsciiChecked(";
      out() << ctx->STRING_LITERAL()->getSymbol()->getText();
      out() << "))";
      result = Type({CodeStubAssemblerParser::STRING_TYPE});
    } else {
      assert(false);
    }
    if (global_context_.verbose()) {
      std::cout << "primary expression at "
                << global_context_.sourceFileAndLineNumber(ctx) << " has type "
                << result << std::endl;
    }
    return result;
  }

  void GenerateExpressionForType(ParserRuleContext* ctx,
                                 Type destination_type) {
    Type expression_type;
    std::string expression_string;
    {
      {
        ScopedStringStreamOutput output(*this);
        expression_type = ctx->accept(this).as<Type>();
        expression_string = output.str();
      }
      if (IsAssignable(destination_type, expression_type)) {
        out() << expression_string;
      } else if (!ConvertToType(destination_type, expression_type,
                                expression_string)) {
        std::stringstream s;
        s << "cannot use expression of type " << expression_type
          << " as a value of type " << destination_type << " at "
          << global_context_.sourceFileAndLineNumber(ctx) << std::endl;
        ReportError(s.str());
      }
    }
  }

  antlrcpp::Any visitAssignment(
      CodeStubAssemblerParser::AssignmentContext* ctx) override {
    std::string value_name = ctx->IDENTIFIER()->getSymbol()->getText();
    const Value* value = LookupValue(ctx, value_name);
    if (!value->IsVariable()) {
      std::stringstream s;
      s << "left hand side of assignment (" << value_name
        << ") must be variable at "
        << global_context_.sourceFileAndLineNumber(ctx) << std::endl;
      ReportError(s.str());
    }
    Type variable_type = Variable::cast(value)->type();
    out() << "  " << value->value() << ".Bind(";
    GenerateExpressionForType(ctx->expression(), variable_type);
    out() << ");" << std::endl;
    return LIVE_TYPE;
  }

  antlrcpp::Any visitStatementList(
      CodeStubAssemblerParser::StatementListContext* ctx) override {
    Type result = LIVE_TYPE;
    for (auto s : ctx->statement()) {
      if (result == NOT_LIVE_TYPE) {
        std::stringstream stream;
        stream << "statement after control has left block "
               << global_context_.sourceFileAndLineNumber(s) << std::endl;
        ReportError(stream.str());
      }
      auto statement_result = s->accept(this);
      assert(statement_result.is<Type>());
      Type type = statement_result;
      if (type == NOT_LIVE_TYPE) {
        result = NOT_LIVE_TYPE;
      }
    }
    return result;
  }

  antlrcpp::Any visitReturnStatement(
      CodeStubAssemblerParser::ReturnStatementContext* ctx) override {
    Function* function = global_context_.GetCurrentFunction();
    out() << "  Return(";
    Type return_type = function->signature().return_type;
    GenerateExpressionForType(ctx->expression(), return_type);
    out() << ");" << std::endl;
    return NOT_LIVE_TYPE;
  }

  antlrcpp::Any visitIfStatement(
      CodeStubAssemblerParser::IfStatementContext* ctx) override {
    int label_number = global_context_.GetNextLabelNumber();
    std::string label_true("label_true");
    label_true += std::to_string(label_number);
    std::string label_false("label_false");
    label_false += std::to_string(label_number);
    std::string label_done("label_done");
    label_done += std::to_string(label_number);

    bool has_else = ctx->statementBlock().size() == 2;

    out() << "  Label " << label_true << "(this);" << std::endl;
    out() << "  Label " << label_false << "(this);" << std::endl;
    out() << "  Label " << label_done << "(this";

    OutputChangedVarsFromControlSplit(ctx);

    out() << ");" << std::endl;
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

    Type left_live = ctx->statementBlock()[0]->accept(this);
    Type right_live = LIVE_TYPE;

    if (left_live == LIVE_TYPE) {
      out() << "  Goto(&" << label_done << ");" << std::endl;
    }
    if (has_else) {
      out() << "  BIND(&" << label_false << ");" << std::endl;
      right_live = ctx->statementBlock()[1]->accept(this);
      if (right_live == LIVE_TYPE) {
        out() << "  Goto(&" << label_done << ");" << std::endl;
      }
    }
    out() << "  BIND(&" << label_done << ");" << std::endl;

    return (left_live == LIVE_TYPE || right_live == LIVE_TYPE) ? LIVE_TYPE
                                                               : NOT_LIVE_TYPE;
  }

  void GenerateImplementation(const std::string& dir, Module* module) {
    std::string new_contents(module->implementation());
    std::string file_name =
        dir + "/builtins-" + module->name() + "-from-idl-gen.cc";
    ReplaceFileContentsIfDifferent(file_name, new_contents);
  }

 private:
  void OutputChangedVarsFromControlSplit(ParserRuleContext* ctx) {
    const std::set<const Variable*>& changed_vars =
        global_context_.GetControlSplitChangedVariables(ctx);
    if (changed_vars.size() > 0) {
      out() << ", {";
      bool first = true;
      for (auto v : changed_vars) {
        if (first) {
          first = false;
        } else {
          out() << ", ";
        }
        out() << "&" << v->value();
      }
      out() << "}";
    }
  }

  class ScopedStringStreamOutput {
   public:
    explicit ScopedStringStreamOutput(BuiltinImplementationVisitor& visitor)
        : visitor_(visitor) {
      saved_stream_ = visitor_.current_out_;
      visitor_.current_out_ = &string_stream_;
    }
    std::string str() {
      std::string result = string_stream_.str();
      visitor_.current_out_ = nullptr;
      return result;
    }
    ~ScopedStringStreamOutput() { visitor_.current_out_ = saved_stream_; }

   private:
    BuiltinImplementationVisitor& visitor_;
    std::ostream* saved_stream_;
    std::stringstream string_stream_;
  };

  std::ostream& out() {
    if (current_out_ == nullptr) {
      return module_->implementation_stream();
    } else {
      return *current_out_;
    }
  }

  std::ostream* current_out_;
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
        DeclarationVisitor visitor(global_context);
        for (auto context : file_contexts) {
          visitor.visitSourceFile(&context);
          if (global_context.verbose()) {
            std::cout << "done declaring " << context.name << std::endl;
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

int main(int argc, const char** argv) {
  return antlr4::WrappedMain(argc, argv);
}
