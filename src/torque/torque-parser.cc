// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/torque/torque-parser.h"
#include "src/torque/earley-parser.h"
#include "src/torque/utils.h"

namespace v8 {
namespace internal {
namespace torque {

namespace {

using TypeList = std::vector<TypeExpression*>;
using GenericParameters = std::vector<std::string>;

struct NameAndType {
  std::string name;
  TypeExpression* type;
};

void AddGlobalDeclaration(Declaration* declaration) {
  CurrentAst::Get().declarations().push_back(declaration);
}

template <class T>
struct MakeNode {
  template <class... Args>
  T* operator()(Args... args) const {
    return CurrentAst::Get().AddNode(std::unique_ptr<T>(
        new T(CurrentSourcePosition::Get(), std::move(args)...)));
  }
};

Expression* MakeCall(std::string callee, TypeList generic_args,
                     std::vector<Expression*> args,
                     std::vector<std::string> labels) {
  return MakeNode<CallExpression>()(callee, false, generic_args, args, labels);
}

Expression* MakeBinaryOperator(Expression* left, std::string op,
                               Expression* right) {
  return MakeNode<CallExpression>()(op, true, std::vector<TypeExpression*>{},
                                    std::vector<Expression*>{left, right},
                                    std::vector<std::string>{});
}

Expression* MakeUnaryOperator(std::string op, Expression* e) {
  return MakeNode<CallExpression>()(op, true, std::vector<TypeExpression*>{},
                                    std::vector<Expression*>{e},
                                    std::vector<std::string>{});
}

struct MakeParameterList {
  bool has_varargs;
  ParameterList operator()(std::vector<TypeExpression*> types) const {
    ParameterList result;
    result.types = std::move(types);
    result.has_varargs = has_varargs;
    return result;
  }
  ParameterList operator()(std::vector<NameAndType> params,
                           std::string arguments_variable = "") const {
    ParameterList result;
    for (NameAndType& pair : params) {
      result.names.push_back(std::move(pair.name));
      result.types.push_back(pair.type);
    }
    result.has_varargs = has_varargs;
    result.arguments_variable = arguments_variable;
    return result;
  }
};

Statement* MakeAssertStatement(
    std::string kind, std::pair<Expression*, std::string> expr_with_source) {
  DCHECK(kind == "assert" || kind == "check");
  return MakeNode<AssertStatement>()(kind == "assert", expr_with_source.first,
                                     expr_with_source.second);
}

Statement* MakeDebugStatement(std::string kind) {
  DCHECK(kind == "unreachable" || kind == "debug");
  return MakeNode<DebugStatement>()(kind, kind == "unreachable");
}

TypeExpression* MakeVoidType() {
  return MakeNode<BasicTypeExpression>()(false, "void");
}

Declaration* MakeExternalMacro(base::Optional<std::string> operator_name,
                               std::string name,
                               GenericParameters generic_parameters,
                               ParameterList args, TypeExpression* return_type,
                               LabelAndTypesVector labels) {
  MacroDeclaration* macro = MakeNode<ExternalMacroDeclaration>()(
      name, operator_name, args, return_type, labels);
  if (generic_parameters.empty()) {
    return MakeNode<StandardDeclaration>()(macro, nullptr);
  } else {
    return MakeNode<GenericDeclaration>()(macro, generic_parameters);
  }
}

Declaration* MakeTorqueMacroDeclaration(
    base::Optional<std::string> operator_name, std::string name,
    GenericParameters generic_parameters, ParameterList args,
    TypeExpression* return_type, LabelAndTypesVector labels,
    base::Optional<Statement*> body) {
  MacroDeclaration* macro = MakeNode<TorqueMacroDeclaration>()(
      name, operator_name, args, return_type, labels);
  if (generic_parameters.empty()) {
    if (!body) ReportError("A non-generic declaration needs a body.");
    return MakeNode<StandardDeclaration>()(macro, *body);
  } else {
    return MakeNode<GenericDeclaration>()(macro, generic_parameters, body);
  }
}

Declaration* MakeTorqueBuiltinDeclaration(bool javascript_linkage,
                                          std::string name,
                                          GenericParameters generic_parameters,
                                          ParameterList args,
                                          TypeExpression* return_type,
                                          base::Optional<Statement*> body) {
  BuiltinDeclaration* builtin = MakeNode<TorqueBuiltinDeclaration>()(
      javascript_linkage, name, args, return_type);
  if (generic_parameters.empty()) {
    if (!body) ReportError("A non-generic declaration needs a body.");
    return MakeNode<StandardDeclaration>()(builtin, *body);
  } else {
    return MakeNode<GenericDeclaration>()(builtin, generic_parameters, body);
  }
}

Declaration* MakeExternalBuiltin(bool js_linkage, std::string name,
                                 GenericParameters generic_parameters,
                                 ParameterList args,
                                 TypeExpression* return_type) {
  BuiltinDeclaration* builtin = MakeNode<ExternalBuiltinDeclaration>()(
      js_linkage, name, args, return_type);
  if (generic_parameters.empty()) {
    return MakeNode<StandardDeclaration>()(builtin, nullptr);
  } else {
    return MakeNode<GenericDeclaration>()(builtin, generic_parameters);
  }
}

Declaration* MakeExternalRuntime(std::string name, ParameterList args,
                                 TypeExpression* return_type) {
  ExternalRuntimeDeclaration* runtime =
      MakeNode<ExternalRuntimeDeclaration>()(name, args, return_type);
  return MakeNode<StandardDeclaration>()(runtime, nullptr);
}

struct TorqueGrammar : Grammar<> {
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

  Symbol<std::string> identifier{
      Rule(Pattern(MatchIdentifier)).WithAction(MatchInput())};

  Symbol<std::string> stringLiteral{
      Rule(Pattern(MatchStringLiteral)).WithAction(MatchInput())};

  Symbol<std::string> externalString{
      Rule(&stringLiteral).WithAction(StringLiteralUnquote)};

  Symbol<std::string> decimalLiteral{
      Rule(Pattern(MatchDecimalLiteral)).WithAction(MatchInput()),
      Rule(Pattern(MatchHexLiteral)).WithAction(MatchInput())};

  Symbol<TypeList>* typeList = List(&type, Token(","));

  Symbol<TypeExpression*> simpleType{
      Rule(Token("("), &type, Token(")")),
      Rule(Optional(Token("constexpr")), &identifier)
          .WithAction(MakeNode<BasicTypeExpression>()),
      Rule(Token("builtin"), Token("("), typeList, Token(")"), Token("=>"),
           &simpleType)
          .WithAction(MakeNode<FunctionTypeExpression>())};

  Symbol<TypeExpression*> type{
      Rule(&simpleType), Rule(&type, Token("|"), &simpleType)
                             .WithAction(MakeNode<UnionTypeExpression>())};

  Symbol<GenericParameters> genericParameters{
      Rule(Token("<"),
           List(Sequence<std::string>(&identifier, Token(":"), Token("type")),
                Token(",")),
           Token(">"))};

  Symbol<TypeList> genericSpecializationTypeList{
      Rule(Token("<"), typeList, Token(">"))};

  Symbol<base::Optional<GenericParameters>>* optionalGenericParameters =
      Optional(&genericParameters);

  Symbol<ParameterList> typeListMaybeVarArgs{
      Rule(Token("("),
           List(Sequence<TypeExpression*>(&type, Token(",")), Sequence()),
           Token("..."), Token(")"))
          .WithAction(MakeParameterList{true}),
      Rule(Token("("), typeList, Token(")"))
          .WithAction(MakeParameterList{false})};

  Symbol<LabelAndTypes> labelParameter{
      Rule(&identifier,
           TryOrDefault(Sequence<TypeList>(Token("("), typeList, Token(")"))))
          .WithAction(Make<LabelAndTypes>())};

  Symbol<TypeExpression*> optionalReturnType{Rule(Token(":"), &type),
                                             Rule().WithAction(MakeVoidType)};
  Symbol<LabelAndTypesVector>* optionalLabelList{
      TryOrDefault(Sequence<LabelAndTypesVector>(
          Token("labels"), NonemptyList(&labelParameter, Token(","))))};
  Symbol<std::vector<std::string>>* optionalOtherwise{
      TryOrDefault(Sequence<std::vector<std::string>>(
          Token("otherwise"), NonemptyList(&identifier, Token(","))))};

  Symbol<NameAndType> parameter{
      Rule(&identifier, Token(":"), &type).WithAction(Make<NameAndType>())};
  Symbol<ParameterList> parameterListNoVararg{
      Rule(Token("("), List(&parameter, Token(",")), Token(")"))
          .WithAction(MakeParameterList{false})};
  Symbol<ParameterList> parameterListAllowVararg{
      Rule(&parameterListNoVararg),
      Rule(Token("("), NonemptyList(&parameter, Token(",")), Token(","),
           Token("..."), &identifier, Token(")"))
          .WithAction(MakeParameterList{true})};

  Symbol<std::string>* OneOf(std::vector<std::string> alternatives) {
    Symbol<std::string>* result = NewSymbol<std::string>();
    for (const std::string& s : alternatives) {
      result->AddProduction(Rule(Token(s)).WithAction(MatchInput()));
    }
    return result;
  }

  Symbol<Expression*>* BinaryOperator(Symbol<Expression*>* nextLevel,
                                      Symbol<std::string>* op) {
    Symbol<Expression*>* result = NewSymbol<Expression*>();
    *result = Symbol<Expression*>{
        Rule(nextLevel),
        Rule(result, op, nextLevel).WithAction(MakeBinaryOperator)};
    return result;
  }

  Symbol<Expression*>* expression = &assignmentExpression;

  Symbol<IncrementDecrementOperator> incrementDecrementOperator{
      Rule(Token("++"))
          .WithAction(Yield(IncrementDecrementOperator::kIncrement)),
      Rule(Token("--"))
          .WithAction(Yield(IncrementDecrementOperator::kDecrement)),
  };

  Symbol<LocationExpression*> locationExpression{
      Rule(&identifier, TryOrDefault(&genericSpecializationTypeList))
          .WithAction(MakeNode<IdentifierExpression>()),
      Rule(&primaryExpression, Token("."), &identifier)
          .WithAction(MakeNode<FieldAccessExpression>()),
      Rule(&primaryExpression, Token("["), expression, Token("]"))
          .WithAction(MakeNode<ElementAccessExpression>())};
  Symbol<std::vector<Expression*>> argumentList{
      Rule(Token("("), List(expression, Token(",")), Token(")"))};

  Symbol<Expression*> primaryExpression{
      Rule(&identifier, TryOrDefault(&genericSpecializationTypeList),
           &argumentList, optionalOtherwise)
          .WithAction(MakeCall),
      Rule(&locationExpression),
      Rule(&decimalLiteral).WithAction(MakeNode<NumberLiteralExpression>()),
      Rule(&stringLiteral).WithAction(MakeNode<StringLiteralExpression>()),
      Rule(Token("("), expression, Token(")"))};

  Symbol<Expression*> unaryExpression{
      Rule(&primaryExpression),
      Rule(OneOf({"+", "-", "!", "~"}), &unaryExpression)
          .WithAction(MakeUnaryOperator),
      Rule(&incrementDecrementOperator, &locationExpression)
          .WithAction(MakeNode<IncrementDecrementExpression>()),
      Rule(&locationExpression, &incrementDecrementOperator)
          .WithAction(MakeNode<IncrementDecrementExpression>())};

  Symbol<Expression*>* multiplicativeExpression =
      BinaryOperator(&unaryExpression, OneOf({"*", "/", "%"}));

  Symbol<Expression*>* additiveExpression =
      BinaryOperator(multiplicativeExpression, OneOf({"+", "-"}));

  Symbol<Expression*>* shiftExpression =
      BinaryOperator(additiveExpression, OneOf({"<<", ">>", ">>>"}));

  // Do not allow expressions like a < b > c because this is never
  // useful and ambiguous with template parameters.
  Symbol<Expression*> relationalExpression{
      Rule(shiftExpression),
      Rule(shiftExpression, OneOf({"<", ">", "<=", ">="}), shiftExpression)
          .WithAction(MakeBinaryOperator)};

  Symbol<Expression*>* equalityExpression =
      BinaryOperator(&relationalExpression, OneOf({"==", "!="}));

  Symbol<Expression*>* bitwiseExpression =
      BinaryOperator(equalityExpression, OneOf({"&", "|"}));

  Symbol<Expression*> logicalAndExpression{
      Rule(bitwiseExpression),
      Rule(&logicalAndExpression, Token("&&"), bitwiseExpression)
          .WithAction(MakeNode<LogicalAndExpression>())};

  Symbol<Expression*> logicalOrExpression{
      Rule(&logicalAndExpression),
      Rule(&logicalOrExpression, Token("||"), &logicalAndExpression)
          .WithAction(MakeNode<LogicalOrExpression>())};

  Symbol<Expression*> conditionalExpression{
      Rule(&logicalOrExpression),
      Rule(&logicalOrExpression, Token("?"), expression, Token(":"),
           &conditionalExpression)
          .WithAction(MakeNode<ConditionalExpression>())};

  Symbol<base::Optional<std::string>> assignmentOperator{
      Rule(Token("=")).WithAction(Yield(base::nullopt)),
      Rule(OneOf({"*=", "/=", "%=", "+=", "-=", "<<=", ">>=", ">>>=", "&=",
                  "^=", "|="}))
          .WithAction([](std::string op) {
            return std::string(op.begin() + 1, op.end());
          })};

  Symbol<Expression*> assignmentExpression{
      Rule(&conditionalExpression),
      Rule(&locationExpression, &assignmentOperator, &assignmentExpression)
          .WithAction(MakeNode<AssignmentExpression>())};

  Symbol<Statement*> block{Rule(Optional(Token("deferred")), Token("{"),
                                List(&statement, Sequence()), Token("}"))
                               .WithAction(MakeNode<BlockStatement>())};

  Symbol<LabelBlock*> labelBlock{Rule(Token("label"), &identifier,
                                      TryOrDefault(&parameterListNoVararg),
                                      &block)
                                     .WithAction(MakeNode<LabelBlock>())};

  Symbol<std::pair<Expression*, std::string>> expressionWithSource{
      Rule(expression).WithAction([](Expression* e) {
        return std::pair<Expression*, std::string>(
            e, MatchedInput::Get().ToString());
      })};

  Symbol<std::pair<base::Optional<Expression*>, base::Optional<Expression*>>>
      rangeSpecifier{Rule(Token("["), Optional(expression), Token(":"),
                          Optional(expression), Token("]"))};

  Symbol<VarDeclarationStatement*> varDeclaration{
      Rule(Token("let"), &identifier, Token(":"), &type)
          .WithAction(MakeNode<VarDeclarationStatement>())};

  Symbol<VarDeclarationStatement*> varDeclarationWithInitialization{
      Rule(Token("let"), &identifier, Token(":"), &type, Token("="), expression)
          .WithAction(MakeNode<VarDeclarationStatement>())};

  // Disallow ambiguous dangling else by only allowing an {atomarStatement} as a
  // then-clause.
  Symbol<Statement*> atomarStatement{
      Rule(&block),
      Rule(expression, Token(";")).WithAction(MakeNode<ExpressionStatement>()),
      Rule(Token("return"), Optional(expression), Token(";"))
          .WithAction(MakeNode<ReturnStatement>()),
      Rule(Token("break"), Token(";")).WithAction(MakeNode<BreakStatement>()),
      Rule(Token("continue"), Token(";"))
          .WithAction(MakeNode<ContinueStatement>()),
      Rule(Token("goto"), &identifier, TryOrDefault(&argumentList), Token(";"))
          .WithAction(MakeNode<GotoStatement>()),
      Rule(OneOf({"debug", "unreachable"}), Token(";"))
          .WithAction(MakeDebugStatement)};

  Symbol<Statement*> statement{
      Rule(&atomarStatement),
      Rule(&varDeclaration, Token(";")),
      Rule(&varDeclarationWithInitialization, Token(";")),
      Rule(Token("if"), Optional(Token("constexpr")), Token("("), expression,
           Token(")"), &atomarStatement,
           Optional(Sequence<Statement*>(Token("else"), &statement)))
          .WithAction(MakeNode<IfStatement>()),
      Rule(Token("try"), &block, NonemptyList(&labelBlock, Sequence()))
          .WithAction(MakeNode<TryLabelStatement>()),
      Rule(OneOf({"assert", "check"}), Token("("), &expressionWithSource,
           Token(")"), Token(";"))
          .WithAction(MakeAssertStatement),
      Rule(Token("while"), Token("("), expression, Token(")"), &atomarStatement)
          .WithAction(MakeNode<WhileStatement>()),
      Rule(Token("for"), Token("("), &varDeclaration, Token("of"), expression,
           Optional(&rangeSpecifier), Token(")"), &atomarStatement)
          .WithAction(MakeNode<ForOfLoopStatement>()),
      Rule(Token("for"), Token("("),
           Optional(&varDeclarationWithInitialization), Token(";"), expression,
           Token(";"), expression, Token(")"), &atomarStatement)
          .WithAction(MakeNode<ForLoopStatement>())};

  Symbol<base::Optional<Statement*>> optionalBody{
      Rule(&block), Rule(Token(";")).WithAction(Yield(base::nullopt))};

  Symbol<Declaration*> declaration{
      Rule(Token("const"), &identifier, Token(":"), &type, Token("="),
           &externalString, Token(";"))
          .WithAction(MakeNode<ConstDeclaration>()),
      Rule(Token("type"), &identifier,
           Optional(Sequence<std::string>(Token("extends"), &identifier)),
           Optional(Sequence<std::string>(Token("generates"), &externalString)),
           Optional(Sequence<std::string>(Token("constexpr"), &externalString)),
           Token(";"))
          .WithAction(MakeNode<TypeDeclaration>()),
      Rule(Token("type"), &identifier, Token("="), &type, Token(";"))
          .WithAction(MakeNode<TypeAliasDeclaration>()),
      Rule(Token("extern"),
           Optional(Sequence<std::string>(Token("operator"), &externalString)),
           Token("macro"), &identifier, TryOrDefault(&genericParameters),
           &typeListMaybeVarArgs, &optionalReturnType, optionalLabelList,
           Token(";"))
          .WithAction(MakeExternalMacro),
      Rule(Token("extern"), Optional(Token("javascript")), Token("builtin"),
           &identifier, TryOrDefault(&genericParameters), &typeListMaybeVarArgs,
           &optionalReturnType, Token(";"))
          .WithAction(MakeExternalBuiltin),
      Rule(Token("extern"), Token("runtime"), &identifier,
           &typeListMaybeVarArgs, &optionalReturnType, Token(";"))
          .WithAction(MakeExternalRuntime),
      Rule(Optional(Sequence<std::string>(Token("operator"), &externalString)),
           Token("macro"), &identifier, TryOrDefault(&genericParameters),
           &parameterListNoVararg, &optionalReturnType, optionalLabelList,
           &optionalBody)
          .WithAction(MakeTorqueMacroDeclaration),
      Rule(Optional(Token("javascript")), Token("builtin"), &identifier,
           TryOrDefault(&genericParameters), &parameterListAllowVararg,
           &optionalReturnType, &optionalBody)
          .WithAction(MakeTorqueBuiltinDeclaration),
      Rule(&identifier, &genericSpecializationTypeList,
           &parameterListAllowVararg, &optionalReturnType, optionalLabelList,
           &block)
          .WithAction(MakeNode<SpecializationDeclaration>())};

  Symbol<ModuleDeclaration*> moduleDeclaration{
      Rule(Token("module"), &identifier, Token("{"),
           List(&declaration, Sequence()), Token("}"))
          .WithAction(MakeNode<ExplicitModuleDeclaration>())};

  Symbol<> file{
      Rule(&file, &moduleDeclaration).WithAction(AddGlobalDeclaration),
      Rule(&file, &declaration).WithAction(AddGlobalDeclaration), Rule()};
};

}  // namespace

void ParseTorque(const std::string& input) { TorqueGrammar().Parse(input); }

}  // namespace torque
}  // namespace internal
}  // namespace v8
