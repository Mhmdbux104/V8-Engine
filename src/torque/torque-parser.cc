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
      Rule(Pattern(MatchIdentifier)).Action(MatchInput())};

  Symbol<std::string> stringLiteral{
      Rule(Pattern(MatchStringLiteral)).Action(MatchInput())};

  Symbol<std::string> externalString{
      Rule(&stringLiteral).Action(StringLiteralUnquote)};

  Symbol<std::string> decimalLiteral{
      Rule(Pattern(MatchDecimalLiteral)).Action(MatchInput()),
      Rule(Pattern(MatchHexLiteral)).Action(MatchInput())};

  Symbol<TypeList>* typeList = List(&type, Token(","));

  Symbol<TypeExpression*> simpleType{
      Rule(Token("("), &type, Token(")")),
      Rule(Optional(Token("constexpr")), &identifier)
          .Action(MakeNode<BasicTypeExpression>()),
      Rule(Token("builtin"), Token("("), typeList, Token(")"), Token("=>"),
           &simpleType)
          .Action(MakeNode<FunctionTypeExpression>())};

  Symbol<TypeExpression*> type{Rule(&simpleType),
                               Rule(&type, Token("|"), &simpleType)
                                   .Action(MakeNode<UnionTypeExpression>())};

  Symbol<GenericParameters> genericParameters{
      Rule(Token("<"),
           List(Sequence(&identifier, Token(":"), Token("type")), Token(",")),
           Token(">"))};

  Symbol<TypeList> genericSpecializationTypeList{
      Rule(Token("<"), typeList, Token(">"))};

  Symbol<base::Optional<GenericParameters>>* optionalGenericParameters =
      Optional(&genericParameters);

  Symbol<ParameterList> typeListMaybeVarArgs{
      Rule(Token("("), List(Sequence(&type, Token(",")), Sequence()),
           Token("..."), Token(")"))
          .Action(MakeParameterList{true}),
      Rule(Token("("), typeList, Token(")")).Action(MakeParameterList{false})};

  Symbol<LabelAndTypes> labelParameter{
      Rule(&identifier,
           TryOrDefault(Sequence(Token("("), typeList, Token(")"))))
          .Action(Make<LabelAndTypes>())};

  Symbol<TypeExpression*> optionalReturnType{Rule(Token(":"), &type),
                                             Rule().Action(MakeVoidType)};
  Symbol<LabelAndTypesVector>* optionalLabelList{TryOrDefault(
      Sequence(Token("labels"), NonemptyList(&labelParameter, Token(","))))};
  Symbol<std::vector<std::string>>* optionalOtherwise{TryOrDefault(
      Sequence(Token("otherwise"), NonemptyList(&identifier, Token(","))))};

  Symbol<NameAndType> parameter{
      Rule(&identifier, Token(":"), &type).Action(Make<NameAndType>())};
  Symbol<ParameterList> parameterListNoVararg{
      Rule(Token("("), List(&parameter, Token(",")), Token(")"))
          .Action(MakeParameterList{false})};
  Symbol<ParameterList> parameterListAllowVararg{
      Rule(&parameterListNoVararg),
      Rule(Token("("), NonemptyList(&parameter, Token(",")), Token(","),
           Token("..."), &identifier, Token(")"))
          .Action(MakeParameterList{true})};

  Symbol<std::string>* OneOf(std::vector<std::string> alternatives) {
    Symbol<std::string>* result = NewSymbol<std::string>();
    for (const std::string& s : alternatives) {
      result->AddProduction(Rule(Token(s)).Action(MatchInput()));
    }
    return result;
  }

  Symbol<Expression*>* BinaryOperator(Symbol<Expression*>* nextLevel,
                                      Symbol<std::string>* op) {
    Symbol<Expression*>* result = NewSymbol<Expression*>();
    *result = Symbol<Expression*>{
        Rule(nextLevel),
        Rule(result, op, nextLevel).Action(MakeBinaryOperator)};
    return result;
  }

  Symbol<Expression*>* expression = &assignmentExpression;

  Symbol<IncrementDecrementOperator> incrementDecrementOperator{
      Rule(Token("++")).Action(Yield(IncrementDecrementOperator::kIncrement)),
      Rule(Token("--")).Action(Yield(IncrementDecrementOperator::kDecrement)),
  };

  Symbol<LocationExpression*> locationExpression{
      Rule(&identifier, TryOrDefault(&genericSpecializationTypeList))
          .Action(MakeNode<IdentifierExpression>()),
      Rule(&primaryExpression, Token("."), &identifier)
          .Action(MakeNode<FieldAccessExpression>()),
      Rule(&primaryExpression, Token("["), expression, Token("]"))
          .Action(MakeNode<ElementAccessExpression>())};
  Symbol<std::vector<Expression*>> argumentList{
      Rule(Token("("), List(expression, Token(",")), Token(")"))};

  Symbol<Expression*> primaryExpression{
      Rule(&identifier, TryOrDefault(&genericSpecializationTypeList),
           &argumentList, optionalOtherwise)
          .Action(MakeCall),
      Rule(&locationExpression),
      Rule(&decimalLiteral).Action(MakeNode<NumberLiteralExpression>()),
      Rule(&stringLiteral).Action(MakeNode<StringLiteralExpression>()),
      Rule(Token("("), expression, Token(")"))};

  Symbol<Expression*> unaryExpression{
      Rule(&primaryExpression),
      Rule(OneOf({"+", "-", "!", "~"}), &unaryExpression)
          .Action(MakeUnaryOperator),
      Rule(&incrementDecrementOperator, &locationExpression)
          .Action(MakeNode<IncrementDecrementExpression>()),
      Rule(&locationExpression, &incrementDecrementOperator)
          .Action(MakeNode<IncrementDecrementExpression>())};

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
          .Action(MakeBinaryOperator)};

  Symbol<Expression*>* equalityExpression =
      BinaryOperator(&relationalExpression, OneOf({"==", "!="}));

  Symbol<Expression*>* bitwiseExpression =
      BinaryOperator(equalityExpression, OneOf({"&", "|"}));

  Symbol<Expression*> logicalAndExpression{
      Rule(bitwiseExpression),
      Rule(&logicalAndExpression, Token("&&"), bitwiseExpression)
          .Action(MakeNode<LogicalAndExpression>())};

  Symbol<Expression*> logicalOrExpression{
      Rule(&logicalAndExpression),
      Rule(&logicalOrExpression, Token("||"), &logicalAndExpression)
          .Action(MakeNode<LogicalOrExpression>())};

  Symbol<Expression*> conditionalExpression{
      Rule(&logicalOrExpression),
      Rule(&logicalOrExpression, Token("?"), expression, Token(":"),
           &conditionalExpression)
          .Action(MakeNode<ConditionalExpression>())};

  Symbol<base::Optional<std::string>> assignmentOperator{
      Rule(Token("=")).Action(Yield(base::nullopt)),
      Rule(OneOf({"*=", "/=", "%=", "+=", "-=", "<<=", ">>=", ">>>=", "&=",
                  "^=", "|="}))
          .Action([](std::string op) {
            return std::string(op.begin() + 1, op.end());
          })};

  Symbol<Expression*> assignmentExpression{
      Rule(&conditionalExpression),
      Rule(&locationExpression, &assignmentOperator, &assignmentExpression)
          .Action(MakeNode<AssignmentExpression>())};

  Symbol<Statement*> block{Rule(Optional(Token("deferred")), Token("{"),
                                List(&statement, Sequence()), Token("}"))
                               .Action(MakeNode<BlockStatement>())};

  Symbol<LabelBlock*> labelBlock{Rule(Token("label"), &identifier,
                                      TryOrDefault(&parameterListNoVararg),
                                      &block)
                                     .Action(MakeNode<LabelBlock>())};

  Symbol<std::pair<Expression*, std::string>> expressionWithSource{
      Rule(expression).Action([](Expression* e) {
        return std::pair<Expression*, std::string>(
            e, MatchedInput::Get().ToString());
      })};

  Symbol<std::pair<base::Optional<Expression*>, base::Optional<Expression*>>>
      rangeSpecifier{Rule(Token("["), Optional(expression), Token(":"),
                          Optional(expression), Token("]"))};

  Symbol<VarDeclarationStatement*> varDeclaration{
      Rule(Token("let"), &identifier, Token(":"), &type)
          .Action(MakeNode<VarDeclarationStatement>())};

  Symbol<VarDeclarationStatement*> varDeclarationWithInitialization{
      Rule(Token("let"), &identifier, Token(":"), &type, Token("="), expression)
          .Action(MakeNode<VarDeclarationStatement>())};

  // Disallow ambiguous dangling else by only allowing an {atomarStatement} as a
  // then-clause.
  Symbol<Statement*> atomarStatement{
      Rule(&block),
      Rule(expression, Token(";")).Action(MakeNode<ExpressionStatement>()),
      Rule(Token("return"), Optional(expression), Token(";"))
          .Action(MakeNode<ReturnStatement>()),
      Rule(Token("break"), Token(";")).Action(MakeNode<BreakStatement>()),
      Rule(Token("continue"), Token(";")).Action(MakeNode<ContinueStatement>()),
      Rule(Token("goto"), &identifier, TryOrDefault(&argumentList), Token(";"))
          .Action(MakeNode<GotoStatement>()),
      Rule(OneOf({"debug", "unreachable"}), Token(";"))
          .Action(MakeDebugStatement)};

  Symbol<Statement*> statement{
      Rule(&atomarStatement),
      Rule(&varDeclaration, Token(";")),
      Rule(&varDeclarationWithInitialization, Token(";")),
      Rule(Token("if"), Optional(Token("constexpr")), Token("("), expression,
           Token(")"), &atomarStatement,
           Optional(Sequence(Token("else"), &statement)))
          .Action(MakeNode<IfStatement>()),
      Rule(Token("try"), &block, NonemptyList(&labelBlock, Sequence()))
          .Action(MakeNode<TryLabelStatement>()),
      Rule(OneOf({"assert", "check"}), Token("("), &expressionWithSource,
           Token(")"), Token(";"))
          .Action(MakeAssertStatement),
      Rule(Token("while"), Token("("), expression, Token(")"), &atomarStatement)
          .Action(MakeNode<WhileStatement>()),
      Rule(Token("for"), Token("("), &varDeclaration, Token("of"), expression,
           Optional(&rangeSpecifier), Token(")"), &atomarStatement)
          .Action(MakeNode<ForOfLoopStatement>()),
      Rule(Token("for"), Token("("),
           Optional(&varDeclarationWithInitialization), Token(";"), expression,
           Token(";"), expression, Token(")"), &atomarStatement)
          .Action(MakeNode<ForLoopStatement>())};

  Symbol<base::Optional<Statement*>> optionalBody{
      Rule(&block), Rule(Token(";")).Action(Yield(base::nullopt))};

  Symbol<Declaration*> declaration{
      Rule(Token("const"), &identifier, Token(":"), &type, Token("="),
           &externalString, Token(";"))
          .Action(MakeNode<ConstDeclaration>()),
      Rule(Token("type"), &identifier,
           Optional(Sequence(Token("extends"), &identifier)),
           Optional(Sequence(Token("generates"), &externalString)),
           Optional(Sequence(Token("constexpr"), &externalString)), Token(";"))
          .Action(MakeNode<TypeDeclaration>()),
      Rule(Token("type"), &identifier, Token("="), &type, Token(";"))
          .Action(MakeNode<TypeAliasDeclaration>()),
      Rule(Token("extern"),
           Optional(Sequence(Token("operator"), &externalString)),
           Token("macro"), &identifier, TryOrDefault(&genericParameters),
           &typeListMaybeVarArgs, &optionalReturnType, optionalLabelList,
           Token(";"))
          .Action(MakeExternalMacro),
      Rule(Token("extern"), Optional(Token("javascript")), Token("builtin"),
           &identifier, TryOrDefault(&genericParameters), &typeListMaybeVarArgs,
           &optionalReturnType, Token(";"))
          .Action(MakeExternalBuiltin),
      Rule(Token("extern"), Token("runtime"), &identifier,
           &typeListMaybeVarArgs, &optionalReturnType, Token(";"))
          .Action(MakeExternalRuntime),
      Rule(Optional(Sequence(Token("operator"), &externalString)),
           Token("macro"), &identifier, TryOrDefault(&genericParameters),
           &parameterListNoVararg, &optionalReturnType, optionalLabelList,
           &optionalBody)
          .Action(MakeTorqueMacroDeclaration),
      Rule(Optional(Token("javascript")), Token("builtin"), &identifier,
           TryOrDefault(&genericParameters), &parameterListAllowVararg,
           &optionalReturnType, &optionalBody)
          .Action(MakeTorqueBuiltinDeclaration),
      Rule(&identifier, &genericSpecializationTypeList,
           &parameterListAllowVararg, &optionalReturnType, optionalLabelList,
           &block)
          .Action(MakeNode<SpecializationDeclaration>())};

  Symbol<ModuleDeclaration*> moduleDeclaration{
      Rule(Token("module"), &identifier, Token("{"),
           List(&declaration, Sequence()), Token("}"))
          .Action(MakeNode<ExplicitModuleDeclaration>())};

  Symbol<> file{Rule(&file, &moduleDeclaration).Action(AddGlobalDeclaration),
                Rule(&file, &declaration).Action(AddGlobalDeclaration), Rule()};
};

}  // namespace

void ParseTorque(const std::string& input) { TorqueGrammar().Parse(input); }

}  // namespace torque
}  // namespace internal
}  // namespace v8
