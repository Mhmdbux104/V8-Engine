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

namespace v8 {
namespace internal {
namespace torque {

enum class SourceId : int {};

struct SourcePosition {
  SourceId source;
  int line;
  int column;
};

#define AST_EXPRESSION_NODE_KIND_LIST(V) \
  V(CallExpression)                      \
  V(LogicalOrExpression)                 \
  V(LogicalAndExpression)                \
  V(ConditionalExpression)               \
  V(IdentifierExpression)                \
  V(StringLiteralExpression)             \
  V(NumberLiteralExpression)             \
  V(FieldAccessExpression)               \
  V(ElementAccessExpression)             \
  V(AssignmentExpression)                \
  V(IncrementDecrementExpression)        \
  V(CastExpression)                      \
  V(ConvertExpression)

#define AST_STATEMENT_NODE_KIND_LIST(V) \
  V(BlockStatement)                     \
  V(ExpressionStatement)                \
  V(IfStatement)                        \
  V(WhileStatement)                     \
  V(ForLoopStatement)                   \
  V(ForOfLoopStatement)                 \
  V(BreakStatement)                     \
  V(ContinueStatement)                  \
  V(ReturnStatement)                    \
  V(TailCallStatement)                  \
  V(VarDeclarationStatement)            \
  V(GotoStatement)                      \
  V(TryCatchStatement)

#define AST_DECLARATION_NODE_KIND_LIST(V) \
  V(TypeDeclaration)                      \
  V(MacroDeclaration)                     \
  V(ExternalMacroDeclaration)             \
  V(BuiltinDeclaration)                   \
  V(ExternalBuiltinDeclaration)           \
  V(ExternalRuntimeDeclaration)           \
  V(ConstDeclaration)                     \
  V(DefaultModuleDeclaration)             \
  V(ExplicitModuleDeclaration)

#define AST_NODE_KIND_LIST(V)       \
  AST_EXPRESSION_NODE_KIND_LIST(V)  \
  AST_STATEMENT_NODE_KIND_LIST(V)   \
  AST_DECLARATION_NODE_KIND_LIST(V) \
  V(CatchBlock)                     \
  V(LabelBlock)

struct AstNode {
 public:
  virtual ~AstNode() {}
  enum class Kind {
#define ENUM_ITEM(name) k##name,
    AST_NODE_KIND_LIST(ENUM_ITEM)
#undef ENUM_ITEM
  };

  AstNode(Kind k, SourcePosition p) : kind(k), pos(p) {}

  const Kind kind;
  SourcePosition pos;
};

struct AstNodeClassCheck {
  template <class T>
  static bool IsInstanceOf(AstNode* node);
};

// Boilerplate for most derived classes.
#define DEFINE_AST_NODE_LEAF_BOILERPLATE(T)  \
  static const Kind kKind = Kind::k##T;      \
  static T* cast(AstNode* node) {            \
    if (node->kind != kKind) return nullptr; \
    return static_cast<T*>(node);            \
  }

// Boilerplate for classes with subclasses.
#define DEFINE_AST_NODE_INNER_BOILERPLATE(T)          \
  template <class F>                                  \
  static T* cast(F* node) {                           \
    DCHECK(AstNodeClassCheck::IsInstanceOf<T>(node)); \
    return static_cast<T*>(node);                     \
  }

struct Expression : AstNode {
  Expression(Kind k, SourcePosition p) : AstNode(k, p) {}
  DEFINE_AST_NODE_INNER_BOILERPLATE(Expression)
};

struct LocationExpression : Expression {
  LocationExpression(Kind k, SourcePosition p) : Expression(k, p) {}
  DEFINE_AST_NODE_INNER_BOILERPLATE(LocationExpression)
};

struct Declaration : AstNode {
  Declaration(Kind k, SourcePosition p) : AstNode(k, p) {}
  DEFINE_AST_NODE_INNER_BOILERPLATE(Declaration)
};

struct Statement : AstNode {
  Statement(Kind k, SourcePosition p) : AstNode(k, p) {}
  DEFINE_AST_NODE_INNER_BOILERPLATE(Statement)
};

class Module;

struct ModuleDeclaration : Declaration {
  ModuleDeclaration(AstNode::Kind kind, SourcePosition p)
      : Declaration(kind, p), module(nullptr) {}
  virtual bool IsDefault() const = 0;
  //  virtual std::string GetName() const = 0;
  void SetModule(Module* m) { module = m; }
  Module* GetModule() const { return module; }
  Module* module;
  std::vector<std::unique_ptr<Declaration>> declarations;
};

struct DefaultModuleDeclaration : ModuleDeclaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(DefaultModuleDeclaration)
  explicit DefaultModuleDeclaration(SourcePosition p)
      : ModuleDeclaration(kKind, p) {}
  bool IsDefault() const override { return true; }
};

struct ExplicitModuleDeclaration : ModuleDeclaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ExplicitModuleDeclaration)
  ExplicitModuleDeclaration(SourcePosition p, std::string n)
      : ModuleDeclaration(kKind, p), name(std::move(n)) {}
  bool IsDefault() const override { return false; }
  std::string name;
};

class Ast {
 public:
  Ast() : default_module_{SourcePosition()} {}

  std::vector<std::unique_ptr<Declaration>>& declarations() {
    return default_module_.declarations;
  }
  const std::vector<std::unique_ptr<Declaration>>& declarations() const {
    return default_module_.declarations;
  }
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
  DefaultModuleDeclaration* GetDefaultModule() { return &default_module_; }

 private:
  DefaultModuleDeclaration default_module_;
  std::vector<std::string> sources_;
};

struct CallExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(CallExpression)
  CallExpression(SourcePosition p, std::string c, bool o,
                 std::vector<std::string> l)
      : Expression(kKind, p), callee(std::move(c)), is_operator(o), labels(l) {}
  std::string callee;
  bool is_operator;
  std::vector<std::unique_ptr<Expression>> arguments;
  std::vector<std::string> labels;
};

struct LogicalOrExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(LogicalOrExpression)
  LogicalOrExpression(SourcePosition p, Expression* l, Expression* r)
      : Expression(kKind, p), left(l), right(r) {}
  std::unique_ptr<Expression> left;
  std::unique_ptr<Expression> right;
};

struct LogicalAndExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(LogicalAndExpression)
  LogicalAndExpression(SourcePosition p, Expression* l, Expression* r)
      : Expression(kKind, p), left(l), right(r) {}
  std::unique_ptr<Expression> left;
  std::unique_ptr<Expression> right;
};

struct ConditionalExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ConditionalExpression)
  ConditionalExpression(SourcePosition p, Expression* c, Expression* t,
                        Expression* f)
      : Expression(kKind, p), condition(c), if_true(t), if_false(f) {}
  std::unique_ptr<Expression> condition;
  std::unique_ptr<Expression> if_true;
  std::unique_ptr<Expression> if_false;
};

struct IdentifierExpression : LocationExpression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(IdentifierExpression)
  IdentifierExpression(SourcePosition p, std::string n)
      : LocationExpression(kKind, p), name(std::move(n)) {}
  std::string name;
};

struct StringLiteralExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(StringLiteralExpression)
  StringLiteralExpression(SourcePosition p, std::string l)
      : Expression(kKind, p), literal(std::move(l)) {}
  std::string literal;
};

struct NumberLiteralExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(NumberLiteralExpression)
  NumberLiteralExpression(SourcePosition p, std::string n)
      : Expression(kKind, p), number(std::move(n)) {}
  std::string number;
};

struct CastExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(CastExpression)
  CastExpression(SourcePosition p, std::string t, std::string o, Expression* v)
      : Expression(kKind, p), type(std::move(t)), otherwise(o), value(v) {}
  std::string type;
  std::string otherwise;
  std::unique_ptr<Expression> value;
};

struct ConvertExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ConvertExpression)
  ConvertExpression(SourcePosition p, std::string t, Expression* v)
      : Expression(kKind, p), type(std::move(t)), value(v) {}
  std::string type;
  std::unique_ptr<Expression> value;
};

struct ElementAccessExpression : LocationExpression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ElementAccessExpression)
  ElementAccessExpression(SourcePosition p, Expression* a, Expression* i)
      : LocationExpression(kKind, p), array(a), index(i) {}
  std::unique_ptr<Expression> array;
  std::unique_ptr<Expression> index;
};

struct FieldAccessExpression : LocationExpression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(FieldAccessExpression)
  FieldAccessExpression(SourcePosition p, Expression* o, std::string f)
      : LocationExpression(kKind, p), object(o), field(std::move(f)) {}
  std::unique_ptr<Expression> object;
  std::string field;
};

struct AssignmentExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(AssignmentExpression)
  AssignmentExpression(SourcePosition p, LocationExpression* l,
                       base::Optional<std::string> o, Expression* v)
      : Expression(kKind, p), location(l), op(std::move(o)), value(v) {}
  std::unique_ptr<LocationExpression> location;
  base::Optional<std::string> op;
  std::unique_ptr<Expression> value;
};

enum class IncrementDecrementOperator { kIncrement, kDecrement };

struct IncrementDecrementExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(IncrementDecrementExpression)
  IncrementDecrementExpression(SourcePosition p, LocationExpression* l,
                               IncrementDecrementOperator o, bool pf)
      : Expression(kKind, p), location(l), op(o), postfix(pf) {}
  std::unique_ptr<LocationExpression> location;
  IncrementDecrementOperator op;
  bool postfix;
};

struct ExpressionStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ExpressionStatement)
  ExpressionStatement(SourcePosition p, Expression* e)
      : Statement(kKind, p), expression(e) {}
  std::unique_ptr<Expression> expression;
};

struct IfStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(IfStatement)
  IfStatement(SourcePosition p, Expression* c, Statement* t,
              base::Optional<Statement*> f)
      : Statement(kKind, p), condition(c), if_true(t) {
    if (f) if_false = std::unique_ptr<Statement>(*f);
  }
  std::unique_ptr<Expression> condition;
  std::unique_ptr<Statement> if_true;
  base::Optional<std::unique_ptr<Statement>> if_false;
};

struct WhileStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(WhileStatement)
  WhileStatement(SourcePosition p, Expression* c, Statement* b)
      : Statement(kKind, p), condition(c), body(b) {}
  std::unique_ptr<Expression> condition;
  std::unique_ptr<Statement> body;
};

struct ReturnStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ReturnStatement)
  ReturnStatement(SourcePosition p, base::Optional<Expression*> v)
      : Statement(kKind, p) {
    if (v) value = std::unique_ptr<Expression>(*v);
  }
  base::Optional<std::unique_ptr<Expression>> value;
};

struct TailCallStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(TailCallStatement)
  TailCallStatement(SourcePosition p, CallExpression* c)
      : Statement(kKind, p), call(c) {}
  std::unique_ptr<CallExpression> call;
};

struct VarDeclarationStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(VarDeclarationStatement)
  VarDeclarationStatement(SourcePosition p, std::string n, std::string t,
                          base::Optional<Expression*> i)
      : Statement(kKind, p), name(std::move(n)), type(std::move(t)) {
    if (i) initializer = std::unique_ptr<Expression>(*i);
  }
  std::string name;
  std::string type;
  base::Optional<std::unique_ptr<Expression>> initializer;
};

struct BreakStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(BreakStatement)
  explicit BreakStatement(SourcePosition p) : Statement(kKind, p) {}
};

struct ContinueStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ContinueStatement)
  explicit ContinueStatement(SourcePosition p) : Statement(kKind, p) {}
};

struct GotoStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(GotoStatement)
  GotoStatement(SourcePosition p, std::string l)
      : Statement(kKind, p), label(std::move(l)) {}
  std::string label;
  std::vector<std::unique_ptr<Expression>> arguments;
};

struct ForLoopStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ForLoopStatement)
  ForLoopStatement(SourcePosition p, base::Optional<VarDeclarationStatement*> d,
                   Expression* t, Expression* a, Statement* b)
      : Statement(kKind, p), test(std::move(t)), action(std::move(a)), body(b) {
    if (d) var_declaration = std::unique_ptr<VarDeclarationStatement>(*d);
  }
  base::Optional<std::unique_ptr<VarDeclarationStatement>> var_declaration;
  std::unique_ptr<Expression> test;
  std::unique_ptr<Expression> action;
  std::unique_ptr<Statement> body;
};

struct ForOfLoopStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ForOfLoopStatement)
  ForOfLoopStatement(SourcePosition p, VarDeclarationStatement* d,
                     Expression* i, base::Optional<Expression*> bg,
                     base::Optional<Expression*> e, Statement* bd)
      : Statement(kKind, p),
        var_declaration(d),
        iterable(std::move(i)),
        body(std::move(bd)) {
    if (bg) begin = std::unique_ptr<Expression>(*bg);
    if (e) end = std::unique_ptr<Expression>(*e);
  }
  std::unique_ptr<VarDeclarationStatement> var_declaration;
  std::unique_ptr<Expression> iterable;
  base::Optional<std::unique_ptr<Expression>> begin;
  base::Optional<std::unique_ptr<Expression>> end;
  std::unique_ptr<Statement> body;
};

struct CatchBlock : AstNode {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(CatchBlock)
  CatchBlock(SourcePosition p, const std::string& c, Statement* b)
      : AstNode(kKind, p), caught(std::move(c)), body(std::move(b)) {}
  std::string caught;
  std::unique_ptr<Statement> body;
};

struct ParameterList {
  std::vector<std::string> names;
  std::vector<std::string> types;
  bool has_varargs;
  std::string arguments_variable;
};

struct LabelBlock : AstNode {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(LabelBlock)
  LabelBlock(SourcePosition p, const std::string& l,
             const ParameterList& p_list, Statement* b)
      : AstNode(kKind, p),
        label(std::move(l)),
        parameters(p_list),
        body(std::move(b)) {}
  std::string label;
  ParameterList parameters;
  std::unique_ptr<Statement> body;
};

struct TryCatchStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(TryCatchStatement)
  TryCatchStatement(SourcePosition p, Statement* t)
      : Statement(kKind, p), try_block(std::move(t)) {}
  std::unique_ptr<Statement> try_block;
  std::vector<std::unique_ptr<CatchBlock>> catch_blocks;
  std::vector<std::unique_ptr<LabelBlock>> label_blocks;
};

struct BlockStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(BlockStatement)
  BlockStatement(SourcePosition p, bool d) : Statement(kKind, p), deferred() {}
  bool deferred;
  std::vector<std::unique_ptr<Statement>> statements;
};

struct TypeDeclaration : Declaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(TypeDeclaration)
  TypeDeclaration(SourcePosition p, std::string n,
                  base::Optional<std::string> e, base::Optional<std::string> g)
      : Declaration(kKind, p),
        name(std::move(n)),
        extends(std::move(e)),
        generates(std::move(g)) {}
  std::string name;
  base::Optional<std::string> extends;
  base::Optional<std::string> generates;
};

struct LabelAndTypes {
  std::string name;
  std::vector<std::string> types;
};

typedef std::vector<LabelAndTypes> LabelAndTypesVector;

struct MacroDeclaration : Declaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(MacroDeclaration)
  MacroDeclaration(SourcePosition p, std::string n, ParameterList pl,
                   std::string r, const LabelAndTypesVector& l, Statement* b)
      : Declaration(kKind, p),
        name(std::move(n)),
        parameters(std::move(pl)),
        return_type(std::move(r)),
        labels(std::move(l)),
        body(b) {}
  std::string name;
  ParameterList parameters;
  std::string return_type;
  LabelAndTypesVector labels;
  std::unique_ptr<Statement> body;
};

struct ExternalMacroDeclaration : Declaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ExternalMacroDeclaration)
  ExternalMacroDeclaration(SourcePosition p, std::string n, bool i,
                           base::Optional<std::string> o, ParameterList pl,
                           std::string r, const LabelAndTypesVector& l)
      : Declaration(kKind, p),
        name(std::move(n)),
        implicit(i),
        op(std::move(o)),
        parameters(std::move(pl)),
        return_type(std::move(r)),
        labels(std::move(l)) {}
  std::string name;
  bool implicit;
  base::Optional<std::string> op;
  ParameterList parameters;
  std::string return_type;
  LabelAndTypesVector labels;
};

struct BuiltinDeclaration : Declaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(BuiltinDeclaration)
  BuiltinDeclaration(SourcePosition p, bool j, std::string n, ParameterList pl,
                     std::string r, Statement* b)
      : Declaration(kKind, p),
        javascript_linkage(j),
        name(std::move(n)),
        parameters(std::move(pl)),
        return_type(std::move(r)),
        body(b) {}
  bool javascript_linkage;
  std::string name;
  ParameterList parameters;
  std::string return_type;
  std::unique_ptr<Statement> body;
};

struct ExternalBuiltinDeclaration : Declaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ExternalBuiltinDeclaration)
  ExternalBuiltinDeclaration(SourcePosition p, bool j, std::string n,
                             ParameterList pl, std::string r)
      : Declaration(kKind, p),
        javascript_linkage(j),
        name(std::move(n)),
        parameters(std::move(pl)),
        return_type(std::move(r)) {}
  bool javascript_linkage;
  std::string name;
  ParameterList parameters;
  std::string return_type;
};

struct ExternalRuntimeDeclaration : Declaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ExternalRuntimeDeclaration)
  ExternalRuntimeDeclaration(SourcePosition p, std::string n, ParameterList pl,
                             std::string r)
      : Declaration(kKind, p),
        name(std::move(n)),
        parameters(std::move(pl)),
        return_type(std::move(r)) {}
  std::string name;
  ParameterList parameters;
  std::string return_type;
};

struct ConstDeclaration : Declaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ConstDeclaration)
  ConstDeclaration(SourcePosition p, std::string n, std::string t,
                   std::string l)
      : Declaration(kKind, p),
        name(std::move(n)),
        type(std::move(t)),
        literal(std::move(l)) {}
  std::string name;
  std::string type;
  std::string literal;
};

#define ENUM_ITEM(name)                     \
  case AstNode::Kind::k##name:              \
    return std::is_base_of<T, name>::value; \
    break;

template <class T>
bool AstNodeClassCheck::IsInstanceOf(AstNode* node) {
  switch (node->kind) {
    AST_NODE_KIND_LIST(ENUM_ITEM)
    default:
      UNIMPLEMENTED();
  }
  return true;
}

#undef ENUM_ITEM

}  // namespace torque
}  // namespace internal
}  // namespace v8

#endif  // V8_TORQUE_AST_H_
