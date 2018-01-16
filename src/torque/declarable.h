// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_DECLARABLE_H_
#define V8_TORQUE_DECLARABLE_H_

#include <string>

#include "src/torque/types.h"
#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

class Scope;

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
  bool IsClass() const { return kind() == kVerbatim; }
  bool IsValue() const { return IsVariable() || IsClass() || IsParameter(); }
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

class Class : public Value {
 public:
  explicit Class(Type type, const std::string& value)
      : Value(Declarable::kVerbatim, type), value_(value) {}
  DECLARE_DECLARABLE_BOILERPLATE(Class, class);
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
        parameter_names_(parameter_names) {}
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

 private:
  std::string name_;
  Scope* scope_;
  TypeSignature signature_;
  const NameVector* parameter_names_;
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

inline std::ostream& operator<<(std::ostream& os, const Callable& m) {
  os << "macro " << m.signature().return_type << " " << m.name()
     << m.signature().parameter_types;
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Variable& v) {
  os << "variable " << v.name() << ": " << v.type();
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Builtin& b) {
  os << "builtin " << b.signature().return_type << " " << b.name()
     << b.signature().parameter_types;
  return os;
}

inline std::ostream& operator<<(std::ostream& os, const Runtime& b) {
  os << "runtime " << b.signature().return_type << " " << b.name()
     << b.signature().parameter_types;
  return os;
}

#undef DECLARE_DECLARABLE_BOILERPLATE

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_DECLARABLE_H_
