// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <cctype>

#include "src/torque/earley-parser.h"
#include "src/torque/torque-parser.h"
#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

using TypeList = std::vector<TypeExpression*>;
using GenericParameters = std::vector<std::string>;

struct NameAndType {
  std::string name;
  TypeExpression* type;
};

struct ExpressionWithSource {
  Expression* expression;
  std::string source;
};

enum class ParseResultHolderBase::TypeId {
  kStdString,
  kBool,
  kStdVectorOfString,
  kExpressionPtr,
  kLocationExpressionPtr,
  kStatementPtr,
  kDeclarationPtr,
  kTypeExpressionPtr,
  kLabelBlockPtr,
  kNameAndType,
  kStdVectorOfNameAndType,
  kIncrementDecrementOperator,
  kOptionalStdString,
  kStdVectorOfStatementPtr,
  kStdVectorOfDeclarationPtr,
  kStdVectorOfExpressionPtr,
  kExpressionWithSource,
  kParameterList,
  kRangeExpression,
  kOptionalRangeExpression,
  kTypeList,
  kOptionalTypeList,
  kLabelAndTypes,
  kStdVectorOfLabelAndTypes,
  kStdVectorOfLabelBlockPtr,
  kOptionalStatementPtr,
  kOptionalExpressionPtr
};

template <>
const ParseResultTypeId ParseResultHolder<std::string>::id =
    ParseResultTypeId::kStdString;
template <>
const ParseResultTypeId ParseResultHolder<bool>::id = ParseResultTypeId::kBool;
template <>
const ParseResultTypeId ParseResultHolder<std::vector<std::string>>::id =
    ParseResultTypeId::kStdVectorOfString;
template <>
const ParseResultTypeId ParseResultHolder<Declaration*>::id =
    ParseResultTypeId::kDeclarationPtr;
template <>
const ParseResultTypeId ParseResultHolder<TypeExpression*>::id =
    ParseResultTypeId::kTypeExpressionPtr;
template <>
const ParseResultTypeId ParseResultHolder<LabelBlock*>::id =
    ParseResultTypeId::kLabelBlockPtr;
template <>
const ParseResultTypeId ParseResultHolder<Expression*>::id =
    ParseResultTypeId::kExpressionPtr;
template <>
const ParseResultTypeId ParseResultHolder<LocationExpression*>::id =
    ParseResultTypeId::kLocationExpressionPtr;
template <>
const ParseResultTypeId ParseResultHolder<Statement*>::id =
    ParseResultTypeId::kStatementPtr;
template <>
const ParseResultTypeId ParseResultHolder<NameAndType>::id =
    ParseResultTypeId::kNameAndType;
template <>
const ParseResultTypeId ParseResultHolder<std::vector<NameAndType>>::id =
    ParseResultTypeId::kStdVectorOfNameAndType;
template <>
const ParseResultTypeId ParseResultHolder<IncrementDecrementOperator>::id =
    ParseResultTypeId::kIncrementDecrementOperator;
template <>
const ParseResultTypeId ParseResultHolder<base::Optional<std::string>>::id =
    ParseResultTypeId::kOptionalStdString;
template <>
const ParseResultTypeId ParseResultHolder<std::vector<Statement*>>::id =
    ParseResultTypeId::kStdVectorOfStatementPtr;
template <>
const ParseResultTypeId ParseResultHolder<std::vector<Declaration*>>::id =
    ParseResultTypeId::kStdVectorOfDeclarationPtr;
template <>
const ParseResultTypeId ParseResultHolder<std::vector<Expression*>>::id =
    ParseResultTypeId::kStdVectorOfExpressionPtr;
template <>
const ParseResultTypeId ParseResultHolder<ExpressionWithSource>::id =
    ParseResultTypeId::kExpressionWithSource;
template <>
const ParseResultTypeId ParseResultHolder<ParameterList>::id =
    ParseResultTypeId::kParameterList;
template <>
const ParseResultTypeId ParseResultHolder<RangeExpression>::id =
    ParseResultTypeId::kRangeExpression;
template <>
const ParseResultTypeId ParseResultHolder<base::Optional<RangeExpression>>::id =
    ParseResultTypeId::kOptionalRangeExpression;
template <>
const ParseResultTypeId ParseResultHolder<TypeList>::id =
    ParseResultTypeId::kTypeList;
template <>
const ParseResultTypeId ParseResultHolder<base::Optional<TypeList>>::id =
    ParseResultTypeId::kOptionalTypeList;
template <>
const ParseResultTypeId ParseResultHolder<LabelAndTypes>::id =
    ParseResultTypeId::kLabelAndTypes;
template <>
const ParseResultTypeId ParseResultHolder<std::vector<LabelAndTypes>>::id =
    ParseResultTypeId::kStdVectorOfLabelAndTypes;
template <>
const ParseResultTypeId ParseResultHolder<std::vector<LabelBlock*>>::id =
    ParseResultTypeId::kStdVectorOfLabelBlockPtr;
template <>
const ParseResultTypeId ParseResultHolder<base::Optional<Statement*>>::id =
    ParseResultTypeId::kOptionalStatementPtr;
template <>
const ParseResultTypeId ParseResultHolder<base::Optional<Expression*>>::id =
    ParseResultTypeId::kOptionalExpressionPtr;

namespace {

base::Optional<ParseResult> AddGlobalDeclaration(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(1, child_results.size());
  Declaration* declaration = child_results[0].Cast<Declaration*>();
  CurrentAst::Get().declarations().push_back(declaration);
  return base::nullopt;
}

template <class T, class... Args>
T* MakeNode(Args... args) {
  return CurrentAst::Get().AddNode(std::unique_ptr<T>(
      new T(CurrentSourcePosition::Get(), std::move(args)...)));
}

base::Optional<ParseResult> MakeCall(std::vector<ParseResult> child_results) {
  DCHECK_EQ(4, child_results.size());
  std::string callee = std::move(child_results[0].Cast<std::string>());
  TypeList generic_args = std::move(child_results[1].Cast<TypeList>());
  std::vector<Expression*> args =
      std::move(child_results[2].Cast<std::vector<Expression*>>());
  std::vector<std::string> labels =
      std::move(child_results[3].Cast<std::vector<std::string>>());
  Expression* result =
      MakeNode<CallExpression>(callee, false, generic_args, args, labels);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeBinaryOperator(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(3, child_results.size());
  Expression* left = child_results[0].Cast<Expression*>();
  std::string op = std::move(child_results[1].Cast<std::string>());
  Expression* right = child_results[2].Cast<Expression*>();
  Expression* result = MakeNode<CallExpression>(
      op, true, TypeList{}, std::vector<Expression*>{left, right},
      std::vector<std::string>{});
  return ParseResult{result};
}

base::Optional<ParseResult> MakeUnaryOperator(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  std::string op = std::move(child_results[0].Cast<std::string>());
  Expression* e = child_results[1].Cast<Expression*>();
  Expression* result = MakeNode<CallExpression>(op, true, TypeList{},
                                                std::vector<Expression*>{e},
                                                std::vector<std::string>{});
  return ParseResult{result};
}

template <bool has_varargs>
base::Optional<ParseResult> MakeParameterListFromTypes(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(1, child_results.size());
  TypeList types = std::move(child_results[0].Cast<TypeList>());
  ParameterList result;
  result.types = std::move(types);
  result.has_varargs = has_varargs;
  return ParseResult{std::move(result)};
}
template <bool has_varargs>
base::Optional<ParseResult> MakeParameterListFromNameAndTypeList(
    std::vector<ParseResult> child_results) {
  DCHECK(child_results.size() >= 1 && child_results.size() <= 2);
  std::vector<NameAndType> params =
      std::move(child_results[0].Cast<std::vector<NameAndType>>());
  std::string arguments_variable = "";
  if (child_results.size() >= 2)
    arguments_variable = std::move(child_results[1].Cast<std::string>());
  ParameterList result;
  for (NameAndType& pair : params) {
    result.names.push_back(std::move(pair.name));
    result.types.push_back(pair.type);
  }
  result.has_varargs = has_varargs;
  result.arguments_variable = arguments_variable;
  return ParseResult{std::move(result)};
}

base::Optional<ParseResult> MakeAssertStatement(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  std::string kind = std::move(child_results[0].Cast<std::string>());
  ExpressionWithSource expr_with_source =
      std::move(child_results[1].Cast<ExpressionWithSource>());
  DCHECK(kind == "assert" || kind == "check");
  Statement* result = MakeNode<AssertStatement>(
      kind == "assert", expr_with_source.expression, expr_with_source.source);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeDebugStatement(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(1, child_results.size());
  std::string kind = std::move(child_results[0].Cast<std::string>());
  DCHECK(kind == "unreachable" || kind == "debug");
  Statement* result = MakeNode<DebugStatement>(kind, kind == "unreachable");
  return ParseResult{result};
}

base::Optional<ParseResult> MakeVoidType(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(0, child_results.size());
  TypeExpression* result = MakeNode<BasicTypeExpression>(false, "void");
  return ParseResult{result};
}

base::Optional<ParseResult> MakeExternalMacro(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(6, child_results.size());
  base::Optional<std::string> operator_name =
      std::move(child_results[0].Cast<base::Optional<std::string>>());
  std::string name = std::move(child_results[1].Cast<std::string>());
  GenericParameters generic_parameters =
      std::move(child_results[2].Cast<GenericParameters>());
  ParameterList args = std::move(child_results[3].Cast<ParameterList>());
  TypeExpression* return_type = child_results[4].Cast<TypeExpression*>();
  LabelAndTypesVector labels =
      std::move(child_results[5].Cast<LabelAndTypesVector>());
  MacroDeclaration* macro = MakeNode<ExternalMacroDeclaration>(
      name, operator_name, args, return_type, labels);
  Declaration* result;
  if (generic_parameters.empty()) {
    result = MakeNode<StandardDeclaration>(macro, nullptr);
  } else {
    result = MakeNode<GenericDeclaration>(macro, generic_parameters);
  }
  return ParseResult{result};
}

base::Optional<ParseResult> MakeTorqueMacroDeclaration(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(7, child_results.size());
  base::Optional<std::string> operator_name =
      std::move(child_results[0].Cast<base::Optional<std::string>>());
  std::string name = std::move(child_results[1].Cast<std::string>());
  GenericParameters generic_parameters =
      std::move(child_results[2].Cast<GenericParameters>());
  ParameterList args = std::move(child_results[3].Cast<ParameterList>());
  TypeExpression* return_type = child_results[4].Cast<TypeExpression*>();
  LabelAndTypesVector labels =
      std::move(child_results[5].Cast<LabelAndTypesVector>());
  base::Optional<Statement*> body =
      child_results[6].Cast<base::Optional<Statement*>>();
  MacroDeclaration* macro = MakeNode<TorqueMacroDeclaration>(
      name, operator_name, args, return_type, labels);
  Declaration* result;
  if (generic_parameters.empty()) {
    if (!body) ReportError("A non-generic declaration needs a body.");
    result = MakeNode<StandardDeclaration>(macro, *body);
  } else {
    result = MakeNode<GenericDeclaration>(macro, generic_parameters, body);
  }
  return ParseResult{result};
}

base::Optional<ParseResult> MakeTorqueBuiltinDeclaration(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(6, child_results.size());
  bool javascript_linkage = child_results[0].Cast<bool>();
  std::string name = std::move(child_results[1].Cast<std::string>());
  GenericParameters generic_parameters =
      std::move(child_results[2].Cast<GenericParameters>());
  ParameterList args = std::move(child_results[3].Cast<ParameterList>());
  TypeExpression* return_type = child_results[4].Cast<TypeExpression*>();
  base::Optional<Statement*> body =
      child_results[5].Cast<base::Optional<Statement*>>();
  BuiltinDeclaration* builtin = MakeNode<TorqueBuiltinDeclaration>(
      javascript_linkage, name, args, return_type);
  Declaration* result;
  if (generic_parameters.empty()) {
    if (!body) ReportError("A non-generic declaration needs a body.");
    result = MakeNode<StandardDeclaration>(builtin, *body);
  } else {
    result = MakeNode<GenericDeclaration>(builtin, generic_parameters, body);
  }
  return ParseResult{result};
}

base::Optional<ParseResult> MakeExternConstDeclaration(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(3, child_results.size());
  std::string name = std::move(child_results[0].Cast<std::string>());
  TypeExpression* type = child_results[1].Cast<TypeExpression*>();
  std::string literal = std::move(child_results[2].Cast<std::string>());
  Declaration* result = MakeNode<ExternConstDeclaration>(std::move(name), type,
                                                         std::move(literal));
  return ParseResult{result};
}

base::Optional<ParseResult> MakeTypeAliasDeclaration(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  std::string name = std::move(child_results[0].Cast<std::string>());
  TypeExpression* type = child_results[1].Cast<TypeExpression*>();
  Declaration* result = MakeNode<TypeAliasDeclaration>(std::move(name), type);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeTypeDeclaration(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(4, child_results.size());
  std::string name = std::move(child_results[0].Cast<std::string>());
  base::Optional<std::string> extends =
      std::move(child_results[1].Cast<base::Optional<std::string>>());
  base::Optional<std::string> generates =
      std::move(child_results[2].Cast<base::Optional<std::string>>());
  base::Optional<std::string> constexpr_generates =
      std::move(child_results[3].Cast<base::Optional<std::string>>());
  Declaration* result = MakeNode<TypeDeclaration>(
      std::move(name), std::move(extends), std::move(generates),
      std::move(constexpr_generates));
  return ParseResult{result};
}

base::Optional<ParseResult> MakeExplicitModuleDeclaration(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  std::string name = std::move(child_results[0].Cast<std::string>());
  std::vector<Declaration*> declarations =
      std::move(child_results[1].Cast<std::vector<Declaration*>>());
  Declaration* result = MakeNode<ExplicitModuleDeclaration>(
      std::move(name), std::move(declarations));
  return ParseResult{result};
}

base::Optional<ParseResult> MakeSpecializationDeclaration(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(6, child_results.size());
  std::string name = std::move(child_results[0].Cast<std::string>());
  std::vector<TypeExpression*> generic_parameters =
      std::move(child_results[1].Cast<std::vector<TypeExpression*>>());
  ParameterList parameters = std::move(child_results[2].Cast<ParameterList>());
  TypeExpression* return_type = child_results[3].Cast<TypeExpression*>();
  LabelAndTypesVector labels =
      std::move(child_results[4].Cast<LabelAndTypesVector>());
  Statement* body = child_results[5].Cast<Statement*>();
  Declaration* result = MakeNode<SpecializationDeclaration>(
      std::move(name), std::move(generic_parameters), std::move(parameters),
      return_type, std::move(labels), body);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeExternalBuiltin(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(5, child_results.size());
  bool js_linkage = child_results[0].Cast<bool>();
  std::string name = std::move(child_results[1].Cast<std::string>());
  GenericParameters generic_parameters =
      std::move(child_results[2].Cast<GenericParameters>());
  ParameterList args = std::move(child_results[3].Cast<ParameterList>());
  TypeExpression* return_type = child_results[4].Cast<TypeExpression*>();
  BuiltinDeclaration* builtin =
      MakeNode<ExternalBuiltinDeclaration>(js_linkage, name, args, return_type);
  Declaration* result;
  if (generic_parameters.empty()) {
    result = MakeNode<StandardDeclaration>(builtin, nullptr);
  } else {
    result = MakeNode<GenericDeclaration>(builtin, generic_parameters);
  }
  return ParseResult{result};
}

base::Optional<ParseResult> MakeExternalRuntime(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(3, child_results.size());
  std::string name = std::move(child_results[0].Cast<std::string>());
  ParameterList args = std::move(child_results[1].Cast<ParameterList>());
  TypeExpression* return_type = child_results[2].Cast<TypeExpression*>();
  ExternalRuntimeDeclaration* runtime =
      MakeNode<ExternalRuntimeDeclaration>(name, args, return_type);
  Declaration* result = MakeNode<StandardDeclaration>(runtime, nullptr);
  return ParseResult{result};
}

base::Optional<ParseResult> StringLiteralUnquoteAction(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(1, child_results.size());
  return ParseResult{
      StringLiteralUnquote(std::move(child_results[0].Cast<std::string>()))};
}

base::Optional<ParseResult> MakeBasicTypeExpression(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  bool is_constexpr = child_results[0].Cast<bool>();
  std::string name = std::move(child_results[1].Cast<std::string>());
  TypeExpression* result =
      MakeNode<BasicTypeExpression>(is_constexpr, std::move(name));
  return ParseResult{result};
}

base::Optional<ParseResult> MakeFunctionTypeExpression(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  std::vector<TypeExpression*> parameters =
      std::move(child_results[0].Cast<std::vector<TypeExpression*>>());
  TypeExpression* return_type = child_results[1].Cast<TypeExpression*>();
  TypeExpression* result =
      MakeNode<FunctionTypeExpression>(std::move(parameters), return_type);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeUnionTypeExpression(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  TypeExpression* a = child_results[0].Cast<TypeExpression*>();
  TypeExpression* b = child_results[1].Cast<TypeExpression*>();
  TypeExpression* result = MakeNode<UnionTypeExpression>(a, b);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeExpressionStatement(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(1, child_results.size());
  Expression* expression = child_results[0].Cast<Expression*>();
  Statement* result = MakeNode<ExpressionStatement>(expression);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeIfStatement(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(4, child_results.size());
  bool is_constexpr = child_results[0].Cast<bool>();
  Expression* condition = child_results[1].Cast<Expression*>();
  Statement* if_true = child_results[2].Cast<Statement*>();
  base::Optional<Statement*> if_false =
      child_results[3].Cast<base::Optional<Statement*>>();
  Statement* result =
      MakeNode<IfStatement>(is_constexpr, condition, if_true, if_false);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeWhileStatement(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  Expression* condition = child_results[0].Cast<Expression*>();
  Statement* body = child_results[1].Cast<Statement*>();
  Statement* result = MakeNode<WhileStatement>(condition, body);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeReturnStatement(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(1, child_results.size());
  base::Optional<Expression*> value =
      child_results[0].Cast<base::Optional<Expression*>>();
  Statement* result = MakeNode<ReturnStatement>(value);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeTailCallStatement(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(1, child_results.size());
  Expression* value = child_results[0].Cast<Expression*>();
  Statement* result = MakeNode<TailCallStatement>(CallExpression::cast(value));
  return ParseResult{result};
}

base::Optional<ParseResult> MakeVarDeclarationStatement(
    std::vector<ParseResult> child_results) {
  DCHECK(child_results.size() >= 2 && child_results.size() <= 3);
  std::string name = std::move(child_results[0].Cast<std::string>());
  TypeExpression* type = child_results[1].Cast<TypeExpression*>();
  base::Optional<Expression*> initializer;
  if (child_results.size() >= 3)
    initializer = child_results[2].Cast<Expression*>();
  Statement* result =
      MakeNode<VarDeclarationStatement>(std::move(name), type, initializer);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeBreakStatement(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(0, child_results.size());
  Statement* result = MakeNode<BreakStatement>();
  return ParseResult{result};
}

base::Optional<ParseResult> MakeContinueStatement(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(0, child_results.size());
  Statement* result = MakeNode<ContinueStatement>();
  return ParseResult{result};
}

base::Optional<ParseResult> MakeGotoStatement(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  std::string label = std::move(child_results[0].Cast<std::string>());
  std::vector<Expression*> arguments =
      std::move(child_results[1].Cast<std::vector<Expression*>>());
  Statement* result =
      MakeNode<GotoStatement>(std::move(label), std::move(arguments));
  return ParseResult{result};
}

base::Optional<ParseResult> MakeBlockStatement(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  bool deferred = child_results[0].Cast<bool>();
  std::vector<Statement*> statements =
      std::move(child_results[1].Cast<std::vector<Statement*>>());
  Statement* result = MakeNode<BlockStatement>(deferred, std::move(statements));
  return ParseResult{result};
}

base::Optional<ParseResult> MakeTryLabelStatement(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  Statement* try_block = child_results[0].Cast<Statement*>();
  std::vector<LabelBlock*> label_blocks =
      std::move(child_results[1].Cast<std::vector<LabelBlock*>>());
  Statement* result =
      MakeNode<TryLabelStatement>(try_block, std::move(label_blocks));
  return ParseResult{result};
}

base::Optional<ParseResult> MakeForOfLoopStatement(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(4, child_results.size());
  Statement* var_decl = child_results[0].Cast<Statement*>();
  Expression* iterable = child_results[1].Cast<Expression*>();
  base::Optional<RangeExpression> range =
      child_results[2].Cast<base::Optional<RangeExpression>>();
  Statement* body = child_results[3].Cast<Statement*>();
  Statement* result =
      MakeNode<ForOfLoopStatement>(var_decl, iterable, range, body);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeForLoopStatement(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(4, child_results.size());
  base::Optional<Statement*> var_decl =
      child_results[0].Cast<base::Optional<Statement*>>();
  Expression* test = child_results[1].Cast<Expression*>();
  Expression* action = child_results[2].Cast<Expression*>();
  Statement* body = child_results[3].Cast<Statement*>();
  Statement* result = MakeNode<ForLoopStatement>(var_decl, test, action, body);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeLabelBlock(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(3, child_results.size());
  std::string label = std::move(child_results[0].Cast<std::string>());
  ParameterList parameters = std::move(child_results[1].Cast<ParameterList>());
  Statement* body = child_results[2].Cast<Statement*>();
  LabelBlock* result =
      MakeNode<LabelBlock>(std::move(label), std::move(parameters), body);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeRangeExpression(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  base::Optional<Expression*> begin =
      child_results[0].Cast<base::Optional<Expression*>>();
  base::Optional<Expression*> end =
      child_results[1].Cast<base::Optional<Expression*>>();
  RangeExpression result = {begin, end};
  return ParseResult{result};
}

base::Optional<ParseResult> MakeExpressionWithSource(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(1, child_results.size());
  Expression* e = child_results[0].Cast<Expression*>();
  return ParseResult{ExpressionWithSource{e, MatchedInput::Get().ToString()}};
}

base::Optional<ParseResult> MakeIdentifierExpression(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  std::string name = std::move(child_results[0].Cast<std::string>());
  std::vector<TypeExpression*> generic_arguments =
      std::move(child_results[1].Cast<std::vector<TypeExpression*>>());
  LocationExpression* result = MakeNode<IdentifierExpression>(
      std::move(name), std::move(generic_arguments));
  return ParseResult{result};
}

base::Optional<ParseResult> MakeFieldAccessExpression(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  Expression* object = child_results[0].Cast<Expression*>();
  std::string field = std::move(child_results[1].Cast<std::string>());
  LocationExpression* result =
      MakeNode<FieldAccessExpression>(object, std::move(field));
  return ParseResult{result};
}

base::Optional<ParseResult> MakeElementAccessExpression(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  Expression* object = child_results[0].Cast<Expression*>();
  Expression* field = child_results[1].Cast<Expression*>();
  LocationExpression* result = MakeNode<ElementAccessExpression>(object, field);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeAssignmentExpression(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(3, child_results.size());
  LocationExpression* location = child_results[0].Cast<LocationExpression*>();
  base::Optional<std::string> op =
      std::move(child_results[1].Cast<base::Optional<std::string>>());
  Expression* value = child_results[2].Cast<Expression*>();
  Expression* result =
      MakeNode<AssignmentExpression>(location, std::move(op), value);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeNumberLiteralExpression(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(1, child_results.size());
  std::string number = std::move(child_results[0].Cast<std::string>());
  Expression* result = MakeNode<NumberLiteralExpression>(std::move(number));
  return ParseResult{result};
}

base::Optional<ParseResult> MakeStringLiteralExpression(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(1, child_results.size());
  std::string literal = std::move(child_results[0].Cast<std::string>());
  Expression* result = MakeNode<StringLiteralExpression>(std::move(literal));
  return ParseResult{result};
}

base::Optional<ParseResult> MakeIncrementDecrementExpressionPostfix(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  LocationExpression* location = child_results[0].Cast<LocationExpression*>();
  IncrementDecrementOperator op =
      child_results[1].Cast<IncrementDecrementOperator>();
  Expression* result =
      MakeNode<IncrementDecrementExpression>(location, op, true);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeIncrementDecrementExpressionPrefix(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  IncrementDecrementOperator op =
      child_results[0].Cast<IncrementDecrementOperator>();
  LocationExpression* location = child_results[1].Cast<LocationExpression*>();
  Expression* result =
      MakeNode<IncrementDecrementExpression>(location, op, false);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeLogicalOrExpression(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  Expression* left = child_results[0].Cast<Expression*>();
  Expression* right = child_results[1].Cast<Expression*>();
  Expression* result = MakeNode<LogicalOrExpression>(left, right);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeLogicalAndExpression(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  Expression* left = child_results[0].Cast<Expression*>();
  Expression* right = child_results[1].Cast<Expression*>();
  Expression* result = MakeNode<LogicalAndExpression>(left, right);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeConditionalExpression(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(3, child_results.size());
  Expression* condition = child_results[0].Cast<Expression*>();
  Expression* if_true = child_results[1].Cast<Expression*>();
  Expression* if_false = child_results[2].Cast<Expression*>();
  Expression* result =
      MakeNode<ConditionalExpression>(condition, if_true, if_false);
  return ParseResult{result};
}

base::Optional<ParseResult> MakeLabelAndTypes(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  std::string name = std::move(child_results[0].Cast<std::string>());
  std::vector<TypeExpression*> types =
      std::move(child_results[1].Cast<std::vector<TypeExpression*>>());
  return ParseResult{LabelAndTypes{std::move(name), std::move(types)}};
}

base::Optional<ParseResult> MakeNameAndType(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(2, child_results.size());
  std::string name = std::move(child_results[0].Cast<std::string>());
  TypeExpression* type = child_results[1].Cast<TypeExpression*>();
  return ParseResult{NameAndType{std::move(name), type}};
}

base::Optional<ParseResult> ExtractAssignmentOperator(
    std::vector<ParseResult> child_results) {
  DCHECK_EQ(1, child_results.size());
  std::string op = std::move(child_results[0].Cast<std::string>());
  base::Optional<std::string> result = std::string(op.begin() + 1, op.end());
  return ParseResult(std::move(result));
}

struct TorqueGrammar : Grammar {
  static bool MatchWhitespace(InputPosition* pos) {
    while (true) {
      if (MatchChar(std::isspace, pos)) continue;
      if (MatchString("//", pos)) {
        while (MatchChar([](char c) { return c != '\n'; }, pos)) {
        }
        continue;
      }
      return true;
    }
  }

  static bool MatchIdentifier(InputPosition* pos) {
    if (!MatchChar(std::isalpha, pos)) return false;
    while (MatchChar(std::isalnum, pos) || MatchString("_", pos)) {
    }
    return true;
  }

  static bool MatchStringLiteral(InputPosition* pos) {
    InputPosition current = *pos;
    if (MatchString("\"", &current)) {
      while (
          (MatchString("\\", &current) && MatchAnyChar(&current)) ||
          MatchChar([](char c) { return c != '"' && c != '\n'; }, &current)) {
      }
      if (MatchString("\"", &current)) {
        *pos = current;
        return true;
      }
    }
    current = *pos;
    if (MatchString("'", &current)) {
      while (
          (MatchString("\\", &current) && MatchAnyChar(&current)) ||
          MatchChar([](char c) { return c != '\'' && c != '\n'; }, &current)) {
      }
      if (MatchString("'", &current)) {
        *pos = current;
        return true;
      }
    }
    return false;
  }

  static bool MatchHexLiteral(InputPosition* pos) {
    InputPosition current = *pos;
    MatchString("-", &current);
    if (MatchString("0x", &current) && MatchChar(std::isxdigit, &current)) {
      while (MatchChar(std::isxdigit, &current)) {
      }
      *pos = current;
      return true;
    }
    return false;
  }

  static bool MatchDecimalLiteral(InputPosition* pos) {
    InputPosition current = *pos;
    bool found_digit = false;
    MatchString("-", &current);
    while (MatchChar(std::isdigit, &current)) found_digit = true;
    MatchString(".", &current);
    while (MatchChar(std::isdigit, &current)) found_digit = true;
    if (!found_digit) return false;
    *pos = current;
    if ((MatchString("e", &current) || MatchString("E", &current)) &&
        (MatchString("+", &current) || MatchString("-", &current) || true) &&
        MatchChar(std::isdigit, &current)) {
      while (MatchChar(std::isdigit, &current)) {
      }
      *pos = current;
      return true;
    }
    return true;
  }

  TorqueGrammar() : Grammar(&file) { SetWhitespace(MatchWhitespace); }

  // Result: std::string
  Symbol identifier{
      Rule(Pattern(MatchIdentifier)).WithAction(YieldMatchedInput)};

  // Result: std::string
  Symbol stringLiteral{
      Rule(Pattern(MatchStringLiteral)).WithAction(YieldMatchedInput)};

  // Result: std::string
  Symbol externalString{
      Rule(&stringLiteral).WithAction(StringLiteralUnquoteAction)};

  // Result: std::string
  Symbol decimalLiteral{
      Rule(Pattern(MatchDecimalLiteral)).WithAction(YieldMatchedInput),
      Rule(Pattern(MatchHexLiteral)).WithAction(YieldMatchedInput)};

  // Result: TypeList
  Symbol* typeList = List<TypeExpression*>(&type, Token(","));

  // Result: TypeExpression*
  Symbol simpleType{Rule(Token("("), &type, Token(")")),
                    Rule(CheckIf(Token("constexpr")), &identifier)
                        .WithAction(MakeBasicTypeExpression),
                    Rule(Token("builtin"), Token("("), typeList, Token(")"),
                         Token("=>"), &simpleType)
                        .WithAction(MakeFunctionTypeExpression)};

  // Result: TypeExpression*
  Symbol type{
      Rule(&simpleType),
      Rule(&type, Token("|"), &simpleType).WithAction(MakeUnionTypeExpression)};

  // Result: GenericParameters
  Symbol genericParameters{
      Rule(Token("<"),
           List<std::string>(Sequence(&identifier, Token(":"), Token("type")),
                             Token(",")),
           Token(">"))};

  // Result: TypeList
  Symbol genericSpecializationTypeList{Rule(Token("<"), typeList, Token(">"))};

  // Result: base::Optional<TypeList>
  Symbol* optionalGenericParameters = Optional<TypeList>(&genericParameters);

  // Result: ParameterList
  Symbol typeListMaybeVarArgs{
      Rule(Token("("), List<TypeExpression*>(Sequence(&type, Token(","))),
           Token("..."), Token(")"))
          .WithAction(MakeParameterListFromTypes<true>),
      Rule(Token("("), typeList, Token(")"))
          .WithAction(MakeParameterListFromTypes<false>)};

  // Result: LabelAndTypes
  Symbol labelParameter{
      Rule(&identifier,
           TryOrDefault<TypeList>(Sequence(Token("("), typeList, Token(")"))))
          .WithAction(MakeLabelAndTypes)};

  // Result: TypeExpression*
  Symbol optionalReturnType{Rule(Token(":"), &type),
                            Rule().WithAction(MakeVoidType)};

  // Result: LabelAndTypesVector
  Symbol* optionalLabelList{TryOrDefault<LabelAndTypesVector>(
      Sequence(Token("labels"),
               NonemptyList<LabelAndTypes>(&labelParameter, Token(","))))};

  // Result: std::vector<std::string>
  Symbol* optionalOtherwise{TryOrDefault<std::vector<std::string>>(Sequence(
      Token("otherwise"), NonemptyList<std::string>(&identifier, Token(","))))};

  // Result: NameAndType
  Symbol parameter{
      Rule(&identifier, Token(":"), &type).WithAction(MakeNameAndType)};

  // Result: ParameterList
  Symbol parameterListNoVararg{
      Rule(Token("("), List<NameAndType>(&parameter, Token(",")), Token(")"))
          .WithAction(MakeParameterListFromNameAndTypeList<false>)};

  // Result: ParameterList
  Symbol parameterListAllowVararg{
      Rule(&parameterListNoVararg),
      Rule(Token("("), NonemptyList<NameAndType>(&parameter, Token(",")),
           Token(","), Token("..."), &identifier, Token(")"))
          .WithAction(MakeParameterListFromNameAndTypeList<true>)};

  // Result: std::string
  Symbol* OneOf(std::vector<std::string> alternatives) {
    Symbol* result = NewSymbol();
    for (const std::string& s : alternatives) {
      result->AddProduction(Rule(Token(s)).WithAction(YieldMatchedInput));
    }
    return result;
  }

  // Result: Expression*
  Symbol* BinaryOperator(Symbol* nextLevel, Symbol* op) {
    Symbol* result = NewSymbol();
    *result =
        Symbol{Rule(nextLevel),
               Rule(result, op, nextLevel).WithAction(MakeBinaryOperator)};
    return result;
  }

  // Result: Expression*
  Symbol* expression = &assignmentExpression;

  // Result: IncrementDecrementOperator
  Symbol incrementDecrementOperator{
      Rule(Token("++"))
          .WithAction(
              YieldIntegralConstant<IncrementDecrementOperator,
                                    IncrementDecrementOperator::kIncrement>),
      Rule(Token("--"))
          .WithAction(
              YieldIntegralConstant<IncrementDecrementOperator,
                                    IncrementDecrementOperator::kDecrement>)};

  // Result: LocationExpression*
  Symbol locationExpression{
      Rule(&identifier, TryOrDefault<TypeList>(&genericSpecializationTypeList))
          .WithAction(MakeIdentifierExpression),
      Rule(&primaryExpression, Token("."), &identifier)
          .WithAction(MakeFieldAccessExpression),
      Rule(&primaryExpression, Token("["), expression, Token("]"))
          .WithAction(MakeElementAccessExpression)};

  // Result: std::vector<Expression*>
  Symbol argumentList{
      Rule(Token("("), List<Expression*>(expression, Token(",")), Token(")"))};

  // Result: Expression*
  Symbol callExpression{
      Rule(&identifier, TryOrDefault<TypeList>(&genericSpecializationTypeList),
           &argumentList, optionalOtherwise)
          .WithAction(MakeCall)};

  // Result: Expression*
  Symbol primaryExpression{
      Rule(&callExpression),
      Rule(&locationExpression)
          .WithAction(CastParseResult<LocationExpression*, Expression*>),
      Rule(&decimalLiteral).WithAction(MakeNumberLiteralExpression),
      Rule(&stringLiteral).WithAction(MakeStringLiteralExpression),
      Rule(Token("("), expression, Token(")"))};

  // Result: Expression*
  Symbol unaryExpression{
      Rule(&primaryExpression),
      Rule(OneOf({"+", "-", "!", "~"}), &unaryExpression)
          .WithAction(MakeUnaryOperator),
      Rule(&incrementDecrementOperator, &locationExpression)
          .WithAction(MakeIncrementDecrementExpressionPrefix),
      Rule(&locationExpression, &incrementDecrementOperator)
          .WithAction(MakeIncrementDecrementExpressionPostfix)};

  // Result: Expression*
  Symbol* multiplicativeExpression =
      BinaryOperator(&unaryExpression, OneOf({"*", "/", "%"}));

  // Result: Expression*
  Symbol* additiveExpression =
      BinaryOperator(multiplicativeExpression, OneOf({"+", "-"}));

  // Result: Expression*
  Symbol* shiftExpression =
      BinaryOperator(additiveExpression, OneOf({"<<", ">>", ">>>"}));

  // Do not allow expressions like a < b > c because this is never
  // useful and ambiguous with template parameters.
  // Result: Expression*
  Symbol relationalExpression{
      Rule(shiftExpression),
      Rule(shiftExpression, OneOf({"<", ">", "<=", ">="}), shiftExpression)
          .WithAction(MakeBinaryOperator)};

  // Result: Expression*
  Symbol* equalityExpression =
      BinaryOperator(&relationalExpression, OneOf({"==", "!="}));

  // Result: Expression*
  Symbol* bitwiseExpression =
      BinaryOperator(equalityExpression, OneOf({"&", "|"}));

  // Result: Expression*
  Symbol logicalAndExpression{
      Rule(bitwiseExpression),
      Rule(&logicalAndExpression, Token("&&"), bitwiseExpression)
          .WithAction(MakeLogicalAndExpression)};

  // Result: Expression*
  Symbol logicalOrExpression{
      Rule(&logicalAndExpression),
      Rule(&logicalOrExpression, Token("||"), &logicalAndExpression)
          .WithAction(MakeLogicalOrExpression)};

  // Result: Expression*
  Symbol conditionalExpression{
      Rule(&logicalOrExpression),
      Rule(&logicalOrExpression, Token("?"), expression, Token(":"),
           &conditionalExpression)
          .WithAction(MakeConditionalExpression)};

  // Result: base::Optional<std::string>
  Symbol assignmentOperator{
      Rule(Token("="))
          .WithAction(YieldDefaultValue<base::Optional<std::string>>),
      Rule(OneOf({"*=", "/=", "%=", "+=", "-=", "<<=", ">>=", ">>>=", "&=",
                  "^=", "|="}))
          .WithAction(ExtractAssignmentOperator)};

  // Result: Expression*
  Symbol assignmentExpression{
      Rule(&conditionalExpression),
      Rule(&locationExpression, &assignmentOperator, &assignmentExpression)
          .WithAction(MakeAssignmentExpression)};

  // Result: Statement*
  Symbol block{Rule(CheckIf(Token("deferred")), Token("{"),
                    List<Statement*>(&statement), Token("}"))
                   .WithAction(MakeBlockStatement)};

  // Result: LabelBlock*
  Symbol labelBlock{Rule(Token("label"), &identifier,
                         TryOrDefault<ParameterList>(&parameterListNoVararg),
                         &block)
                        .WithAction(MakeLabelBlock)};

  // Result: ExpressionWithSource
  Symbol expressionWithSource{
      Rule(expression).WithAction(MakeExpressionWithSource)};

  // Result: RangeExpression
  Symbol rangeSpecifier{Rule(Token("["), Optional<Expression*>(expression),
                             Token(":"), Optional<Expression*>(expression),
                             Token("]"))
                            .WithAction(MakeRangeExpression)};

  // Result: Statement*
  Symbol varDeclaration{Rule(Token("let"), &identifier, Token(":"), &type)
                            .WithAction(MakeVarDeclarationStatement)};

  // Result: Statement*
  Symbol varDeclarationWithInitialization{
      Rule(Token("let"), &identifier, Token(":"), &type, Token("="), expression)
          .WithAction(MakeVarDeclarationStatement)};

  // Disallow ambiguous dangling else by only allowing an {atomarStatement} as
  // a then-clause. Result: Statement*
  Symbol atomarStatement{
      Rule(&block),
      Rule(expression, Token(";")).WithAction(MakeExpressionStatement),
      Rule(Token("return"), Optional<Expression*>(expression), Token(";"))
          .WithAction(MakeReturnStatement),
      Rule(Token("tail"), &callExpression, Token(";"))
          .WithAction(MakeTailCallStatement),
      Rule(Token("break"), Token(";")).WithAction(MakeBreakStatement),
      Rule(Token("continue"), Token(";")).WithAction(MakeContinueStatement),
      Rule(Token("goto"), &identifier,
           TryOrDefault<std::vector<Expression*>>(&argumentList), Token(";"))
          .WithAction(MakeGotoStatement),
      Rule(OneOf({"debug", "unreachable"}), Token(";"))
          .WithAction(MakeDebugStatement)};

  // Result: Statement*
  Symbol statement{
      Rule(&atomarStatement),
      Rule(&varDeclaration, Token(";")),
      Rule(&varDeclarationWithInitialization, Token(";")),
      Rule(Token("if"), CheckIf(Token("constexpr")), Token("("), expression,
           Token(")"), &atomarStatement,
           Optional<Statement*>(Sequence(Token("else"), &statement)))
          .WithAction(MakeIfStatement),
      Rule(Token("try"), &block, NonemptyList<LabelBlock*>(&labelBlock))
          .WithAction(MakeTryLabelStatement),
      Rule(OneOf({"assert", "check"}), Token("("), &expressionWithSource,
           Token(")"), Token(";"))
          .WithAction(MakeAssertStatement),
      Rule(Token("while"), Token("("), expression, Token(")"), &atomarStatement)
          .WithAction(MakeWhileStatement),
      Rule(Token("for"), Token("("), &varDeclaration, Token("of"), expression,
           Optional<RangeExpression>(&rangeSpecifier), Token(")"),
           &atomarStatement)
          .WithAction(MakeForOfLoopStatement),
      Rule(Token("for"), Token("("),
           Optional<Statement*>(&varDeclarationWithInitialization), Token(";"),
           expression, Token(";"), expression, Token(")"), &atomarStatement)
          .WithAction(MakeForLoopStatement)};

  // Result: base::Optional<Statement*>
  Symbol optionalBody{
      Rule(&block).WithAction(
          CastParseResult<Statement*, base::Optional<Statement*>>),
      Rule(Token(";"))
          .WithAction(YieldDefaultValue<base::Optional<Statement*>>)};

  // Result: Declaration*
  Symbol declaration{
      Rule(Token("const"), &identifier, Token(":"), &type, Token("generates"),
           &externalString, Token(";"))
          .WithAction(MakeExternConstDeclaration),
      Rule(Token("type"), &identifier,
           Optional<std::string>(Sequence(Token("extends"), &identifier)),
           Optional<std::string>(Sequence(Token("generates"), &externalString)),
           Optional<std::string>(Sequence(Token("constexpr"), &externalString)),
           Token(";"))
          .WithAction(MakeTypeDeclaration),
      Rule(Token("type"), &identifier, Token("="), &type, Token(";"))
          .WithAction(MakeTypeAliasDeclaration),
      Rule(Token("extern"),
           Optional<std::string>(Sequence(Token("operator"), &externalString)),
           Token("macro"), &identifier,
           TryOrDefault<GenericParameters>(&genericParameters),
           &typeListMaybeVarArgs, &optionalReturnType, optionalLabelList,
           Token(";"))
          .WithAction(MakeExternalMacro),
      Rule(Token("extern"), CheckIf(Token("javascript")), Token("builtin"),
           &identifier, TryOrDefault<GenericParameters>(&genericParameters),
           &typeListMaybeVarArgs, &optionalReturnType, Token(";"))
          .WithAction(MakeExternalBuiltin),
      Rule(Token("extern"), Token("runtime"), &identifier,
           &typeListMaybeVarArgs, &optionalReturnType, Token(";"))
          .WithAction(MakeExternalRuntime),
      Rule(Optional<std::string>(Sequence(Token("operator"), &externalString)),
           Token("macro"), &identifier,
           TryOrDefault<GenericParameters>(&genericParameters),
           &parameterListNoVararg, &optionalReturnType, optionalLabelList,
           &optionalBody)
          .WithAction(MakeTorqueMacroDeclaration),
      Rule(CheckIf(Token("javascript")), Token("builtin"), &identifier,
           TryOrDefault<GenericParameters>(&genericParameters),
           &parameterListAllowVararg, &optionalReturnType, &optionalBody)
          .WithAction(MakeTorqueBuiltinDeclaration),
      Rule(&identifier, &genericSpecializationTypeList,
           &parameterListAllowVararg, &optionalReturnType, optionalLabelList,
           &block)
          .WithAction(MakeSpecializationDeclaration)};

  // Result: Declaration*
  Symbol moduleDeclaration{Rule(Token("module"), &identifier, Token("{"),
                                List<Declaration*>(&declaration), Token("}"))
                               .WithAction(MakeExplicitModuleDeclaration)};

  Symbol file{Rule(&file, &moduleDeclaration).WithAction(AddGlobalDeclaration),
              Rule(&file, &declaration).WithAction(AddGlobalDeclaration),
              Rule()};
};

}  // namespace

void ParseTorque(const std::string& input) { TorqueGrammar().Parse(input); }

}  // namespace torque
}  // namespace internal
}  // namespace v8
