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
static const char* CONTEXT_TYPE_STRING = "Context";
static const char* EXCEPTION_TYPE_STRING = "Exception";
static const char* OBJECT_TYPE_STRING = "Object";
static const char* STRING_TYPE_STRING = "String";
static const char* INTPTR_TYPE_STRING = "intptr";
static const char* CONST_INT31_TYPE_STRING = "const_int31";
static const char* CONST_INT32_TYPE_STRING = "const_int32";
static const char* CONST_FLOAT64_TYPE_STRING = "const_float64";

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
  bool Is(const std::string& name) { return name == impl_->name(); }

  bool IsSubclass(Type from) {
    TypeImpl* to_class = type_impl();
    TypeImpl* from_class = from.type_impl();
    while (from_class != nullptr) {
      if (to_class == from_class) return true;
      from_class = from_class->parent();
    }
    return false;
  }

  bool IsVoid() const { return name() == VOID_TYPE_STRING; }
  bool IsNever() const { return name() == NEVER_TYPE_STRING; }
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

inline std::ostream& operator<<(std::ostream& os, const TypeVector& types) {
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

inline std::ostream& operator<<(std::ostream& os, const TypeList& list) {
  os << '(' << (*list.types) << ')';
  return os;
}

struct NameAndType {
  std::string name;
  Type type;
};

struct ParameterList {
  NameVector* names;
  TypeVector* types;
  ParameterList() : names(nullptr), types(nullptr) {}
  ParameterList(const TypeList& list) : names(nullptr), types(list.types) {}
  void PushBack(const NameAndType& name_and_type) {
    (*names).push_back(name_and_type.name);
    (*types).push_back(name_and_type.type);
  }
};

struct TypeSignature {
  Type return_type;
  TypeList parameter_types;
};

struct NameAndTypeSignature {
  Type return_type;
  TypeList parameter_types;
  NameVector* parameter_names;
};

struct FullSignature {
  Type return_type;
  TypeList parameter_types;
  NameVector* parameter_names;
  NameVector* exceptions;
  NameAndTypeSignature GetNameAndTypeSignature() const {
    return NameAndTypeSignature(
        {return_type, parameter_types, parameter_names});
  }
  TypeSignature GetTypeSignature() const {
    return TypeSignature({return_type, parameter_types});
  }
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
