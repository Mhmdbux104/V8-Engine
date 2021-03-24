// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_CPP_BUILDER_H_
#define V8_TORQUE_CPP_BUILDER_H_

#include "src/torque/ast.h"
#include "src/torque/types.h"

namespace v8 {
namespace internal {
namespace torque {
namespace cpp {

struct TemplateParameter {
  explicit TemplateParameter(std::string name) : name(std::move(name)) {}
  TemplateParameter(std::string type, std::string name)
      : name(std::move(name)), type(std::move(type)) {}

  std::string name;
  std::string type;
};

class Class {
 public:
  explicit Class(std::string name) : name_(std::move(name)) {}
  Class(std::vector<TemplateParameter> templateParameters, std::string name)
      : templateParameters_(std::move(templateParameters)),
        name_(std::move(name)) {}

  std::string GetName() const { return name_; }
  std::vector<TemplateParameter> GetTemplateParameters() const {
    return templateParameters_;
  }

 private:
  std::vector<TemplateParameter> templateParameters_;
  std::string name_;
};

class Function {
 public:
  enum FunctionFlag {
    kInline = 0x01,
    kConst = 0x02,
  };

  struct Parameter {
    std::string type;
    std::string name;
    std::string defaultValue;

    Parameter(std::string type, std::string name, std::string defaultValue = {})
        : type(std::move(type)),
          name(std::move(name)),
          defaultValue(std::move(defaultValue)) {}
  };

  explicit Function(std::string name)
      : owningClass_(nullptr), name_(std::move(name)) {}
  Function(Class* owningClass, std::string name)
      : owningClass_(owningClass), name_(std::move(name)) {}
  ~Function() = default;

  static Function DefaultGetter(std::string returnType, Class* owner,
                                std::string name) {
    Function getter(owner, std::move(name));
    getter.SetReturnType(std::move(returnType));
    getter.SetInline();
    getter.SetConst();
    return getter;
  }

  static Function DefaultSetter(Class* owner, std::string name,
                                std::string parameterType,
                                std::string parameterName) {
    Function setter(owner, std::move(name));
    setter.SetReturnType("void");
    setter.AddParameter(std::move(parameterType), std::move(parameterName));
    setter.SetInline();
    return setter;
  }

  void SetFlag(FunctionFlag flag, bool value) {
    if (value) {
      flags_ = flags_ | flag;
    } else {
      flags_ = flags_.without(flag);
    }
  }
  bool HasFlag(FunctionFlag flag) const { return (flags_ & flag) == flag; }
  void SetConst(bool value = true) { SetFlag(kConst, value); }
  bool IsConst() const { return HasFlag(kConst); }
  void SetInline(bool value = true) { SetFlag(kInline, value); }
  bool IsInline() const { return HasFlag(kInline); }

  void SetName(std::string name) { name_ = std::move(name); }
  void SetReturnType(std::string returnType) {
    returnType_ = std::move(returnType);
  }
  void AddParameter(std::string type, std::string name = {},
                    std::string defaultValue = {}) {
    parameters_.emplace_back(std::move(type), std::move(name),
                             std::move(defaultValue));
  }
  void InsertParameter(int index, std::string type, std::string name = {},
                       std::string defaultValue = {}) {
    DCHECK_GE(index, 0);
    DCHECK_LE(index, parameters_.size());
    parameters_.insert(
        parameters_.begin() + index,
        Parameter(std::move(type), std::move(name), std::move(defaultValue)));
  }
  std::vector<Parameter> GetParameters() const { return parameters_; }
  std::vector<std::string> GetParameterNames() const {
    std::vector<std::string> names;
    std::transform(parameters_.begin(), parameters_.end(),
                   std::back_inserter(names),
                   [](const Parameter& p) { return p.name; });
    return names;
  }

  void PrintDeclaration(std::ostream& stream, int indentation = 0) const;
  void PrintDefinition(std::ostream& stream,
                       const std::function<void(std::ostream&)>& builder,
                       int indentation = 0) const;
  void PrintBeginDefinition(std::ostream& stream, int indentation = 0) const;
  void PrintEndDefinition(std::ostream& stream, int indentation = 0) const;

 private:
  Class* owningClass_;
  std::string name_;
  std::string returnType_;
  std::vector<Parameter> parameters_;
  base::Flags<FunctionFlag> flags_;
};

}  // namespace cpp
}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_CPP_BUILDER_H_
