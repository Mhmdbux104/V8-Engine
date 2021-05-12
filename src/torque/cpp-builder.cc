// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/cpp-builder.h"

namespace v8 {
namespace internal {
namespace torque {
namespace cpp {

void Function::PrintDeclaration(std::ostream& stream, int indentation) const {
  stream << std::string(indentation, ' ');
  if (IsInline()) stream << "inline ";
  stream << returnType_ << " " << name_ << "(";
  bool first = true;
  for (const auto& p : parameters_) {
    if (!first) stream << ", ";
    stream << p.type;
    if (!p.name.empty()) stream << " " << p.name;
    if (!p.defaultValue.empty()) stream << " = " << p.defaultValue;
    first = false;
  }
  stream << ")";
  if (IsConst()) stream << " const";
  stream << ";\n";
}

void Function::PrintDefinition(
    std::ostream& stream, const std::function<void(std::ostream&)>& builder,
    int indentation) const {
  PrintBeginDefinitionImpl(false, stream, indentation);
  if (builder) {
    builder(stream);
  }
  PrintEndDefinition(stream, indentation);
}

void Function::PrintInlineDefinition(
    std::ostream& stream, const std::function<void(std::ostream&)>& builder,
    int indentation) const {
  PrintBeginDefinitionImpl(true, stream, indentation);
  if (builder) {
    builder(stream);
  }
  PrintEndDefinition(stream, indentation);
}

void Function::PrintBeginDefinition(std::ostream& stream,
                                    int indentation) const {
  PrintBeginDefinitionImpl(false, stream, indentation);
}

void Function::PrintBeginDefinitionImpl(bool inlined, std::ostream& stream,
                                        int indentation) const {
  std::string scope;
  if (!inlined && owningClass_) {
    scope = owningClass_->GetName();
    const auto classTemplateParameters = owningClass_->GetTemplateParameters();
    if (!classTemplateParameters.empty()) {
      stream << std::string(indentation, ' ');
      stream << "template<";
      scope += "<";
      bool first = true;
      for (const auto& p : classTemplateParameters) {
        if (!first) {
          stream << ", ";
          scope += ", ";
        }
        if (p.type.empty()) {
          stream << "class " << p.name;
        } else {
          stream << p.type << " " << p.name;
        }
        scope += p.name;
        first = false;
      }
      stream << ">\n";
      scope += ">";
    }
    scope += "::";
  }
  stream << std::string(indentation, ' ');
  stream << returnType_ << " " << scope << name_ << "(";
  bool first = true;
  for (const auto& p : parameters_) {
    if (!first) stream << ", ";
    stream << p.type;
    if (!p.name.empty()) stream << " " << p.name;
    first = false;
  }
  stream << ")";
  if (IsConst()) {
    stream << " const";
  }
  if (IsOverride()) {
    stream << " override";
  }
  stream << " {\n";
}

void Function::PrintEndDefinition(std::ostream& stream, int indentation) const {
  stream << std::string(indentation, ' ');
  stream << "}\n\n";
}

void File::BeginIncludeGuard(const std::string& name) {
  s() << "#ifndef " << name
      << "\n"
         "#define "
      << name << "\n";
}

void File::EndIncludeGuard(const std::string& name) {
  s() << "#endif // " << name << "\n";
}

void File::BeginNamespace(std::string name) {
  s() << "namespace " << name << " {\n";
  namespaces_.push(std::move(name));
}

void File::EndNamespace() {
  DCHECK(!namespaces_.empty());
  s() << "} // namespace " << namespaces_.top() << "\n";
  namespaces_.pop();
}

}  // namespace cpp
}  // namespace torque
}  // namespace internal
}  // namespace v8
