// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TORQUE_AST_H_
#define V8_TORQUE_AST_H_

#include <iostream>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "src/base/optional.h"
#include "src/torque/source-positions.h"
#include "src/torque/types.h"

namespace v8 {
namespace internal {
namespace torque {

class ComposedId {
 public:
  explicit ComposedId(std::vector<std::string> path) : path_(path) {}

  bool operator==(const ComposedId& other) const {
    return path_ == other.path_;
  }
  bool operator!=(const ComposedId& other) const { return !(*this == other); }
  bool operator<(const ComposedId& other) const {
    if (path_.size() != other.path_.size()) {
      return path_.size() < other.path_.size();
    }
    for (size_t i = 0; i < path_.size(); ++i) {
      if (path_[i] != other.path_[i]) {
        return path_[i] < other.path_[i];
      }
    }
    return false;
  }

 protected:
  std::vector<std::string>& path() { return path_; }
  const std::vector<std::string>& path() const { return path_; }

 private:
  std::vector<std::string> path_;
};

class RelativeId : public ComposedId {
 public:
  explicit RelativeId(std::vector<std::string> path) : ComposedId(path) {
    CHECK_LT(0, path.size());
  }
  explicit RelativeId(std::string name) : ComposedId({}) {
    ComposedId::path().push_back(std::move(name));
  }

  const std::vector<std::string>& path() const { return ComposedId::path(); }

  friend std::ostream& operator<<(std::ostream& out, const RelativeId& id) {
    out << id.path()[0];
    for (size_t i = 1; i < id.path().size(); ++i) {
      out << "::" << id.path()[i];
    }
    return out;
  }
};

class QualifiedId : public ComposedId {
 public:
  using ComposedId::ComposedId;

  const std::vector<std::string>& path() const { return ComposedId::path(); }

  friend std::ostream& operator<<(std::ostream& out, const QualifiedId& id) {
    for (size_t i = 0; i < id.path().size(); ++i) {
      out << "::" << id.path()[i];
    }
    return out;
  }

  static QualifiedId Empty() { return QualifiedId{{}}; }

  QualifiedId Extend(const RelativeId& relative) {
    QualifiedId result = *this;
    for (const std::string& s : relative.path()) {
      result.ComposedId::path().push_back(s);
    }
    return result;
  }

  void DropLast() {
    CHECK(!path().empty());
    ComposedId::path().pop_back();
  }
};

#define AST_EXPRESSION_NODE_KIND_LIST(V) \
  V(CallExpression)                      \
  V(StructExpression)                    \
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
  V(AssumeTypeImpossibleExpression)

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
  V(DebugStatement)                     \
  V(AssertStatement)                    \
  V(TailCallStatement)                  \
  V(VarDeclarationStatement)            \
  V(GotoStatement)                      \
  V(TryLabelStatement)

#define AST_DECLARATION_NODE_KIND_LIST(V) \
  V(GenericDeclaration)                   \
  V(ExternConstDeclaration)               \
  V(ConstDeclaration)                     \
  V(TorqueMacroDeclaration)               \
  V(TorqueBuiltinDeclaration)             \
  V(ExternalMacroDeclaration)             \
  V(ExternalBuiltinDeclaration)           \
  V(ExternalRuntimeDeclaration)

#define AST_NODE_KIND_LIST(V)      \
  AST_EXPRESSION_NODE_KIND_LIST(V) \
  AST_STATEMENT_NODE_KIND_LIST(V)  \
  AST_DECLARATION_NODE_KIND_LIST(V)

struct AstNode {
 public:
  enum class Kind {
#define ENUM_ITEM(name) k##name,
    AST_NODE_KIND_LIST(ENUM_ITEM)
#undef ENUM_ITEM
  };

  AstNode(Kind kind, SourcePosition pos) : kind(kind), pos(pos) {}
  virtual ~AstNode() {}
  virtual AstNode* Clone() const = 0;
  virtual AstNode* ApplySubstitution(
      const TypeSubstitution& substitution) const = 0;

  const Kind kind;
  SourcePosition pos;
};

struct AstNodeClassCheck {
  template <class T>
  static bool IsInstanceOf(AstNode* node);
};

// Boilerplate for most derived classes.
#define DEFINE_AST_NODE_LEAF_BOILERPLATE(T)                        \
  static const Kind kKind = Kind::k##T;                            \
  static T* cast(AstNode* node) {                                  \
    if (node->kind != kKind) return nullptr;                       \
    return static_cast<T*>(node);                                  \
  }                                                                \
  static T* DynamicCast(AstNode* node) {                           \
    if (!node) return nullptr;                                     \
    if (!AstNodeClassCheck::IsInstanceOf<T>(node)) return nullptr; \
    return static_cast<T*>(node);                                  \
  }                                                                \
  T* Clone() const override;

// Boilerplate for classes with subclasses.
#define DEFINE_AST_NODE_INNER_BOILERPLATE(T)                                 \
  static T* cast(AstNode* node) {                                            \
    DCHECK(AstNodeClassCheck::IsInstanceOf<T>(node));                        \
    return static_cast<T*>(node);                                            \
  }                                                                          \
  static T* DynamicCast(AstNode* node) {                                     \
    if (!node) return nullptr;                                               \
    if (!AstNodeClassCheck::IsInstanceOf<T>(node)) return nullptr;           \
    return static_cast<T*>(node);                                            \
  }                                                                          \
  virtual T* Clone() const = 0;                                              \
  virtual T* ApplySubstitution(const TypeSubstitution& substitution) const { \
    UNIMPLEMENTED();                                                         \
  }

struct Expression : AstNode {
  Expression(Kind kind, SourcePosition pos) : AstNode(kind, pos) {}
  DEFINE_AST_NODE_INNER_BOILERPLATE(Expression)
};

struct LocationExpression : Expression {
  LocationExpression(Kind kind, SourcePosition pos) : Expression(kind, pos) {}
  DEFINE_AST_NODE_INNER_BOILERPLATE(LocationExpression)
};

struct Declaration : AstNode {
  Declaration(Kind kind, SourcePosition pos, QualifiedId name)
      : AstNode(kind, pos), name(std::move(name)) {}
  DEFINE_AST_NODE_INNER_BOILERPLATE(Declaration)

  virtual std::ostream& Print(std::ostream& out) const { UNIMPLEMENTED(); }

  QualifiedId name;
};

std::ostream& operator<<(std::ostream& out, const Declaration& declaration) {
  return declaration.Print(out);
}

struct Statement : AstNode {
  Statement(Kind kind, SourcePosition pos) : AstNode(kind, pos) {}
  DEFINE_AST_NODE_INNER_BOILERPLATE(Statement)
};

struct GenericSpecialization {
  SourcePosition pos;
  QualifiedId name;
  std::vector<const Type*> generic_arguments;
  Signature signature;
  Statement* body;
};

struct IdentifierExpression : LocationExpression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(IdentifierExpression)
  IdentifierExpression(SourcePosition pos, std::string name,
                       std::vector<const Type*> args = {})
      : LocationExpression(kKind, pos),
        name(std::move(name)),
        generic_arguments(std::move(args)) {}
  std::string name;
  std::vector<const Type*> generic_arguments;

  IdentifierExpression* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    IdentifierExpression* result = Clone();
    for (const Type*& t : result->generic_arguments) {
      t = t->ApplySubstitution(substitution);
    }
    return result;
  }
};

struct CallExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(CallExpression)
  CallExpression(SourcePosition pos, IdentifierExpression* callee,
                 std::vector<Expression*> arguments,
                 std::vector<std::string> labels)
      : Expression(kKind, pos),
        callee(callee),
        arguments(std::move(arguments)),
        labels(labels) {}
  IdentifierExpression* callee;
  std::vector<Expression*> arguments;
  std::vector<std::string> labels;

  CallExpression* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    CallExpression* result = Clone();
    result->callee = callee->ApplySubstitution(substitution);
    for (Expression*& e : result->arguments) {
      e = e->ApplySubstitution(substitution);
    }
    return result;
  }
};

struct StructExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(StructExpression)
  StructExpression(SourcePosition pos, const Type* type,
                   std::vector<Expression*> expressions)
      : Expression(kKind, pos),
        type(type),
        expressions(std::move(expressions)) {}
  const Type* type;
  std::vector<Expression*> expressions;

  StructExpression* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    StructExpression* result = Clone();
    result->type = result->type->ApplySubstitution(substitution);
    for (Expression*& e : result->expressions) {
      e = e->ApplySubstitution(substitution);
    }
    return result;
  }
};

struct LogicalOrExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(LogicalOrExpression)
  LogicalOrExpression(SourcePosition pos, Expression* left, Expression* right)
      : Expression(kKind, pos), left(left), right(right) {}
  Expression* left;
  Expression* right;

  LogicalOrExpression* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    LogicalOrExpression* result = Clone();
    result->left = left->ApplySubstitution(substitution);
    result->right = right->ApplySubstitution(substitution);
    return result;
  }
};

struct LogicalAndExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(LogicalAndExpression)
  LogicalAndExpression(SourcePosition pos, Expression* left, Expression* right)
      : Expression(kKind, pos), left(left), right(right) {}
  Expression* left;
  Expression* right;

  LogicalAndExpression* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    LogicalAndExpression* result = Clone();
    result->left = left->ApplySubstitution(substitution);
    result->right = right->ApplySubstitution(substitution);
    return result;
  }
};

struct ConditionalExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ConditionalExpression)
  ConditionalExpression(SourcePosition pos, Expression* condition,
                        Expression* if_true, Expression* if_false)
      : Expression(kKind, pos),
        condition(condition),
        if_true(if_true),
        if_false(if_false) {}
  Expression* condition;
  Expression* if_true;
  Expression* if_false;

  ConditionalExpression* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    ConditionalExpression* result = Clone();
    result->condition = condition->ApplySubstitution(substitution);
    result->if_true = if_true->ApplySubstitution(substitution);
    result->if_false = if_false->ApplySubstitution(substitution);
    return result;
  }
};

struct StringLiteralExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(StringLiteralExpression)
  StringLiteralExpression(SourcePosition pos, std::string literal)
      : Expression(kKind, pos), literal(std::move(literal)) {}
  std::string literal;

  StringLiteralExpression* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    return Clone();
  }
};

struct NumberLiteralExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(NumberLiteralExpression)
  NumberLiteralExpression(SourcePosition pos, std::string name)
      : Expression(kKind, pos), number(std::move(name)) {}
  std::string number;

  NumberLiteralExpression* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    return Clone();
  }
};

struct ElementAccessExpression : LocationExpression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ElementAccessExpression)
  ElementAccessExpression(SourcePosition pos, Expression* array,
                          Expression* index)
      : LocationExpression(kKind, pos), array(array), index(index) {}
  Expression* array;
  Expression* index;

  ElementAccessExpression* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    ElementAccessExpression* result = Clone();
    result->array = array->ApplySubstitution(substitution);
    result->index = index->ApplySubstitution(substitution);
    return result;
  }
};

struct FieldAccessExpression : LocationExpression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(FieldAccessExpression)
  FieldAccessExpression(SourcePosition pos, Expression* object,
                        std::string field)
      : LocationExpression(kKind, pos),
        object(object),
        field(std::move(field)) {}
  Expression* object;
  std::string field;

  FieldAccessExpression* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    FieldAccessExpression* result = Clone();
    result->object = object->ApplySubstitution(substitution);
    return result;
  }
};

struct AssignmentExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(AssignmentExpression)
  AssignmentExpression(SourcePosition pos, LocationExpression* location,
                       base::Optional<std::string> op, Expression* value)
      : Expression(kKind, pos),
        location(location),
        op(std::move(op)),
        value(value) {}
  LocationExpression* location;
  base::Optional<std::string> op;
  Expression* value;

  AssignmentExpression* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    AssignmentExpression* result = Clone();
    result->location = location->ApplySubstitution(substitution);
    result->value = value->ApplySubstitution(substitution);
    return result;
  }
};

enum class IncrementDecrementOperator { kIncrement, kDecrement };

struct IncrementDecrementExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(IncrementDecrementExpression)
  IncrementDecrementExpression(SourcePosition pos, LocationExpression* location,
                               IncrementDecrementOperator op, bool postfix)
      : Expression(kKind, pos), location(location), op(op), postfix(postfix) {}
  LocationExpression* location;
  IncrementDecrementOperator op;
  bool postfix;

  IncrementDecrementExpression* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    IncrementDecrementExpression* result = Clone();
    result->location = location->ApplySubstitution(substitution);
    return result;
  }
};

// This expression is only used in the desugaring of typeswitch, and it allows
// to bake in the static information that certain types are impossible at a
// certain position in the control flow.
// The result type is the type of {expression} minus the provided type.
struct AssumeTypeImpossibleExpression : Expression {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(AssumeTypeImpossibleExpression)
  AssumeTypeImpossibleExpression(SourcePosition pos, const Type* excluded_type,
                                 Expression* expression)
      : Expression(kKind, pos),
        excluded_type(excluded_type),
        expression(expression) {}
  const Type* excluded_type;
  Expression* expression;

  AssumeTypeImpossibleExpression* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    AssumeTypeImpossibleExpression* result = Clone();
    result->excluded_type = excluded_type->ApplySubstitution(substitution);
    result->expression = expression->ApplySubstitution(substitution);
    return result;
  }
};

struct ExpressionStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ExpressionStatement)
  ExpressionStatement(SourcePosition pos, Expression* expression)
      : Statement(kKind, pos), expression(expression) {}
  Expression* expression;

  ExpressionStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    ExpressionStatement* result = Clone();
    result->expression = expression->ApplySubstitution(substitution);
    return result;
  }
};

struct IfStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(IfStatement)
  IfStatement(SourcePosition pos, bool is_constexpr, Expression* condition,
              Statement* if_true, base::Optional<Statement*> if_false)
      : Statement(kKind, pos),
        condition(condition),
        is_constexpr(is_constexpr),
        if_true(if_true),
        if_false(if_false) {}
  Expression* condition;
  bool is_constexpr;
  Statement* if_true;
  base::Optional<Statement*> if_false;

  IfStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    IfStatement* result = Clone();
    result->condition = condition->ApplySubstitution(substitution);
    result->if_true = if_true->ApplySubstitution(substitution);
    if (if_false)
      result->if_false = (*if_false)->ApplySubstitution(substitution);
    return result;
  }
};

struct WhileStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(WhileStatement)
  WhileStatement(SourcePosition pos, Expression* condition, Statement* body)
      : Statement(kKind, pos), condition(condition), body(body) {}
  Expression* condition;
  Statement* body;

  WhileStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    WhileStatement* result = Clone();
    result->condition = condition->ApplySubstitution(substitution);
    result->body = body->ApplySubstitution(substitution);
    return result;
  }
};

struct ReturnStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ReturnStatement)
  ReturnStatement(SourcePosition pos, base::Optional<Expression*> value)
      : Statement(kKind, pos), value(value) {}
  base::Optional<Expression*> value;

  ReturnStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    ReturnStatement* result = Clone();
    if (result->value)
      result->value = (*result->value)->ApplySubstitution(substitution);
    return result;
  }
};

struct DebugStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(DebugStatement)
  DebugStatement(SourcePosition pos, const std::string& reason,
                 bool never_continues)
      : Statement(kKind, pos),
        reason(reason),
        never_continues(never_continues) {}
  std::string reason;
  bool never_continues;

  DebugStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    return Clone();
  }
};

struct AssertStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(AssertStatement)
  AssertStatement(SourcePosition pos, bool debug_only, Expression* expression,
                  std::string source)
      : Statement(kKind, pos),
        debug_only(debug_only),
        expression(expression),
        source(std::move(source)) {}
  bool debug_only;
  Expression* expression;
  std::string source;

  AssertStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    AssertStatement* result = Clone();
    result->expression = expression->ApplySubstitution(substitution);
    return result;
  }
};

struct TailCallStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(TailCallStatement)
  TailCallStatement(SourcePosition pos, CallExpression* call)
      : Statement(kKind, pos), call(call) {}
  CallExpression* call;

  TailCallStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    TailCallStatement* result = Clone();
    result->call = call->ApplySubstitution(substitution);
    return result;
  }
};

struct VarDeclarationStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(VarDeclarationStatement)
  VarDeclarationStatement(
      SourcePosition pos, bool const_qualified, std::string name,
      base::Optional<const Type*> type,
      base::Optional<Expression*> initializer = base::nullopt)
      : Statement(kKind, pos),
        const_qualified(const_qualified),
        name(std::move(name)),
        type(type),
        initializer(initializer) {}
  bool const_qualified;
  std::string name;
  base::Optional<const Type*> type;
  base::Optional<Expression*> initializer;

  VarDeclarationStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    VarDeclarationStatement* result = Clone();
    if (type) result->type = (*type)->ApplySubstitution(substitution);
    if (initializer)
      result->initializer = (*initializer)->ApplySubstitution(substitution);
    return result;
  }
};

struct BreakStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(BreakStatement)
  explicit BreakStatement(SourcePosition pos) : Statement(kKind, pos) {}

  BreakStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    return Clone();
  }
};

struct ContinueStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ContinueStatement)
  explicit ContinueStatement(SourcePosition pos) : Statement(kKind, pos) {}

  ContinueStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    return Clone();
  }
};

struct GotoStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(GotoStatement)
  GotoStatement(SourcePosition pos, std::string label,
                const std::vector<Expression*>& arguments)
      : Statement(kKind, pos),
        label(std::move(label)),
        arguments(std::move(arguments)) {}
  std::string label;
  std::vector<Expression*> arguments;

  GotoStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    GotoStatement* result = Clone();
    for (Expression*& e : result->arguments) {
      e = e->ApplySubstitution(substitution);
    }
    return result;
  }
};

struct ForLoopStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ForLoopStatement)
  ForLoopStatement(SourcePosition pos, base::Optional<Statement*> declaration,
                   base::Optional<Expression*> test,
                   base::Optional<Statement*> action, Statement* body)
      : Statement(kKind, pos),
        var_declaration(),
        test(std::move(test)),
        action(std::move(action)),
        body(std::move(body)) {
    if (declaration)
      var_declaration = VarDeclarationStatement::cast(*declaration);
  }
  base::Optional<VarDeclarationStatement*> var_declaration;
  base::Optional<Expression*> test;
  base::Optional<Statement*> action;
  Statement* body;

  ForLoopStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    ForLoopStatement* result = Clone();
    if (var_declaration)
      result->var_declaration =
          (*var_declaration)->ApplySubstitution(substitution);
    if (test) result->test = (*test)->ApplySubstitution(substitution);
    if (action) result->action = (*action)->ApplySubstitution(substitution);
    result->body = body->ApplySubstitution(substitution);
    return result;
  }
};

struct RangeExpression {
  base::Optional<Expression*> begin;
  base::Optional<Expression*> end;
};

struct ForOfLoopStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ForOfLoopStatement)
  ForOfLoopStatement(SourcePosition pos, Statement* decl, Expression* iterable,
                     base::Optional<RangeExpression> range, Statement* body)
      : Statement(kKind, pos),
        var_declaration(VarDeclarationStatement::cast(decl)),
        iterable(iterable),
        body(body) {
    if (range) {
      begin = range->begin;
      end = range->end;
    }
  }
  VarDeclarationStatement* var_declaration;
  Expression* iterable;
  base::Optional<Expression*> begin;
  base::Optional<Expression*> end;
  Statement* body;

  ForOfLoopStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    ForOfLoopStatement* result = Clone();
    result->var_declaration = var_declaration->ApplySubstitution(substitution);
    result->iterable = iterable->ApplySubstitution(substitution);
    if (begin) result->begin = (*begin)->ApplySubstitution(substitution);
    if (end) result->end = (*end)->ApplySubstitution(substitution);
    result->body = body->ApplySubstitution(substitution);
    return result;
  }
};

struct LabelBlock {
  LabelBlock(SourcePosition pos, const std::string& label,
             const NamedParameterList& parameters, Statement* body)
      : pos(pos),
        label(std::move(label)),
        parameters(parameters),
        body(std::move(body)) {}
  SourcePosition pos;
  std::string label;
  NamedParameterList parameters;
  Statement* body;

  void ApplySubstitution(const TypeSubstitution& substitution) {
    parameters.ApplySubstitution(substitution);
    body = body->ApplySubstitution(substitution);
  }
};

struct TryLabelStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(TryLabelStatement)
  TryLabelStatement(SourcePosition pos, Statement* try_block,
                    std::vector<LabelBlock> label_blocks)
      : Statement(kKind, pos),
        try_block(try_block),
        label_blocks(std::move(label_blocks)) {}
  Statement* try_block;
  std::vector<LabelBlock> label_blocks;

  TryLabelStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    TryLabelStatement* result = Clone();
    result->try_block = try_block->ApplySubstitution(substitution);
    for (LabelBlock& block : result->label_blocks) {
      block.ApplySubstitution(substitution);
    }
    return result;
  }
};

struct BlockStatement : Statement {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(BlockStatement)
  explicit BlockStatement(SourcePosition pos, bool deferred = false,
                          std::vector<Statement*> statements = {})
      : Statement(kKind, pos),
        deferred(deferred),
        statements(std::move(statements)) {}
  bool deferred;
  std::vector<Statement*> statements;

  BlockStatement* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    BlockStatement* result = Clone();
    for (Statement*& s : result->statements) {
      s = s->ApplySubstitution(substitution);
    }
    return result;
  }
};

struct CallableDeclaration : Declaration {
  CallableDeclaration(AstNode::Kind kind, SourcePosition pos, QualifiedId name,
                      NamedParameterList parameters, const Type* return_type,
                      std::vector<TypedLabel> labels)
      : Declaration(kind, pos, std::move(name)),
        signature(
            Signature{std::move(parameters), return_type, std::move(labels)}) {}
  DEFINE_AST_NODE_INNER_BOILERPLATE(CallableDeclaration)

  std::ostream& Print(std::ostream& out) const override {
    return out << name << signature;
  }

  Signature signature;
};

struct MacroDeclaration : CallableDeclaration {
  DEFINE_AST_NODE_INNER_BOILERPLATE(MacroDeclaration)
  MacroDeclaration(AstNode::Kind kind, SourcePosition pos, QualifiedId name,
                   NamedParameterList parameters, const Type* return_type,
                   std::vector<TypedLabel> labels)
      : CallableDeclaration(kind, pos, std::move(name), std::move(parameters),
                            return_type, std::move(labels)) {}
};

struct ExternalMacroDeclaration : MacroDeclaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ExternalMacroDeclaration)
  ExternalMacroDeclaration(SourcePosition pos, QualifiedId name,
                           std::string external_name,
                           NamedParameterList parameters,
                           const Type* return_type,
                           std::vector<TypedLabel> labels)
      : MacroDeclaration(kKind, pos, std::move(name), std::move(parameters),
                         return_type, std::move(labels)),
        external_name(std::move(external_name)) {}
  std::string external_name;
};

struct TorqueMacroDeclaration : MacroDeclaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(TorqueMacroDeclaration)
  TorqueMacroDeclaration(SourcePosition pos, QualifiedId name,
                         NamedParameterList parameters, const Type* return_type,
                         std::vector<TypedLabel> labels,
                         base::Optional<Statement*> body)
      : MacroDeclaration(kKind, pos, std::move(name), std::move(parameters),
                         return_type, std::move(labels)),
        body(body) {}
  base::Optional<Statement*> body;

  TorqueMacroDeclaration* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    TorqueMacroDeclaration* result = Clone();
    result->signature.ApplySubstitution(substitution);
    if (body) result->body = (*body)->ApplySubstitution(substitution);
    return result;
  }
};

struct BuiltinDeclaration : CallableDeclaration {
  DEFINE_AST_NODE_INNER_BOILERPLATE(BuiltinDeclaration)
  BuiltinDeclaration(AstNode::Kind kind, SourcePosition pos,
                     bool javascript_linkage, QualifiedId name,
                     std::string external_name, NamedParameterList parameters,
                     const Type* return_type)
      : CallableDeclaration(kind, pos, std::move(name), std::move(parameters),
                            return_type, {}),
        javascript_linkage(javascript_linkage),
        external_name(std::move(external_name)) {}
  bool javascript_linkage;
  std::string external_name;
};

struct ExternalBuiltinDeclaration : BuiltinDeclaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ExternalBuiltinDeclaration)
  ExternalBuiltinDeclaration(SourcePosition pos, bool javascript_linkage,
                             QualifiedId name, std::string external_name,
                             NamedParameterList parameters,
                             const Type* return_type)
      : BuiltinDeclaration(kKind, pos, javascript_linkage, std::move(name),
                           std::move(external_name), std::move(parameters),
                           return_type) {}
};

struct TorqueBuiltinDeclaration : BuiltinDeclaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(TorqueBuiltinDeclaration)
  TorqueBuiltinDeclaration(SourcePosition pos, bool javascript_linkage,
                           QualifiedId name, std::string external_name,
                           NamedParameterList parameters,
                           const Type* return_type,
                           base::Optional<Statement*> body)
      : BuiltinDeclaration(kKind, pos, javascript_linkage, std::move(name),
                           std::move(external_name), std::move(parameters),
                           return_type),
        body(body) {}
  base::Optional<Statement*> body;

  TorqueBuiltinDeclaration* ApplySubstitution(
      const TypeSubstitution& substitution) const override {
    TorqueBuiltinDeclaration* result = Clone();
    result->signature.ApplySubstitution(substitution);
    if (body) result->body = (*body)->ApplySubstitution(substitution);
    result->external_name += substitution.string_representation;
    return result;
  }
};

struct ExternalRuntimeDeclaration : CallableDeclaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ExternalRuntimeDeclaration)
  ExternalRuntimeDeclaration(SourcePosition pos, QualifiedId name,
                             std::string external_name,
                             NamedParameterList parameters,
                             const Type* return_type)
      : CallableDeclaration(kKind, pos, std::move(name), std::move(parameters),
                            return_type, {}),
        external_name(std::move(external_name)) {}
  std::string external_name;
};

struct ConstDeclaration : Declaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ConstDeclaration)
  ConstDeclaration(SourcePosition pos, QualifiedId name, const Type* type,
                   Expression* expression)
      : Declaration(kKind, pos, std::move(name)),
        type(type),
        expression(expression) {}
  const Type* type;
  Expression* expression;
};

struct GenericDeclaration : Declaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(GenericDeclaration)
  GenericDeclaration(SourcePosition pos,
                     std::vector<const TypeVariable*> generic_parameters,
                     CallableDeclaration* declaration)
      : Declaration(kKind, pos, declaration->name),
        generic_parameters(std::move(generic_parameters)),
        declaration(declaration) {}

  std::ostream& Print(std::ostream& out) const override;

  std::vector<const TypeVariable*> generic_parameters;
  CallableDeclaration* declaration;
};

struct ExternConstDeclaration : Declaration {
  DEFINE_AST_NODE_LEAF_BOILERPLATE(ExternConstDeclaration)
  ExternConstDeclaration(SourcePosition pos, QualifiedId name, const Type* type,
                         std::string literal)
      : Declaration(kKind, pos, std::move(name)),
        type(type),
        literal(std::move(literal)) {}
  const Type* type;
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
