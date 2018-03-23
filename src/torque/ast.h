// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_AST_H_
#define V8_TORQUE_AST_H_

#include <iostream>
#include <memory>
#include <string>
#include <vector>

#include "src/base/optional.h"
#include "src/base/variant.h"

namespace v8 {
namespace internal {
namespace torque {

enum class SourceId : int {};

struct SourcePosition {
  SourceId source;
  int line;
  int column;
};

struct AstNode {
  explicit AstNode(SourcePosition p) : pos(p) {}
  SourcePosition pos;
};

using LocationExpression = base::Variant<
    base::Options<struct IdentifierExpression, struct FieldAccessExpression,
                  struct ElementAccessExpression>,
    AstNode>;

using Expression = base::Variant<
    base::Options<struct CallExpression, struct LogicalOrExpression,
                  struct LogicalAndExpression, struct ConditionalExpression,
                  struct IdentifierExpression, struct StringLiteralExpression,
                  struct NumberLiteralExpression, struct FieldAccessExpression,
                  struct ElementAccessExpression, struct AssignmentExpression,
                  struct IncrementDecrementExpression, struct CastExpression>,
    AstNode>;

using Declaration = base::Variant<
    base::Options<struct TypeDeclaration, struct MacroDeclaration,
                  struct ExternalMacroDeclaration, struct BuiltinDeclaration,
                  struct ExternalBuiltinDeclaration,
                  struct ExternalRuntimeDeclaration, struct ConstDeclaration,
                  struct ModuleDeclaration>,
    AstNode>;

using Statement = base::Variant<
    base::Options<struct BlockStatement, struct ExpressionStatement,
                  struct IfStatement, struct WhileStatement,
                  struct ForLoopStatement, struct ForOfLoopStatement,
                  struct BreakStatement, struct ContinueStatement,
                  struct ReturnStatement, struct TailCallStatement,
                  struct VarDeclarationStatement, struct ThrowStatement,
                  struct TryCatchStatement>,
    AstNode>;

class Ast {
 public:
  std::vector<Declaration>& declarations() { return declarations_; }
  const std::vector<Declaration>& declarations() const { return declarations_; }
  SourceId AddSource(std::string path) {
    sources_.push_back(std::move(path));
    return static_cast<SourceId>(sources_.size() - 1);
  }
  const std::string& GetSource(SourceId id) const {
    return sources_[static_cast<int>(id)];
  }
  std::string PositionAsString(SourcePosition pos) {
    return GetSource(pos.source) + ":" + std::to_string(pos.line) + ":" +
           std::to_string(pos.column);
  }

 private:
  std::vector<Declaration> declarations_;
  std::vector<const std::string> sources_;
};

struct CallExpression : AstNode {
  CallExpression(SourcePosition p, std::string c, bool o,
                 std::vector<Expression> a)
      : AstNode(p),
        callee(std::move(c)),
        is_operator(o),
        arguments(std::move(a)) {}
  std::string callee;
  bool is_operator;
  std::vector<Expression> arguments;
};

struct LogicalOrExpression : AstNode {
  LogicalOrExpression(SourcePosition p, Expression l, Expression r)
      : AstNode(p), left(std::move(l)), right(std::move(r)) {}
  Expression left;
  Expression right;
};

struct LogicalAndExpression : AstNode {
  LogicalAndExpression(SourcePosition p, Expression l, Expression r)
      : AstNode(p), left(std::move(l)), right(std::move(r)) {}
  Expression left;
  Expression right;
};

struct ConditionalExpression : AstNode {
  ConditionalExpression(SourcePosition p, Expression c, Expression t,
                        Expression f)
      : AstNode(p),
        condition(std::move(c)),
        if_true(std::move(t)),
        if_false(std::move(f)) {}
  Expression condition;
  Expression if_true;
  Expression if_false;
};

struct IdentifierExpression : AstNode {
  IdentifierExpression(SourcePosition p, std::string n)
      : AstNode(p), name(std::move(n)) {}
  std::string name;
};

struct StringLiteralExpression : AstNode {
  StringLiteralExpression(SourcePosition p, std::string l)
      : AstNode(p), literal(std::move(l)) {}
  std::string literal;
};

struct NumberLiteralExpression : AstNode {
  NumberLiteralExpression(SourcePosition p, std::string n)
      : AstNode(p), number(std::move(n)) {}
  std::string number;
};

struct CastExpression : AstNode {
  CastExpression(SourcePosition p, std::string t, Expression v)
      : AstNode(p), type(std::move(t)), value(std::move(v)) {}
  std::string type;
  Expression value;
};

struct ElementAccessExpression : AstNode {
  ElementAccessExpression(SourcePosition p, Expression a, Expression i)
      : AstNode(p), array(std::move(a)), index(std::move(i)) {}
  Expression array;
  Expression index;
};

struct FieldAccessExpression : AstNode {
  FieldAccessExpression(SourcePosition p, Expression o, std::string f)
      : AstNode(p), object(std::move(o)), field(std::move(f)) {}
  Expression object;
  std::string field;
};

struct AssignmentExpression : AstNode {
  AssignmentExpression(SourcePosition p, LocationExpression l,
                       base::Optional<std::string> o, Expression v)
      : AstNode(p),
        location(std::move(l)),
        op(std::move(o)),
        value(std::move(v)) {}
  LocationExpression location;
  base::Optional<std::string> op;
  Expression value;
};

enum class IncrementDecrementOperator { kIncrement, kDecrement };

struct IncrementDecrementExpression : AstNode {
  IncrementDecrementExpression(SourcePosition p, LocationExpression l,
                               IncrementDecrementOperator o, bool pf)
      : AstNode(p), location(std::move(l)), op(o), postfix(pf) {}
  LocationExpression location;
  IncrementDecrementOperator op;
  bool postfix;
};

struct ExpressionStatement : AstNode {
  ExpressionStatement(SourcePosition p, Expression e)
      : AstNode(p), expression(std::move(e)) {}
  Expression expression;
};

struct StatementBlock : AstNode {
  StatementBlock(SourcePosition p, bool d, std::vector<Statement> s)
      : AstNode(p), deferred(d), statements(std::move(s)) {}
  bool deferred;
  std::vector<Statement> statements;
};

struct IfStatement : AstNode {
  IfStatement(SourcePosition p, Expression c, Statement t,
              base::Optional<Statement> f)
      : AstNode(p),
        condition(std::move(c)),
        if_true(std::move(t)),
        if_false(std::move(f)) {}
  Expression condition;
  Statement if_true;
  base::Optional<Statement> if_false;
};

struct WhileStatement : AstNode {
  WhileStatement(SourcePosition p, Expression c, Statement b)
      : AstNode(p), condition(std::move(c)), body(std::move(b)) {}
  Expression condition;
  Statement body;
};

struct ReturnStatement : AstNode {
  ReturnStatement(SourcePosition p, base::Optional<Expression> v)
      : AstNode(p), value(std::move(v)) {}
  base::Optional<Expression> value;
};

struct TailCallStatement : AstNode {
  TailCallStatement(SourcePosition p, CallExpression c)
      : AstNode(p), call(std::move(c)) {}
  CallExpression call;
};

struct VarDeclarationStatement : AstNode {
  VarDeclarationStatement(SourcePosition p, std::string n, std::string t,
                          base::Optional<Expression> i)
      : AstNode(p),
        name(std::move(n)),
        type(std::move(t)),
        initializer(std::move(i)) {}
  std::string name;
  std::string type;
  base::Optional<Expression> initializer;
};

struct BreakStatement : AstNode {
  using AstNode::AstNode;
};

struct ContinueStatement : AstNode {
  using AstNode::AstNode;
};

struct ThrowStatement : AstNode {
  ThrowStatement(SourcePosition p, std::string e)
      : AstNode(p), exception(std::move(e)) {}
  base::Optional<std::string> exception;
};

struct ForLoopStatement : AstNode {
  ForLoopStatement(SourcePosition p, base::Optional<VarDeclarationStatement> d,
                   Expression t, Expression a, Statement b)
      : AstNode(p),
        var_declaration(std::move(d)),
        test(std::move(t)),
        action(std::move(a)),
        body(std::move(b)) {}
  base::Optional<VarDeclarationStatement> var_declaration;
  Expression test;
  Expression action;
  Statement body;
};

struct ForOfLoopStatement : AstNode {
  ForOfLoopStatement(SourcePosition p, VarDeclarationStatement d, Expression i,
                     base::Optional<Expression> bg,
                     base::Optional<Expression> e, Statement bd)
      : AstNode(p),
        var_declaration(std::move(d)),
        iterable(std::move(i)),
        begin(std::move(bg)),
        end(std::move(e)),
        body(std::move(bd)) {}
  VarDeclarationStatement var_declaration;
  Expression iterable;
  base::Optional<Expression> begin;
  base::Optional<Expression> end;
  Statement body;
};

struct CatchBlock : AstNode {
  CatchBlock(SourcePosition p, std::vector<std::string> c, Statement b)
      : AstNode(p), caught(std::move(c)), body(std::move(b)) {}
  std::vector<std::string> caught;
  Statement body;
};

struct TryCatchStatement : AstNode {
  TryCatchStatement(SourcePosition p, Statement t, std::vector<CatchBlock> c)
      : AstNode(p), try_block(std::move(t)), catch_blocks(std::move(c)) {}
  Statement try_block;
  std::vector<CatchBlock> catch_blocks;
};

struct BlockStatement : AstNode {
  BlockStatement(SourcePosition p, bool d, std::vector<Statement> s)
      : AstNode(p), deferred(d), statements(std::move(s)) {}
  bool deferred;
  std::vector<Statement> statements;
};

struct TypeDeclaration : AstNode {
  TypeDeclaration(SourcePosition p, std::string n,
                  base::Optional<std::string> e, base::Optional<std::string> g)
      : AstNode(p),
        name(std::move(n)),
        extends(std::move(e)),
        generates(std::move(g)) {}
  std::string name;
  base::Optional<std::string> extends;
  base::Optional<std::string> generates;
};

struct ParameterList {
  std::vector<std::string> names;
  std::vector<std::string> types;
  bool has_varargs;
};

struct MacroDeclaration : AstNode {
  MacroDeclaration(SourcePosition p, std::string n, ParameterList pl,
                   std::string r, std::vector<std::string> t, Statement b)
      : AstNode(p),
        name(std::move(n)),
        parameters(std::move(pl)),
        return_type(std::move(r)),
        throwing(std::move(t)),
        body(std::move(b)) {}
  std::string name;
  ParameterList parameters;
  std::string return_type;
  std::vector<std::string> throwing;
  Statement body;
};

struct ExternalMacroDeclaration : AstNode {
  ExternalMacroDeclaration(SourcePosition p, std::string n, bool i,
                           base::Optional<std::string> o, ParameterList pl,
                           std::string r, std::vector<std::string> t)
      : AstNode(p),
        name(std::move(n)),
        implicit(i),
        op(std::move(o)),
        parameters(std::move(pl)),
        return_type(std::move(r)),
        throwing(std::move(t)) {}
  std::string name;
  bool implicit;
  base::Optional<std::string> op;
  ParameterList parameters;
  std::string return_type;
  std::vector<std::string> throwing;
};

struct BuiltinDeclaration : AstNode {
  BuiltinDeclaration(SourcePosition p, bool j, std::string n, ParameterList pl,
                     std::string r, Statement b)
      : AstNode(p),
        javascript_linkage(j),
        name(std::move(n)),
        parameters(std::move(pl)),
        return_type(std::move(r)),
        body(std::move(b)) {}
  bool javascript_linkage;
  std::string name;
  ParameterList parameters;
  std::string return_type;
  Statement body;
};

struct ExternalBuiltinDeclaration : AstNode {
  ExternalBuiltinDeclaration(SourcePosition p, bool j, std::string n,
                             ParameterList pl, std::string r)
      : AstNode(p),
        javascript_linkage(j),
        name(std::move(n)),
        parameters(std::move(pl)),
        return_type(std::move(r)) {}
  bool javascript_linkage;
  std::string name;
  ParameterList parameters;
  std::string return_type;
};

struct ExternalRuntimeDeclaration : AstNode {
  ExternalRuntimeDeclaration(SourcePosition p, std::string n, ParameterList pl,
                             std::string r)
      : AstNode(p),
        name(std::move(n)),
        parameters(std::move(pl)),
        return_type(std::move(r)) {}
  std::string name;
  ParameterList parameters;
  std::string return_type;
};

struct ConstDeclaration : AstNode {
  ConstDeclaration(SourcePosition p, std::string n, std::string t,
                   std::string l)
      : AstNode(p),
        name(std::move(n)),
        type(std::move(t)),
        literal(std::move(l)) {}
  std::string name;
  std::string type;
  std::string literal;
};

struct ModuleDeclaration : AstNode {
  ModuleDeclaration(SourcePosition p, std::string n, std::vector<Declaration> d)
      : AstNode(p), name(std::move(n)), declarations(std::move(d)) {}
  std::string name;
  std::vector<Declaration> declarations;
};

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_AST_H_
