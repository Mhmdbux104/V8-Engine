// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_TYPES_H_
#define V8_TORQUE_TYPES_H_

#include <string>
#include <vector>

#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

static const char* NEVER_TYPE_STRING = "never";
static const char* BRANCH_TYPE_STRING = "branch";
static const char* BIT_TYPE_STRING = "bit";
static const char* VOID_TYPE_STRING = "void";
static const char* TAGGED_TYPE_STRING = "tagged";
static const char* CONTEXT_TYPE_STRING = "Context";
static const char* EXCEPTION_TYPE_STRING = "Exception";
static const char* OBJECT_TYPE_STRING = "Object";
static const char* STRING_TYPE_STRING = "String";
static const char* INTPTR_TYPE_STRING = "intptr";
static const char* CONST_INT31_TYPE_STRING = "const_int31";
static const char* CONST_INT32_TYPE_STRING = "const_int32";
static const char* CONST_FLOAT64_TYPE_STRING = "const_float64";

class Label;

struct Type;
class TypeImpl {
 public:
  TypeImpl(TypeImpl* parent, const std::string& name,
           const std::string& generated_type)
      : parent_(parent), name_(name), generated_type_(generated_type) {}
  TypeImpl* parent() const { return parent_; }
  const std::string& name() const { return name_; }
  const std::string& generated_type() const { return generated_type_; }

 private:
  TypeImpl* parent_;
  std::string name_;
  std::string generated_type_;
};

typedef struct Type {
 public:
  Type() : impl_(nullptr) {}
  Type(TypeImpl* type_impl) : impl_(type_impl) {}
  bool operator==(const Type& other) const { return impl_ == other.impl_; }
  bool operator!=(const Type& other) const { return impl_ != other.impl_; }
  bool Is(const Type& other) const { return impl_ == other.impl_; }
  bool Is(const std::string& name) const { return name == impl_->name(); }

  bool IsSubclass(Type from) {
    TypeImpl* to_class = type_impl();
    TypeImpl* from_class = from.type_impl();
    while (from_class != nullptr) {
      if (to_class == from_class) return true;
      from_class = from_class->parent();
    }
    return false;
  }

  bool IsException() const { return name() == EXCEPTION_TYPE_STRING; }
  bool IsVoid() const { return name() == VOID_TYPE_STRING; }
  bool IsNever() const { return name() == NEVER_TYPE_STRING; }
  bool IsBit() const { return name() == BIT_TYPE_STRING; }
  bool IsVoidOrNever() const { return IsVoid() || IsNever(); }

  const std::string& name() const { return impl_->name(); }

  const std::string& GetGeneratedTypeName() const {
    return type_impl()->generated_type();
  }

  std::string GetGeneratedTNodeTypeName() const {
    std::string result = type_impl()->generated_type();
    result = result.substr(6, result.length() - 7);
    return result;
  }

 protected:
  TypeImpl* type_impl() const { return impl_; }

 private:
  TypeImpl* impl_;
} Type;

inline std::ostream& operator<<(std::ostream& os, Type t) {
  os << t.name().c_str();
  return os;
}

typedef std::vector<Type> TypeVector;
typedef TypeVector TypeVector;

class VisitResult {
 public:
  VisitResult() {}
  VisitResult(Type type, const std::string& variable)
      : type_(type), variable_(variable) {}
  Type type() const { return type_; }
  const std::string& variable() const { return variable_; }

 private:
  Type type_;
  std::string variable_;
};

typedef std::pair<VisitResult, VisitResult> VisitResultPair;
class VisitResultVector : public std::vector<VisitResult> {
 public:
  VisitResultVector() : std::vector<VisitResult>() {}
  VisitResultVector(std::initializer_list<VisitResult> init)
      : std::vector<VisitResult>(init) {}
  TypeVector GetTypeVector() const {
    TypeVector result;
    for (auto& visit_result : *this) {
      result.push_back(visit_result.type());
    }
    return result;
  }
};

std::ostream& operator<<(std::ostream& os, const TypeVector& types);

struct NameAndType {
  std::string name;
  Type type;
};

struct ParameterList {
  ParameterList() {}
  explicit ParameterList(const TypeVector& list) : types_(list) {}
  const TypeVector& types() const { return types_; }
  void PushBack(const NameAndType& name_and_type) {
    names_.push_back(name_and_type.name);
    types_.push_back(name_and_type.type);
  }
  NameVector names_;
  TypeVector types_;
};

struct TypeSignature {
  Type return_type;
  TypeVector parameter_types;
};

struct NameAndTypeSignature {
  TypeSignature type_signature;
  NameVector parameter_names;
  const TypeSignature& GetTypeSignature() const { return type_signature; }
  Type GetReturnType() const { return type_signature.return_type; }
  const NameVector& GetParameterNames() const { return parameter_names; }
  const TypeVector& GetParameterTypes() const {
    return type_signature.parameter_types;
  }
};

struct FullSignature {
  NameAndTypeSignature name_and_type_signature;
  NameVector exceptions;
  std::vector<Label*> exception_labels;
  const NameAndTypeSignature& GetNameAndTypeSignature() const {
    return name_and_type_signature;
  }
  const TypeSignature& GetTypeSignature() const {
    return name_and_type_signature.GetTypeSignature();
  }
  const NameVector& GetParameterNames() const {
    return name_and_type_signature.GetParameterNames();
  }
  const TypeVector& GetParameterTypes() const {
    return name_and_type_signature.GetParameterTypes();
  }
  const NameVector& GetExceptions() const { return exceptions; }
  const std::vector<Label*>& GetExceptionLabels() const {
    return exception_labels;
  }
  Type GetReturnType() const { return name_and_type_signature.GetReturnType(); }
};

std::ostream& operator<<(std::ostream& os, const ParameterList& parameters);

inline std::ostream& operator<<(std::ostream& os, const TypeSignature& sig) {
  os << sig.return_type << sig.parameter_types;
  return os;
}

std::ostream& operator<<(std::ostream& os, const FullSignature& sig);

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_TYPES_H_
