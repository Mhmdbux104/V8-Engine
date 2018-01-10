// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <iostream>

#include "./CodeStubAssemblerBaseVisitor.h"
#include "./CodeStubAssemblerLexer.h"
#include "./antlr4-runtime.h"

#include "src/code-stub-assembler.h"
#include "src/objects.h"

namespace v8 {
namespace internal {
namespace torque {

static const char* BRANCH_TYPE_STRING = "branch";
static const char* BIT_TYPE_STRING = "bit";
static const char* VOID_TYPE_STRING = "void";
static const char* VERBATIM_TYPE_STRING = "verbatim";
static const char* LIVE_TYPE_STRING = "live";
static const char* NOT_LIVE_TYPE_STRING = "not-live";
static const char* CONTEXT_TYPE_STRING = "Context";
static const char* OBJECT_TYPE_STRING = "Object";
static const char* STRING_TYPE_STRING = "String";
static const char* BOOLEAN_TYPE_STRING = "Boolean";
static const char* ODDBALL_TYPE_STRING = "Oddball";
static const char* CONST_INT31_TYPE_STRING = "const_int31";
static const char* CONST_INT32_TYPE_STRING = "const_int32";
static const char* CONST_FLOAT64_TYPE_STRING = "const_float64";
static const char* ARGUMENTS_TYPE_STRING = "Arguments";

void V8_Fatal(const char* file, int line, const char* format, ...) {
  fflush(stdout);
  fflush(stderr);
  printf("\n\n#\n# Fatal error in %s, line %d\n# ", file, line);
  va_list arguments;
  va_start(arguments, format);
  vprintf(format, arguments);
  va_end(arguments);
  printf("\n#\n");
  fflush(stderr);
  assert(false);
}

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

struct Type;
class TypeClass {
 public:
  TypeClass(TypeClass* parent, const std::string& name,
            const std::string& generated_type)
      : parent_(parent), name_(name), generated_type_(generated_type) {}
  TypeClass* parent() const { return parent_; }
  const std::string& name() const { return name_; }
  const std::string& generated_type() const { return generated_type_; }
  virtual Type* GetSingleton() { return nullptr; }
  bool HasClass(Type type) const;
  Type NewInstance(const std::string& data);

 private:
  TypeClass* parent_;
  std::string name_;
  std::string generated_type_;
};

typedef struct Type {
 public:
  Type(TypeClass* type_class) : type_class_(type_class) {}
  Type(TypeClass* type_class, const std::string& data)
      : type_class_(type_class), data_(data) {}
  bool operator==(const Type& other) const {
    return IsSameClass(other) && data_ == other.data_;
  }
  bool operator!=(const Type& other) const {
    return !IsSameClass(other) || data_ != other.data_;
  }
  bool IsSameClass(const Type& other) const {
    return type_class_ == other.type_class_;
  }
  TypeClass* type_class() const { return type_class_; }
  const std::string& name() { return type_class_->name(); }

 private:
  TypeClass* type_class_;
  std::string data_;
} Type;

class SingletonTypeClass : public TypeClass {
 public:
  SingletonTypeClass(TypeClass* parent, const std::string& name,
                     const std::string& generated_type)
      : TypeClass(parent, name, generated_type), singleton_(this) {}
  Type* GetSingleton() override { return &singleton_; }

 private:
  Type singleton_;
};

Type TypeClass::NewInstance(const std::string& data) {
  assert(GetSingleton() == nullptr);
  return Type(this, data);
}

bool TypeClass::HasClass(Type type) const { return type.type_class() == this; }

bool Is64() { return sizeof(void*) == 8; }

std::ostream& operator<<(std::ostream& os, Type t) {
  os << t.name().c_str();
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
  bool operator==(const TypeList& other) const {
    if (types->size() != other.types->size()) return false;
    auto i = other.types->begin();
    for (auto current : *types) {
      if (current != *i++) return false;
    }
    return true;
  }
};

std::ostream& operator<<(std::ostream& os, const TypeList& list) {
  os << '(' << (*list.types) << ')';
  return os;
}

class TypeOracle {
 public:
  void RegisterTypeClass(const std::string& name, const std::string& generated,
                         const std::string* parent = nullptr) {
    TypeClass* parent_class = nullptr;
    if (type_classes_.find(name) != type_classes_.end()) {
      ReportError(std::string("cannot redefine type class ") + name);
    }
    if (parent != nullptr) {
      auto i = type_classes_.find(*parent);
      if (i == type_classes_.end()) {
        std::stringstream s;
        s << "cannot find parent type class " << *parent << " for " << name;
        ReportError(s.str());
      }
      parent_class = i->second;
    }
    TypeClass* new_class = new TypeClass(parent_class, name, generated);
    type_classes_[name] = new_class;
  }

  void RegisterSingletonTypeClass(const std::string& name,
                                  const std::string& generated,
                                  const std::string* parent = nullptr) {
    TypeClass* parent_class = nullptr;
    if (type_classes_.find(name) != type_classes_.end()) {
      ReportError(std::string("cannot redefine type class ") + name);
    }
    if (parent != nullptr) {
      auto i = type_classes_.find(*parent);
      if (i == type_classes_.end()) {
        std::stringstream s;
        s << "cannot find parent type class " << *parent << " for " << name;
        ReportError(s.str());
      }
      parent_class = i->second;
    }
    TypeClass* new_class =
        new SingletonTypeClass(parent_class, name, generated);
    type_classes_[name] = new_class;
  }

  void RegisterImplicitConversion(Type to, Type from) {
    implicit_conversions_.push_back(std::make_pair(to, from));
  }

  Type GetSingletonTypeForName(const std::string& type_name) {
    auto i = type_classes_.find(type_name);
    if (i == type_classes_.end()) {
      std::stringstream s;
      s << "no type class found for type " << type_name;
      ReportError(s.str());
    }
    return *(i->second->GetSingleton());
  }

  Type GetBranchType() { return GetSingletonTypeForName(BRANCH_TYPE_STRING); }

  Type GetBitType() { return GetSingletonTypeForName(BIT_TYPE_STRING); }

  Type GetVoidType() { return GetSingletonTypeForName(VOID_TYPE_STRING); }

  Type GetObjectType() { return GetSingletonTypeForName(OBJECT_TYPE_STRING); }

  Type GetBooleanType() { return GetSingletonTypeForName(BOOLEAN_TYPE_STRING); }

  Type GetArgumentsType() {
    return GetSingletonTypeForName(ARGUMENTS_TYPE_STRING);
  }

  Type GetOddballType() { return GetSingletonTypeForName(ODDBALL_TYPE_STRING); }

  Type GetStringType() { return GetSingletonTypeForName(STRING_TYPE_STRING); }

  Type GetVerbatimType() {
    return GetSingletonTypeForName(VERBATIM_TYPE_STRING);
  }

  Type GetLiveType() { return GetSingletonTypeForName(LIVE_TYPE_STRING); }

  Type GetNotLiveType() {
    return GetSingletonTypeForName(NOT_LIVE_TYPE_STRING);
  }

  Type NewInstance(const std::string& type_name, const std::string& data) {
    auto i = type_classes_.find(type_name);
    if (i == type_classes_.end()) {
      std::stringstream s;
      s << "no type class found for type " << type_name;
      ReportError(s.str());
    }
    auto singleton = i->second->GetSingleton();
    if (singleton == nullptr) {
      return i->second->NewInstance(data);
    } else {
      return *singleton;
    }
  }

  Type NewInstance(const std::string& type_name) {
    return NewInstance(type_name, "");
  }

  bool Is(Type check, const std::string& name) {
    auto i = type_classes_.find(name);
    assert(i != type_classes_.end());
    return (i->second->HasClass(check));
  }

  bool IsSubclass(Type to, Type from) {
    TypeClass* to_class = to.type_class();
    TypeClass* from_class = from.type_class();
    while (from_class != nullptr) {
      if (to_class == from_class) return true;
      from_class = from_class->parent();
    }
    return false;
  }

  bool IsAssignableFrom(Type to, Type from) {
    if (IsSubclass(to, from)) return true;
    return IsImplicitlyConverableFrom(to, from);
  }

  bool IsImplicitlyConverableFrom(Type to, Type from) {
    for (auto& conversion : implicit_conversions_) {
      if (conversion.first.IsSameClass(to) &&
          conversion.second.IsSameClass(from)) {
        return true;
      }
    }
    return false;
  }

  bool IsCompatableSignature(const TypeList& to, const TypeList& from) {
    if (to.types->size() != from.types->size()) return false;
    auto i = from.types->begin();
    for (auto current : (*to.types)) {
      if (!(IsAssignableFrom(current, *i++))) return false;
    }
    return true;
  }

  Type GetMinimalNumericTypeForDecimalValue(const std::string& decimal) {
    double d = std::stod(decimal.c_str());
    int32_t i = static_cast<int32_t>(d);
    if (i == d) {
      if (Internals::IsValidSmi(i)) {
        if (Is64()) {
          return NewInstance(CONST_INT32_TYPE_STRING, decimal);
        } else {
          return NewInstance(CONST_INT31_TYPE_STRING, decimal);
        }
      }
    }
    return NewInstance(CONST_FLOAT64_TYPE_STRING, decimal);
  }

  const std::string& GetGeneratedTypeName(Type type) const {
    return type.type_class()->generated_type();
  }

  std::string GetGeneratedTNodeTypeName(Type type) const {
    std::string result = type.type_class()->generated_type();
    result = result.substr(6, result.length() - 7);
    return result;
  }

 private:
  std::map<std::string, TypeClass*> type_classes_;
  std::vector<std::pair<Type, Type>> implicit_conversions_;
};

class OperationHandler {
 public:
  std::string macro_name;
  TypeList parameter_types;
  Type result_type;
};

class GlobalContext;
struct SourceFileContext {
  std::string name;
  antlr4::ANTLRFileStream* stream;
  CodeStubAssemblerLexer* lexer;
  antlr4::CommonTokenStream* tokens;
  CodeStubAssemblerParser* parser;
  CodeStubAssemblerParser::FileContext* file;

  std::string sourceFileAndLineNumber(antlr4::ParserRuleContext* context) {
    antlr4::misc::Interval i = context->getSourceInterval();
    auto token = tokens->get(i.a);
    size_t line = token->getLine();
    size_t pos = token->getCharPositionInLine();
    return name + ":" + std::to_string(line) + ":" + std::to_string(pos);
  }
};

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
class Call;
class Macro;
class Builtin;
class Runtime;
class Variable;
class Parameter;
class Verbatim;

class Scope {
 public:
  explicit Scope(GlobalContext& global_context);

  Macro* DeclareMacro(antlr4::ParserRuleContext* context,
                      const std::string& name, Scope* scope,
                      TypeSignature signature,
                      const NameVector* parameter_names = nullptr);

  Builtin* DeclareBuiltin(antlr4::ParserRuleContext* context,
                          const std::string& name, bool java_script,
                          Scope* scope, TypeSignature signature,
                          const NameVector* parameter_names = nullptr);

  Runtime* DeclareRuntime(antlr4::ParserRuleContext* context,
                          const std::string& name, Scope* scope,
                          TypeSignature signature,
                          const NameVector* parameter_names = nullptr);

  Variable* DeclareVariable(antlr4::ParserRuleContext* context,
                            const std::string& var, Type type);

  Parameter* DeclareParameter(antlr4::ParserRuleContext* context,
                              const std::string& name, Type type);

  void DeclareVerbatim(const std::string& name, TypeOracle& oracle,
                       const std::string& value);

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
  void CheckAlreadyDeclared(antlr4::ParserRuleContext* context,
                            const std::string& name, const char* new_type);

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
  enum Kind {
    kVariable = 0,
    kParameter,
    kMacro,
    kMacroList,
    kBuiltin,
    kRuntime,
    kVerbatim
  };
  explicit Declarable(Kind kind) : kind_(kind) {}
  Kind kind() const { return kind_; }
  bool IsMacro() const { return kind() == kMacro; }
  bool IsBuiltin() const { return kind() == kBuiltin; }
  bool IsRuntime() const { return kind() == kRuntime; }
  bool IsParameter() const { return kind() == kParameter; }
  bool IsVariable() const { return kind() == kVariable; }
  bool IsMacroList() const { return kind() == kMacroList; }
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
  explicit Verbatim(TypeOracle& oracle, const std::string& value)
      : Value(Declarable::kVerbatim, oracle.GetVerbatimType()), value_(value) {}
  DECLARE_DECLARABLE_BOILERPLATE(Verbatim, verbatim);
  const std::string& value() const override { return value_; }

 private:
  std::string value_;
};

class Callable : public Declarable {
 public:
  Callable(Declarable::Kind kind, const std::string& name, Scope* scope,
           TypeSignature signature, const NameVector* parameter_names = nullptr)
      : Declarable(kind),
        name_(name),
        scope_(scope),
        signature_(signature),
        parameter_names_(parameter_names),
        terminus_(false) {}
  static Callable* cast(Declarable* declarable) {
    assert(declarable->IsMacro() || declarable->IsBuiltin() ||
           declarable->IsRuntime());
    return static_cast<Callable*>(declarable);
  }
  static const Callable* cast(const Declarable* declarable) {
    assert(declarable->IsMacro() || declarable->IsBuiltin() ||
           declarable->IsRuntime());
    return static_cast<const Callable*>(declarable);
  }
  Scope* scope() const { return scope_; }
  const std::string& name() const { return name_; }
  const TypeSignature& signature() const { return signature_; }
  const NameVector* parameter_names() const { return parameter_names_; }
  bool terminus() const { return terminus_; }

  void SetTerminus() { terminus_ = true; }

 private:
  std::string name_;
  Scope* scope_;
  TypeSignature signature_;
  const NameVector* parameter_names_;
  bool terminus_;
};

class Macro : public Callable {
 public:
  Macro(const std::string& name, Scope* scope, TypeSignature signature,
        const NameVector* parameter_names = nullptr)
      : Macro(Declarable::kMacro, name, scope, signature, parameter_names) {}
  DECLARE_DECLARABLE_BOILERPLATE(Macro, macro);

 protected:
  Macro(Declarable::Kind type, const std::string& name, Scope* scope,
        TypeSignature signature, const NameVector* parameter_names)
      : Callable(type, name, scope, signature, parameter_names) {}
};

class MacroList : public Declarable {
 public:
  MacroList() : Declarable(Declarable::kMacroList) {}
  DECLARE_DECLARABLE_BOILERPLATE(MacroList, macro_list);
  const std::vector<Macro*>& list() { return list_; }
  void AddMacro(Macro* macro) { list_.push_back(macro); }

 private:
  std::vector<Macro*> list_;
};

std::ostream& operator<<(std::ostream& os, const Callable& m) {
  os << "macro " << m.signature().return_type << " " << m.name()
     << m.signature().parameter_types;
  return os;
}

std::ostream& operator<<(std::ostream& os, const Variable& v) {
  os << "variable " << v.name() << ": " << v.type();
  return os;
}

class Builtin : public Callable {
 public:
  Builtin(const std::string& name, bool java_script, Scope* scope,
          TypeSignature signature, const NameVector* parameter_names = nullptr)
      : Callable(Declarable::kBuiltin, name, scope, signature, parameter_names),
        java_script_(java_script) {}
  DECLARE_DECLARABLE_BOILERPLATE(Builtin, builtin);
  bool IsJavaScript() const { return java_script_; }

 private:
  bool java_script_;
};

class Runtime : public Callable {
 public:
  Runtime(const std::string& name, Scope* scope, TypeSignature signature,
          const NameVector* parameter_names = nullptr)
      : Callable(Declarable::kRuntime, name, scope, signature,
                 parameter_names) {}
  DECLARE_DECLARABLE_BOILERPLATE(Runtime, runtime);
};

#undef DECLARE_DECLARABLE_BOILERPLATE

std::ostream& operator<<(std::ostream& os, const Builtin& b) {
  os << "builtin " << b.signature().return_type << " " << b.name()
     << b.signature().parameter_types;
  return os;
}

std::ostream& operator<<(std::ostream& os, const Runtime& b) {
  os << "runtime " << b.signature().return_type << " " << b.name()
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

  std::set<const Variable*> GetLiveTypeVariables() {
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

  std::string sourceFileAndLineNumber(antlr4::ParserRuleContext* context) {
    return current_source_file_context_->sourceFileAndLineNumber(context);
  }

  void AddControlSplitChangedVariables(antlr4::ParserRuleContext* context,
                                       const std::set<const Variable*>& vars) {
    control_split_changed_variables_[context] = vars;
  }

  const std::set<const Variable*>& GetControlSplitChangedVariables(
      antlr4::ParserRuleContext* context) {
    return control_split_changed_variables_.find(context)->second;
  }

  class CurrentCallActivator {
   public:
    CurrentCallActivator(GlobalContext& context, Callable* callable)
        : context_(context) {
      context_.current_callable_ = callable;
    }
    ~CurrentCallActivator() { context_.current_callable_ = nullptr; }

   private:
    GlobalContext& context_;
  };

  TypeOracle& GetTypeOracle() { return type_oracle_; }

  Callable* GetCurrentCall() const { return current_callable_; }

  std::map<std::string, std::vector<OperationHandler>> op_handlers_;

 private:
  bool verbose_;
  int next_scope_number_;
  int next_label_number_;
  Module default_module_;
  std::vector<Scope*> scopes_;
  TypeOracle type_oracle_;
  Callable* current_callable_;
  SourceFileContext* current_source_file_context_;
  std::map<antlr4::ParserRuleContext*, std::set<const Variable*>>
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

Macro* Scope::DeclareMacro(antlr4::ParserRuleContext* context,
                           const std::string& name, Scope* scope,
                           TypeSignature signature,
                           const NameVector* parameter_names) {
  auto i = lookup_.find(name);
  if (i == lookup_.end()) {
    lookup_[name] = new MacroList();
    i = lookup_.find(name);
  } else if (i->second->kind() != Declarable::kMacroList) {
    std::stringstream s;
    s << "cannot redeclare " << name << " as a non-macro at "
      << global_context_.sourceFileAndLineNumber(context) << std::endl;
    ReportError(s.str());
  }
  MacroList* macro_list = MacroList::cast(i->second);
  for (auto macro : macro_list->list()) {
    if (signature.parameter_types == macro->signature().parameter_types) {
      std::stringstream s;
      s << "cannot redeclare " << name
        << " as a macro with identical parameter list "
        << signature.parameter_types
        << global_context_.sourceFileAndLineNumber(context) << std::endl;
      ReportError(s.str());
    }
  }
  Macro* result = new Macro(name, scope, signature, parameter_names);
  macro_list->AddMacro(result);
  if (global_context_.verbose()) {
    std::cout << "declared " << *result << std::endl;
  }
  return result;
}

Builtin* Scope::DeclareBuiltin(antlr4::ParserRuleContext* context,
                               const std::string& name, bool java_script,
                               Scope* scope, TypeSignature signature,
                               const NameVector* parameter_names) {
  CheckAlreadyDeclared(context, name, "builtin");
  Builtin* result =
      new Builtin(name, java_script, scope, signature, parameter_names);
  lookup_[name] = result;
  if (global_context_.verbose()) {
    std::cout << "declared " << *result << std::endl;
  }
  return result;
}

Runtime* Scope::DeclareRuntime(antlr4::ParserRuleContext* context,
                               const std::string& name, Scope* scope,
                               TypeSignature signature,
                               const NameVector* parameter_names) {
  CheckAlreadyDeclared(context, name, "runtime");
  Runtime* result = new Runtime(name, scope, signature, parameter_names);
  lookup_[name] = result;
  if (global_context_.verbose()) {
    std::cout << "declared " << *result << std::endl;
  }
  return result;
}

Variable* Scope::DeclareVariable(antlr4::ParserRuleContext* context,
                                 const std::string& var, Type type) {
  std::string name(std::string("v") + "_" + var +
                   std::to_string(scope_number_));
  CheckAlreadyDeclared(context, var, "variable");
  Variable* result = new Variable(var, name, type);
  lookup_[var] = result;
  if (global_context_.verbose()) {
    std::cout << "declared " << var << " (type " << type << ")" << std::endl;
  }
  return result;
}

Parameter* Scope::DeclareParameter(antlr4::ParserRuleContext* context,
                                   const std::string& name, Type type) {
  CheckAlreadyDeclared(context, name, "parameter");
  std::string mangled_name(std::string("p_") + name);
  Parameter* result = new Parameter(mangled_name, type);
  lookup_[name] = result;
  return result;
}

void Scope::DeclareVerbatim(const std::string& name, TypeOracle& oracle,
                            const std::string& value) {
  if (lookup_.find(name) != lookup_.end()) {
    ReportError(name + " declared multiple times");
  }
  lookup_[name] = new Verbatim(oracle, value);
}

void Scope::AddLiveVariables(std::set<const Variable*>& set) {
  for (auto current : lookup_) {
    if (current.second->IsVariable()) {
      set.insert(Variable::cast(current.second));
    }
  }
}

void Scope::CheckAlreadyDeclared(antlr4::ParserRuleContext* context,
                                 const std::string& name,
                                 const char* new_type) {
  auto i = lookup_.find(name);
  if (i != lookup_.end()) {
    std::stringstream s;
    s << "cannot redeclare " << name << " (type " << new_type << ") at "
      << global_context_.sourceFileAndLineNumber(context)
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
      CodeStubAssemblerParser::ModuleDeclarationContext* context) override {
    std::string module_name = context->IDENTIFIER()->getSymbol()->getText();
    Module* saved_module = module_;
    module_ = global_context_.GetModule(module_name);
    Scope::Activator activator(module_->scope());
    auto result = visitChildren(context);
    module_ = saved_module;
    return result;
  }

  antlrcpp::Any visitType(
      CodeStubAssemblerParser::TypeContext* context) override {
    assert(antlrcpp::is<antlr4::tree::TerminalNode*>(context->children[0]));
    antlr4::tree::TerminalNode* tnode =
        dynamic_cast<antlr4::tree::TerminalNode*>(context->children[0]);
    antlr4::Token* symbol = tnode->getSymbol();
    return GetTypeOracle().NewInstance(symbol->getText());
  }

  antlrcpp::Any visitStatementScope(
      CodeStubAssemblerParser::StatementScopeContext* context) override {
    Scope* scope = global_context_.GetStatementScope(context);
    Scope::Activator activator(scope);
    return context->statementList()->accept(this);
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

  TypeOracle& GetTypeOracle() { return global_context_.GetTypeOracle(); }

  const Value* LookupValue(antlr4::ParserRuleContext* context,
                           const std::string& id) {
    const Declarable* declarable = global_context_.Lookup(id);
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
                       const TypeList& parameter_types) {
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
                     const std::string& name, const TypeList& parameter_types) {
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

  GlobalContext& global_context_;
  Module* module_;
};

class DeclarationVisitor : public FileVisitor {
 public:
  explicit DeclarationVisitor(GlobalContext& global_context)
      : FileVisitor(global_context) {}

  antlrcpp::Any visitTypeDeclaration(
      CodeStubAssemblerParser::TypeDeclarationContext* context) override {
    std::string type_class_name(
        context->STRING_LITERAL()->getSymbol()->getText());
    std::string* parent_class_name_ptr = nullptr;
    type_class_name = type_class_name.substr(1, type_class_name.length() - 2);
    std::string generates_class_name(type_class_name);
    if (context->extendsDeclaration() != nullptr) {
      std::string parent_class_name(context->extendsDeclaration()
                                        ->STRING_LITERAL()
                                        ->getSymbol()
                                        ->getText());
      parent_class_name =
          parent_class_name.substr(1, parent_class_name.length() - 2);
      parent_class_name_ptr = &parent_class_name;
    }
    if (context->generatesDeclaration() != nullptr) {
      generates_class_name = context->generatesDeclaration()
                                 ->STRING_LITERAL()
                                 ->getSymbol()
                                 ->getText();
      generates_class_name =
          generates_class_name.substr(1, generates_class_name.length() - 2);
    }
    if (context->SINGLETON() != nullptr) {
      GetTypeOracle().RegisterSingletonTypeClass(
          type_class_name, generates_class_name, parent_class_name_ptr);
    } else {
      GetTypeOracle().RegisterTypeClass(type_class_name, generates_class_name,
                                        parent_class_name_ptr);
    }
    return defaultResult();
  }

  antlrcpp::Any visitExternalBuiltin(
      CodeStubAssemblerParser::ExternalBuiltinContext* context) override {
    std::string builtin_name(context->IDENTIFIER()->getSymbol()->getText());
    if (global_context_.verbose()) {
      std::cout << "found declaration of external builtin " << builtin_name
                << " with signature ";
    }
    Type return_type = GetTypeOracle().GetVoidType();
    if (context->optionalType()->type() != NULL) {
      return_type = context->optionalType()->type()->accept(this).as<Type>();
    }
    TypeList parameter_types = context->typeList()->accept(this).as<TypeList>();
    if (parameter_types.types->size() == 0 ||
        !GetTypeOracle().Is((*parameter_types.types)[0], CONTEXT_TYPE_STRING)) {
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

    TypeSignature signature = {return_type, parameter_types};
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
    TypeList parameter_types = context->typeList()->accept(this).as<TypeList>();
    if (parameter_types.types->size() == 0 ||
        !GetTypeOracle().Is((*parameter_types.types)[0], CONTEXT_TYPE_STRING)) {
      std::stringstream stream;
      stream << "first parameter to runtime " << runtime_name
             << " is not a context but should be at "
             << global_context_.sourceFileAndLineNumber(context);
      ReportError(stream.str());
    }

    TypeSignature signature = {return_type, parameter_types};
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
    Type return_type = GetTypeOracle().GetVoidType();
    if (context->optionalType()->type() != NULL) {
      return_type = context->optionalType()->type()->accept(this).as<Type>();
    }
    TypeList parameter_types = context->typeList()->accept(this).as<TypeList>();
    TypeSignature signature = {return_type, parameter_types};
    if (global_context_.verbose()) {
      std::cout << signature << std::endl;
    }
    Macro* macro =
        TopScope()->DeclareMacro(context, macro_name, nullptr, signature);
    if (context->TERMINUS() != nullptr) {
      macro->SetTerminus();
    }
    std::string op;
    if (context->STRING_LITERAL() != nullptr) {
      OperationHandler handler({macro_name, parameter_types, return_type});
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

      const TypeList& parameter_types = signature.parameter_types;
      if (parameter_types.types->size() != 1) {
        std::stringstream s;
        s << "implicit cast operators doesn't only have a single parameter at "
          << global_context_.sourceFileAndLineNumber(context) << std::endl;
        ReportError(s.str());
      }
      GetTypeOracle().RegisterImplicitConversion(signature.return_type,
                                                 (*parameter_types.types)[0]);
    }

    return defaultResult();
  };

  antlrcpp::Any visitBuiltinDeclaration(
      CodeStubAssemblerParser::BuiltinDeclarationContext* context) override {
    std::string builtin_name(context->IDENTIFIER()->getSymbol()->getText());
    if (global_context_.verbose()) {
      std::cout << "found declaration of builtin " << builtin_name;
    }
    Scope* enclosing_scope = TopScope();
    Type return_type = GetTypeOracle().GetVoidType();
    if (context->optionalType()->type() != NULL) {
      return_type = context->optionalType()->type()->accept(this).as<Type>();
    }
    Scope* new_scope = new Scope(global_context_);
    Scope::Activator s(new_scope);
    auto parameter_list_result = context->parameterList()->accept(this);
    ParameterList name_and_types = parameter_list_result.as<ParameterList>();
    if (name_and_types.types->size() == 0 ||
        !GetTypeOracle().Is((*name_and_types.types)[0], CONTEXT_TYPE_STRING)) {
      std::stringstream stream;
      stream << "first parameter to builtin " << builtin_name
             << " is not a context but should be at "
             << global_context_.sourceFileAndLineNumber(context);
      ReportError(stream.str());
    }
    if (global_context_.verbose()) {
      std::cout << builtin_name << " with parameter list " << name_and_types;
    }
    TypeSignature signature = {return_type, {name_and_types.types}};
    if (global_context_.verbose()) {
      std::cout << " resulting in signature " << signature << std::endl;
    }

    bool java_script = context->JAVASCRIPT() != nullptr;
    bool varargs = context->parameterList()->VARARGS() != nullptr;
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

    defined_builtins_.push_back(enclosing_scope->DeclareBuiltin(
        context, builtin_name, java_script, new_scope, signature,
        name_and_types.names));
    context->helperBody()->accept(this);
    return defaultResult();
  };

  antlrcpp::Any visitTypeList(
      CodeStubAssemblerParser::TypeListContext* context) override {
    auto result_untyped = FileVisitor::visitTypeList(context);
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
      CodeStubAssemblerParser::ParameterContext* context) override {
    Type type = context->type()->accept(this).as<Type>();
    std::string name(context->IDENTIFIER()->getSymbol()->getText());
    TopScope()->DeclareParameter(context, name, type);
    NameAndType result({name, type});
    return result;
  }

  antlrcpp::Any visitParameterList(
      CodeStubAssemblerParser::ParameterListContext* context) override {
    auto result_untyped = FileVisitor::visitParameterList(context);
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
      CodeStubAssemblerParser::VariableDeclarationContext* context) override {
    std::string variable_name = context->IDENTIFIER()->getSymbol()->getText();
    Type type = context->type()->accept(this).as<Type>();
    TopScope()->DeclareVariable(context, variable_name, type);
    if (context->expression() != nullptr) {
      context->expression()->accept(this);
      if (global_context_.verbose()) {
        std::cout << "variable " << variable_name << " has expression at "
                  << context->expression() << " at "
                  << global_context_.sourceFileAndLineNumber(context)
                  << std::endl;
      }
    }
    return defaultResult();
  }

  antlrcpp::Any visitVerbatimDeclaration(
      CodeStubAssemblerParser::VerbatimDeclarationContext* context) override {
    std::string verbatim_name = context->IDENTIFIER()->getSymbol()->getText();
    std::string value = context->STRING_LITERAL()->getSymbol()->getText();
    TopScope()->DeclareVerbatim(verbatim_name, GetTypeOracle(),
                                value.substr(1, value.length() - 2));
    visitChildren(context);
    return defaultResult();
  }

  antlrcpp::Any visitIfStatement(
      CodeStubAssemblerParser::IfStatementContext* context) override {
    PushControlSplit();
    auto result = visitChildren(context);
    auto changed_vars = PopControlSplit();
    global_context_.AddControlSplitChangedVariables(context, changed_vars);
    return defaultResult();
  }

  antlrcpp::Any visitWhileLoop(
      CodeStubAssemblerParser::WhileLoopContext* context) override {
    context->expression()->accept(this);
    PushControlSplit();
    context->statementBlock()->accept(this);
    auto changed_vars = PopControlSplit();
    global_context_.AddControlSplitChangedVariables(context, changed_vars);
    return GetTypeOracle().GetLiveType();
  }

  antlrcpp::Any visitAssignment(
      CodeStubAssemblerParser::AssignmentContext* context) override {
    std::string value_name = context->IDENTIFIER()->getSymbol()->getText();
    const Value* value = LookupValue(context, value_name);
    if (value->IsVariable()) {
      const Variable* variable = Variable::cast(value);
      bool was_live = MarkVariableModified(variable);
      if (was_live && global_context_.verbose()) {
        std::cout << *variable << " was modified in control split at "
                  << global_context_.sourceFileAndLineNumber(context)
                  << std::endl;
      }
    }
    visitChildren(context);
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
      if (builtin->IsJavaScript()) {
        new_contents_stream
            << "TFJ(" << builtin->name()
            << ", SharedFunctionInfo::kDontAdaptArgumentsSentinel";
      } else {
        new_contents_stream << "TFS(" << builtin->name();
        for (auto parameter : (*builtin->parameter_names())) {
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

  std::vector<Builtin*> defined_builtins_;
  std::vector<LiveAndChanged> live_and_changed_variables_;
};

class VisitResult {
 public:
  VisitResult(Type type, const std::string& variable)
      : type_(type), variable_(variable) {}
  Type type() const { return type_; }
  const std::string& variable() const { return variable_; }

 private:
  Type type_;
  std::string variable_;
};

class BuiltinImplementationVisitor : public FileVisitor {
 public:
  explicit BuiltinImplementationVisitor(GlobalContext& global_context)
      : FileVisitor(global_context), next_temp_(0) {
    current_out_ = nullptr;
  }

  antlrcpp::Any visitBuiltinDeclaration(
      CodeStubAssemblerParser::BuiltinDeclarationContext* context) override {
    std::string builtin_name = context->IDENTIFIER()->getSymbol()->getText();
    out() << "TF_BUILTIN(" << builtin_name << ", "
          << CamelifyString(CurrentModule()->name()) << "BuiltinsAssembler) {"
          << std::endl;
    Builtin* builtin = LookupBuiltin(context, builtin_name);
    if (builtin->IsJavaScript()) {
      out() << "  Node* argc = Parameter(BuiltinDescriptor::kArgumentsCount);"
            << std::endl;
      out() << "  CodeStubArguments args(this, ChangeInt32ToIntPtr(argc));"
            << std::endl;
      out() << "  Node* receiver = args.GetReceiver();" << std::endl;
      out() << "  USE(receiver);" << std::endl;
    }

    GlobalContext::CurrentCallActivator activator(global_context_, builtin);
    Scope::Activator activate(builtin->scope());
    context->parameterList()->accept(this);
    context->helperBody()->accept(this);
    out() << "}" << std::endl;

    return defaultResult();
  }

  antlrcpp::Any visitModuleDeclaration(
      CodeStubAssemblerParser::ModuleDeclarationContext* context) override {
    std::string module_name = context->IDENTIFIER()->getSymbol()->getText();
    Module* module = global_context_.GetModule(module_name);

    std::ostream& o = module->implementation_stream();

    o << "#include "
         "\"src/builtins/builtins-"
      << module_name << "-gen.h\"" << std::endl;
    o << "#include "
         "\"src/builtins/"
         "builtins-utils-gen.h\""
      << std::endl;
    o << "#include "
         "\"src/builtins/"
         "builtins.h\""
      << std::endl;
    o << "#include "
         "\"src/code-factory.h\""
      << std::endl;
    o << "#include "
         "\"src/factory-inl.h\""
      << std::endl;
    o << "#include "
         "\"src/objects.h\""
      << std::endl
      << std::endl;

    o << "namespace v8 {" << std::endl
      << "namespace internal {" << std::endl
      << std::endl;

    FileVisitor::visitModuleDeclaration(context);

    o << "}  // namepsace internal" << std::endl
      << "}  // namespace v8" << std::endl
      << std::endl;

    return defaultResult();
  }

  antlrcpp::Any visitParameter(
      CodeStubAssemblerParser::ParameterContext* context) override {
    antlrcpp::Any result = visitChildren(context);
    std::string parameter_name = context->IDENTIFIER()->getSymbol()->getText();
    const Value* val = LookupValue(context, parameter_name);
    std::string var = val->value();
    if (global_context_.verbose()) {
      std::cout << "generating code for parameter " << val << " at "
                << global_context_.sourceFileAndLineNumber(context)
                << std::endl;
    }
    if (GetTypeOracle().Is(val->type(), CONTEXT_TYPE_STRING)) {
      out() << "  TNode<Context> " << var << " = UncheckedCast<Context>(";
      Type type = context->type()->accept(this);
      const char* parameter_selector =
          (global_context_.GetCurrentCall()->IsBuiltin() &&
           Builtin::cast(global_context_.GetCurrentCall())->IsJavaScript())
              ? "BuiltinDescriptor::kContext"
              : "Descriptor::kContext";
      out() << "Parameter(" << parameter_selector << "));" << std::endl;
    } else if (val->type() == GetTypeOracle().GetObjectType()) {
      out() << "  TNode<Object> " << var
            << " = UncheckedCast<Object>(Parameter(Descriptor::k"
            << CamelifyString(parameter_name) << "));" << std::endl;
    } else {
      out() << "  Node* " << var << " = Parameter(Descriptor::k"
            << CamelifyString(parameter_name) << ");" << std::endl;
    }
    out() << "  USE(" << var << ");" << std::endl;
    if (global_context_.verbose()) {
      std::cout << "done generating code for parameter " << val << " at "
                << global_context_.sourceFileAndLineNumber(context)
                << std::endl;
    }
    return VisitResult(val->type(), var);
  }

  antlrcpp::Any visitVariableDeclaration(
      CodeStubAssemblerParser::VariableDeclarationContext* context) override {
    std::string variable_name = context->IDENTIFIER()->getSymbol()->getText();
    const Variable* variable =
        Variable::cast(LookupValue(context, variable_name));
    VisitResult expression_result(GetTypeOracle().GetVoidType(), "");
    if (context->expression()) {
      expression_result = context->expression()->accept(this);
    }
    out() << "  TVARIABLE(";
    out() << GetTypeOracle().GetGeneratedTNodeTypeName(variable->type());
    out() << ", " << variable->value() << ");" << std::endl;
    if (context->expression() != nullptr) {
      VisitResult result = GenerateTypedAssignment(
          context, variable->type(), expression_result.type(),
          expression_result.variable());
      out() << "  " << variable->value() << " = " << result.variable() << ";"
            << std::endl;
    }
    out() << "  auto " << variable->value() << "_ptr = &" << variable->value()
          << ";" << std::endl;
    out() << "  USE(" << variable->value() << "_ptr);" << std::endl;
    return GetTypeOracle().GetLiveType();
  }

  antlrcpp::Any visitHelperCallStatement(
      CodeStubAssemblerParser::HelperCallStatementContext* context) override {
    out() << "  ";
    VisitResult result = FileVisitor::visitHelperCallStatement(context);
    return (result.type() == GetTypeOracle().GetNotLiveType())
               ? GetTypeOracle().GetNotLiveType()
               : GetTypeOracle().GetLiveType();
  }

  VisitResult GenerateCall(antlr4::ParserRuleContext* context,
                           const std::string& callable_name,
                           const std::vector<VisitResult>& parameters) {
    TypeList signature_type_list;
    signature_type_list.types = new TypeVector();
    for (auto param : parameters) {
      signature_type_list.types->push_back(param.type());
    }

    Callable* callable =
        LookupCall(context, callable_name, signature_type_list);
    Type return_type = callable->signature().return_type;

    size_t caller_size = parameters.size();
    size_t callee_size = callable->signature().parameter_types.types->size();
    if (caller_size != callee_size) {
      std::stringstream stream;
      stream << "parameter count "
                "mismatch calling "
             << *callable << ": expected " << std::to_string(callee_size)
             << ", found " << std::to_string(caller_size) << ")" << std::endl;
      ReportError(stream.str());
    }

    std::vector<std::string> variables;
    for (size_t current = 0; current < parameters.size(); ++current) {
      VisitResult result = GenerateTypedAssignment(
          context, (*callable->signature().parameter_types.types)[current],
          parameters[current].type(), parameters[current].variable());
      variables.push_back(result.variable());
    }

    std::string temp;
    if (return_type == GetTypeOracle().GetBranchType()) {
      out() << "  ";
    } else if (return_type != GetTypeOracle().GetVoidType()) {
      temp = GenerateNewTempVariable(return_type);
      out() << "UncheckedCast<";
      out() << GetTypeOracle().GetGeneratedTNodeTypeName(return_type);
      out() << ">(";
    }
    if (callable->IsBuiltin()) {
      out() << "CallBuiltin(Builtins::k" << callable->name() << ", ";
    } else if (callable->IsMacro()) {
      out() << callable->name() << "(";
    } else if (callable->IsRuntime()) {
      out() << "CallRuntime(Runtime::k" << callable->name() << ", ";
    } else {
      UNREACHABLE();
    }
    if (global_context_.verbose()) {
      std::cout << " generating code "
                   "for call to "
                << callable_name << " at "
                << global_context_.sourceFileAndLineNumber(context)
                << std::endl;
    }

    for (size_t current = 0; current < parameters.size(); ++current) {
      if (current != 0) {
        out() << ", ";
      }
      out() << variables[current];
    }
    if (global_context_.verbose()) {
      std::cout << " finished "
                   "generating code for "
                   "call to "
                << callable_name << " at "
                << global_context_.sourceFileAndLineNumber(context)
                << std::endl;
    }
    if (return_type != GetTypeOracle().GetBranchType()) {
      if (return_type != GetTypeOracle().GetVoidType()) {
        out() << ")";
      }
      out() << ");" << std::endl;
    }
    if (callable->terminus()) {
      return_type = GetTypeOracle().GetNotLiveType();
    }
    return VisitResult(return_type, temp);
  }

  antlrcpp::Any visitHelperCall(
      CodeStubAssemblerParser::HelperCallContext* context) override {
    if (context->MIN() != nullptr || context->MAX()) {
      std::string op = context->MIN() != nullptr
                           ? context->MIN()->getSymbol()->getText()
                           : context->MAX()->getSymbol()->getText();
      if (context->argumentList()->argument().size() != 2) {
        std::stringstream s;
        s << "min and max operators must have exactly 2 parameter at "
          << global_context_.sourceFileAndLineNumber(context) << std::endl;
        ReportError(s.str());
      }
      VisitResult left = context->argumentList()->argument()[0]->accept(this);
      VisitResult right = context->argumentList()->argument()[1]->accept(this);
      std::vector<VisitResult> parameters({left, right});
      return GenerateOperation(context, op, parameters);
    } else {
      std::string callable_name = context->IDENTIFIER()->getSymbol()->getText();
      std::vector<VisitResult> param_results;
      for (auto arg : context->argumentList()->argument()) {
        VisitResult arg_result = arg->accept(this);
        param_results.push_back(arg_result);
      }
      return GenerateCall(context, callable_name, param_results);
    }
  }

  antlrcpp::Any visitAssignmentExpression(
      CodeStubAssemblerParser::AssignmentExpressionContext* context) override {
    return context->conditionalExpression()->accept(this);
  }

  antlrcpp::Any visitConditionalExpression(
      CodeStubAssemblerParser::ConditionalExpressionContext* context) override {
    if (context->assignmentExpression().size() != 0) {
      int label_number = global_context_.GetNextLabelNumber();
      std::string label_true("label_true");
      label_true += std::to_string(label_number);
      std::string label_false("label_false");
      label_false += std::to_string(label_number);
      std::string label_done("label_done");
      label_done += std::to_string(label_number);

      std::string merge_variable = NewTempVariable();
      std::string f1 = NewTempVariable();
      std::string f2 = NewTempVariable();

      out() << "  auto " << f1 << " = [=](){" << std::endl;
      VisitResult left = context->assignmentExpression()[0]->accept(this);
      out() << "  return " << left.variable() << ";" << std::endl;
      out() << "  };" << std::endl;
      out() << "  auto " << f2 << " = [=](){" << std::endl;
      VisitResult right = context->assignmentExpression()[1]->accept(this);
      out() << "  return " << right.variable() << ";" << std::endl;
      out() << "  };" << std::endl;

      Type common_type = GetCommonType(context, left.type(), right.type());
      out() << "  TVARIABLE(";
      out() << GetTypeOracle().GetGeneratedTNodeTypeName(common_type);
      out() << ", " << merge_variable << ");" << std::endl;
      out() << "  auto " << merge_variable << "_ptr = &" << merge_variable
            << ";" << std::endl;
      out() << "  USE(" << merge_variable << "_ptr);" << std::endl;

      out() << "  Label " << label_true << "(this);" << std::endl;
      out() << "  Label " << label_false << "(this);" << std::endl;
      out() << "  Label " << label_done << "(this";

      out() << ");" << std::endl;

      VisitResult expression_result =
          context->logicalORExpression()->accept(this);
      if (expression_result.type() == GetTypeOracle().GetBranchType()) {
        out() << ", &" << label_true << ", &" << label_false << ");"
              << std::endl;
      } else {
        out() << "  Branch(" << expression_result.variable();
        out() << ", &" << label_true << ", &" << label_false << ");"
              << std::endl;
      }

      out() << "  BIND(&" << label_true << ");" << std::endl;
      out() << "  " << merge_variable << " = " << f1 << "();" << std::endl;
      out() << "  Goto(&" << label_done << ");" << std::endl;

      out() << "  BIND(&" << label_false << ");" << std::endl;
      out() << "  " << merge_variable << " = " << f2 << "();" << std::endl;
      out() << "  Goto(&" << label_done << ");" << std::endl;
      out() << "  BIND(&" << label_done << ");" << std::endl;

      return VisitResult(common_type, merge_variable + "_ptr->value()");
    } else {
      return context->logicalORExpression()->accept(this);
    }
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
      CodeStubAssemblerParser::EqualityExpressionContext* context) override {
    if (context->op != nullptr) {
      VisitResult left = context->equalityExpression()->accept(this);
      VisitResult right = context->relationalExpression()->accept(this);
      std::vector<VisitResult> parameters({left, right});
      return GenerateOperation(context, context->op->getText(), parameters);
    } else {
      return context->relationalExpression()->accept(this);
    }
  }

  antlrcpp::Any visitRelationalExpression(
      CodeStubAssemblerParser::RelationalExpressionContext* context) override {
    if (context->op != nullptr) {
      VisitResult left = context->relationalExpression()->accept(this);
      VisitResult right = context->shiftExpression()->accept(this);
      std::vector<VisitResult> parameters({left, right});
      return GenerateOperation(context, context->op->getText(), parameters);
    } else {
      return context->shiftExpression()->accept(this);
    }
  }

  antlrcpp::Any visitShiftExpression(
      CodeStubAssemblerParser::ShiftExpressionContext* context) override {
    return context->additiveExpression()->accept(this);
  }

  antlrcpp::Any visitAdditiveExpression(
      CodeStubAssemblerParser::AdditiveExpressionContext* context) override {
    if (context->op != nullptr) {
      VisitResult left = context->additiveExpression()->accept(this);
      VisitResult right = context->multiplicativeExpression()->accept(this);
      std::vector<VisitResult> parameters({left, right});
      return GenerateOperation(context, context->op->getText(), parameters);
    } else {
      return context->multiplicativeExpression()->accept(this);
    }
  }

  antlrcpp::Any visitMultiplicativeExpression(
      CodeStubAssemblerParser::MultiplicativeExpressionContext* context)
      override {
    return context->unaryExpression()->accept(this);
  }

  antlrcpp::Any visitUnaryExpression(
      CodeStubAssemblerParser::UnaryExpressionContext* context) override {
    return context->arrayAccess()->accept(this);
  }

  antlrcpp::Any visitArrayAccess(
      CodeStubAssemblerParser::ArrayAccessContext* context) override {
    if (context->arrayAccess() != nullptr) {
      VisitResult array = context->arrayAccess()->accept(this);
      VisitResult index = context->fieldAccess()->accept(this);
      std::vector<VisitResult> parameters({array, index});
      return GenerateOperation(context, "[]", parameters);
    } else {
      return context->fieldAccess()->accept(this);
    }
  }

  antlrcpp::Any visitFieldAccess(
      CodeStubAssemblerParser::FieldAccessContext* context) override {
    if (context->IDENTIFIER() != nullptr) {
      VisitResult object = context->primaryExpression()->accept(this);
      std::vector<VisitResult> parameters({object});
      return GenerateOperation(
          context, "." + context->IDENTIFIER()->getSymbol()->getText(),
          parameters);
    } else {
      return context->primaryExpression()->accept(this);
    }
  }

  antlrcpp::Any visitPrimaryExpression(
      CodeStubAssemblerParser::PrimaryExpressionContext* context) override {
    if (context->IDENTIFIER() != nullptr) {
      std::string value_name = context->IDENTIFIER()->getSymbol()->getText();
      const Value* value = LookupValue(context, value_name);
      std::string value_string = value->value();
      if (value->IsVariable()) {
        value_string += "_ptr->value()";
      }
      return VisitResult(value->type(), value_string);
    } else if (context->CAST_KEYWORD() != nullptr) {
      VisitResult expression_result = context->expression()->accept(this);
      Type casted_type = context->type()->accept(this);
      std::vector<VisitResult> parameters({expression_result});
      return GenerateOperation(context, "cast<>", parameters, &casted_type);
    } else if (context->ARGUMENTS() != nullptr) {
      return VisitResult(GetTypeOracle().GetArgumentsType(), "args");
    } else if (context->RECEIVER() != nullptr) {
      return VisitResult(GetTypeOracle().GetObjectType(), "receiver");
    } else if (context->TRUE_CONSTANT() != nullptr) {
      return VisitResult(GetTypeOracle().GetBooleanType(), "TrueConstant()");
    } else if (context->FALSE_CONSTANT() != nullptr) {
      return VisitResult(GetTypeOracle().GetBooleanType(), "FalseConstant()");
    } else if (context->UNDEFINED_CONSTANT() != nullptr) {
      return VisitResult(GetTypeOracle().GetOddballType(),
                         "UndefinedConstant()");
    } else if (context->NULL_CONSTANT() != nullptr) {
      return VisitResult(GetTypeOracle().GetOddballType(), "NullConstant()");
    } else if (context->expression() != nullptr) {
      return context->expression()->accept(this);
    } else if (context->helperCall() != nullptr) {
      return context->helperCall()->accept(this);
    } else if (context->DECIMAL_LITERAL() != nullptr) {
      Type type = GetTypeOracle().GetMinimalNumericTypeForDecimalValue(
          context->DECIMAL_LITERAL()->getSymbol()->getText());
      std::string temp = GenerateNewTempVariable(type);
      out() << context->DECIMAL_LITERAL()->getSymbol()->getText();
      out() << ";" << std::endl;
      return VisitResult(type, temp);
    } else if (context->STRING_LITERAL() != nullptr) {
      std::string temp =
          GenerateNewTempVariable(GetTypeOracle().GetStringType());
      out() << "HeapConstant(isolate()->factory()->NewStringFromAsciiChecked(";
      out() << context->STRING_LITERAL()->getSymbol()->getText();
      out() << "));" << std::endl;
      return VisitResult(GetTypeOracle().GetStringType(), temp);
    } else {
      assert(false);
    }
    return VisitResult(GetTypeOracle().GetVoidType(), "<<unknown>>");
  }

  antlrcpp::Any visitAssignment(
      CodeStubAssemblerParser::AssignmentContext* context) override {
    std::string value_name = context->IDENTIFIER()->getSymbol()->getText();
    const Value* value = LookupValue(context, value_name);
    if (!value->IsVariable()) {
      std::stringstream s;
      s << "left hand side of assignment (" << value_name
        << ") must be variable at "
        << global_context_.sourceFileAndLineNumber(context) << std::endl;
      ReportError(s.str());
    }
    const Variable* variable = Variable::cast(value);
    VisitResult expression_result = context->expression()->accept(this);
    Type variable_type = variable->type();
    VisitResult assignment_result = GenerateTypedAssignment(
        context, variable_type, expression_result.type(),
        expression_result.variable());
    out() << "  " << variable->value() << " = " << assignment_result.variable();
    out() << ";" << std::endl;
    return GetTypeOracle().GetLiveType();
  }

  antlrcpp::Any visitStatementList(
      CodeStubAssemblerParser::StatementListContext* context) override {
    Type result = GetTypeOracle().GetLiveType();
    for (auto s : context->statement()) {
      if (result == GetTypeOracle().GetNotLiveType()) {
        std::stringstream stream;
        stream << "statement after "
                  "control has left "
                  "block "
               << global_context_.sourceFileAndLineNumber(s) << std::endl;
        ReportError(stream.str());
      }
      auto statement_result = s->accept(this);
      assert(statement_result.is<Type>());
      Type type = statement_result;
      if (type == GetTypeOracle().GetNotLiveType()) {
        result = GetTypeOracle().GetNotLiveType();
      }
    }
    return result;
  }

  antlrcpp::Any visitReturnStatement(
      CodeStubAssemblerParser::ReturnStatementContext* context) override {
    Callable* callable = global_context_.GetCurrentCall();
    Type return_type = callable->signature().return_type;
    VisitResult expression_result = context->expression()->accept(this);
    out() << "  Return(" << expression_result.variable() << ");" << std::endl;
    return GetTypeOracle().GetNotLiveType();
  }

  antlrcpp::Any visitIfStatement(
      CodeStubAssemblerParser::IfStatementContext* context) override {
    int label_number = global_context_.GetNextLabelNumber();
    std::string label_true("label_true");
    label_true += std::to_string(label_number);
    std::string label_false("label_false");
    label_false += std::to_string(label_number);
    std::string label_done("label_done");
    label_done += std::to_string(label_number);

    bool has_else = context->statementBlock().size() == 2;
    out() << "  Label " << label_true << "(this);" << std::endl;
    if (has_else) {
      out() << "  Label " << label_false << "(this);" << std::endl;
    }
    out() << "  Label " << label_done << "(this";
    OutputChangedVarsFromControlSplit(context);
    out() << ");" << std::endl;
    VisitResult expression_result = context->expression()->accept(this);
    if (expression_result.type() != GetTypeOracle().GetBranchType() &&
        expression_result.type() != GetTypeOracle().GetBitType()) {
      std::stringstream s;
      s << "illegal expresion type " << expression_result.type()
        << " used for if expression at "
        << global_context_.sourceFileAndLineNumber(context) << std::endl;
      ReportError(s.str());
    }
    if (expression_result.type() == GetTypeOracle().GetBranchType()) {
      std::string branch_false_label = has_else ? label_false : label_done;
      out() << ", &" << label_true << ", &" << branch_false_label << ");"
            << std::endl;
      out() << "  BIND(&" << label_true << ");" << std::endl;
    } else if (has_else) {
      out() << "  Branch(" << expression_result.variable();
      out() << ", &" << label_true << ", &" << label_false << ");" << std::endl;
      out() << "  BIND(&" << label_true << ");" << std::endl;
    } else {
      out() << "  GotoIfNot(" << expression_result.variable();
      out() << ", &" << label_done << ");" << std::endl;
    }

    Type left_live = context->statementBlock()[0]->accept(this);
    Type right_live = GetTypeOracle().GetLiveType();

    if (left_live == GetTypeOracle().GetLiveType()) {
      out() << "  Goto(&" << label_done << ");" << std::endl;
    }
    if (has_else) {
      out() << "  BIND(&" << label_false << ");" << std::endl;
      right_live = context->statementBlock()[1]->accept(this);
      if (right_live == GetTypeOracle().GetLiveType()) {
        out() << "  Goto(&" << label_done << ");" << std::endl;
      }
    }
    bool done_reachable = (left_live == GetTypeOracle().GetLiveType() ||
                           right_live == GetTypeOracle().GetLiveType());

    if (done_reachable) {
      out() << "  BIND(&" << label_done << ");" << std::endl;
    }

    return done_reachable ? GetTypeOracle().GetLiveType()
                          : GetTypeOracle().GetNotLiveType();
  }

  antlrcpp::Any visitWhileLoop(
      CodeStubAssemblerParser::WhileLoopContext* context) override {
    int label_number = global_context_.GetNextLabelNumber();
    std::string label_header("label_header");
    label_header += std::to_string(label_number);
    std::string label_body("label_body");
    label_body += std::to_string(label_number);
    std::string label_exit("label_exit");
    label_exit += std::to_string(label_number);
    out() << "  Label " << label_header << "(this";
    OutputChangedVarsFromControlSplit(context);
    out() << ");" << std::endl;
    out() << "  Label " << label_body << "(this);" << std::endl;
    out() << "  Label " << label_exit << "(this);" << std::endl;

    out() << "  Goto(&" << label_header << ");" << std::endl;
    out() << "  BIND(&" << label_header << ");" << std::endl;
    VisitResult expression_result = context->expression()->accept(this);
    if (expression_result.type() == GetTypeOracle().GetBranchType()) {
      out() << ", &" << label_body << ", &" << label_exit << ");" << std::endl;
    } else {
      UNIMPLEMENTED();
    }
    out() << "  BIND(&" << label_body << ");" << std::endl;
    context->statementBlock()->accept(this);
    out() << "  Goto(&" << label_header << ");" << std::endl;
    out() << "  BIND(&" << label_exit << ");" << std::endl;
    return GetTypeOracle().GetLiveType();
  }

  void GenerateImplementation(const std::string& dir, Module* module) {
    std::string new_contents(module->implementation());
    std::string file_name =
        dir + "/builtins-" + module->name() + "-from-idl-gen.cc";
    ReplaceFileContentsIfDifferent(file_name, new_contents);
  }

 private:
  void OutputChangedVarsFromControlSplit(antlr4::ParserRuleContext* context) {
    const std::set<const Variable*>& changed_vars =
        global_context_.GetControlSplitChangedVariables(context);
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

  Type GetCommonType(antlr4::ParserRuleContext* context, Type left,
                     Type right) {
    Type common_type = GetTypeOracle().GetVoidType();
    if (GetTypeOracle().IsAssignableFrom(left, right)) {
      common_type = left;
    } else if (GetTypeOracle().IsAssignableFrom(right, left)) {
      common_type = right;
    } else {
      std::stringstream s;
      s << "illegal combination of types " << left << " and " << right << " at "
        << global_context_.sourceFileAndLineNumber(context) << std::endl;
      ReportError(s.str());
    }
    return common_type;
  }

  VisitResult GenerateOperation(antlr4::ParserRuleContext* context,
                                const std::string& operation,
                                const std::vector<VisitResult>& parameters,
                                Type* return_type = nullptr) {
    TypeList parameter_types;
    parameter_types.types = new TypeVector();
    for (auto p : parameters) {
      parameter_types.types->push_back(p.type());
    }

    auto i = global_context_.op_handlers_.find(operation);
    if (i != global_context_.op_handlers_.end()) {
      for (auto handler : i->second) {
        if (GetTypeOracle().IsCompatableSignature(handler.parameter_types,
                                                  parameter_types)) {
          if (return_type == nullptr ||
              (GetTypeOracle().IsSubclass(*return_type, handler.result_type))) {
            return GenerateCall(context, handler.macro_name, parameters);
          }
        }
      }
    }
    std::stringstream s;
    s << "cannot find implementation of operation \"" << operation
      << "\" with types " << parameter_types << " at "
      << global_context_.sourceFileAndLineNumber(context) << std::endl;
    ReportError(s.str());
    return VisitResult(GetTypeOracle().GetVoidType(), "");
  }

  std::string NewTempVariable() {
    std::string name("t");
    name += std::to_string(next_temp_++);
    return name;
  }

  void GenerateUncheckedCast(const std::string& raw_node, Type type) {
    out() << raw_node;
  }

  VisitResult GenerateTypedAssignment(antlr4::ParserRuleContext* context,
                                      Type destination_type, Type source_type,
                                      const std::string& source) {
    if (GetTypeOracle().IsImplicitlyConverableFrom(destination_type,
                                                   source_type)) {
      VisitResult result(source_type, source);
      std::vector<VisitResult> parameters({result});
      return GenerateOperation(context, "cast<>", parameters,
                               &destination_type);
    } else if (GetTypeOracle().IsAssignableFrom(destination_type,
                                                source_type)) {
      return VisitResult(destination_type, source);
    } else {
      std::stringstream s;
      s << "cannot use expression of type " << source_type
        << " as a value of type " << destination_type << " at "
        << global_context_.sourceFileAndLineNumber(context) << std::endl;
      ReportError(s.str());
    }
    return VisitResult(GetTypeOracle().GetVoidType(), "");
  }

  void GenerateParameterMode(CodeStubAssembler::ParameterMode mode) {
    if (mode == CodeStubAssembler::SMI_PARAMETERS) {
      out() << "CodeStubAssembler:"
               ":SMI_PARAMETERS";
    } else {
      out() << "CodeStubAssembler:"
               ":INTPTR_"
               "PARAMETERS";
    }
  }

  //  friend class ExpressionHandler;
  std::string GenerateNewTempVariable(Type type) {
    std::string temp = NewTempVariable();
    out() << "  " << GetTypeOracle().GetGeneratedTypeName(type) << " " << temp
          << " = ";
    return temp;
  }

  std::string GenerateNewTempVariableFromExpression(
      antlr4::ParserRuleContext* context, Type type) {
    VisitResult result = context->accept(this);
    std::string temp = GenerateNewTempVariable(type);
    out() << result.variable() << ";";
    return temp;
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

  int32_t next_temp_;
  std::ostream* current_out_;
};

class FailedParseErrorStrategy : public antlr4::DefaultErrorStrategy {
 public:
  FailedParseErrorStrategy() : DefaultErrorStrategy(), failed_(false) {}
  void reportError(antlr4::Parser* recognizer,
                   const antlr4::RecognitionException& e) override {
    antlr4::DefaultErrorStrategy::reportError(recognizer, e);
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
    std::vector<SourceFileContext> file_contexts;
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

      // Otherwise it's a .csa
      // file, parse it and
      // remember the syntax tree
      context.name = argv[i];
      context.stream = new antlr4::ANTLRFileStream(context.name.c_str());
      context.lexer = new CodeStubAssemblerLexer(context.stream);
      context.tokens = new antlr4::CommonTokenStream(context.lexer);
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
            std::cout << "done "
                         "declaring "
                      << context.name << std::endl;
          }
        }

        std::string output_header_path = output_directory;
        output_header_path +=
            "/builtin-definitions-"
            "from-idl.h";
        visitor.GenerateHeader(output_header_path);
      }

      BuiltinImplementationVisitor visitor(global_context);
      for (auto context : file_contexts) {
        visitor.visitSourceFile(&context);
        if (global_context.verbose()) {
          std::cout << "done generating "
                       "code for "
                    << context.name << std::endl;
        }
      }

      for (auto& module : global_context.GetModules()) {
        visitor.GenerateImplementation(output_directory, module.second);
      }
    }
  } catch (...) {
    return -1;
  }
  return 0;
}

}  // namespace torque
}  // namespace internal
}  // namespace v8

int main(int argc, const char** argv) {
  return v8::internal::torque::WrappedMain(argc, argv);
}
