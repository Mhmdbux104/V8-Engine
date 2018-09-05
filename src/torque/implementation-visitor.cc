// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <algorithm>

#include "src/torque/csa-generator.h"
#include "src/torque/implementation-visitor.h"
#include "src/torque/parameter-difference.h"
#include "src/torque/type-oracle.h"

namespace v8 {
namespace internal {
namespace torque {

AbstractValue ImplementationVisitor::CopyToTopOfStack(AbstractValue value) {
  if (value.IsConstexpr()) return value;
  DCHECK(value.IsOnStack());
  BottomOffset destination_begin = CurrentStack().AboveTop();
  for (BottomOffset i = value.stack_slot_begin(); i < value.stack_slot_end();
       ++i) {
    Emit(PeekInstruction{CurrentStack().FromTop(i)});
  }
  BottomOffset destination_end = CurrentStack().AboveTop();
  return AbstractValue::OnStack(destination_begin, destination_end,
                                value.type());
}

BottomOffset ImplementationVisitor::TopOfStackRange(
    const std::vector<AbstractValue>& top_of_stack_values) {
  BottomOffset pos = CurrentStack().AboveTop();
  for (const AbstractValue& value : Reverse(top_of_stack_values)) {
    if (!value.IsOnStack()) continue;
    CHECK_EQ(value.stack_slot_end(), pos);
    pos = value.stack_slot_begin();
  }
  return pos;
}

AbstractValue ImplementationVisitor::CombineTopOfStack(
    const std::vector<AbstractValue>& top_of_stack_values, const Type* type) {
  return AbstractValue::OnStack(TopOfStackRange(top_of_stack_values),
                                CurrentStack().AboveTop(), type);
}

AbstractValue ImplementationVisitor::ChangeType(AbstractValue value,
                                                const Type* destination_type) {
  if (value.type() == destination_type) return value;
  if (value.type()->IsSubtypeOf(destination_type)) {
    value.set_type(destination_type);
    return value;
  }
  if (TypeOracle::IsImplicitlyConvertableFrom(destination_type, value.type())) {
    return GenerateCall(RelativeId{kFromConstexprMacroName}, {destination_type},
                        {value});
  }
  std::stringstream s;
  s << "cannot use expression of type " << *value.type()
    << " as a value of type " << *destination_type;
  ReportError(s.str());
}

void ImplementationVisitor::MoveValues(std::vector<AbstractValue>* values,
                                       BottomOffset destination_base) {
  BottomOffset origin_base = TopOfStackRange(*values);
  DCHECK(destination_base.offset <= origin_base.offset);
  DropRange(destination_base, origin_base);
  for (AbstractValue& value : *values) {
    if (value.IsOnStack()) {
      value.MoveTowardsBottom(origin_base.offset - destination_base.offset);
    }
  }
}

void ImplementationVisitor::GotoLabel(
    LocalLabel* label, const std::vector<Expression*> arguments) {
  BottomOffset arguments_offset = CurrentStack().AboveTop();
  if (arguments.size() != label->parameters.size()) {
    const char* action = "goto to label";
    if (label->name == "_return") action = "return";
    ReportError(action, " has incorrect number of parameters (expected ",
                label->parameters.size(), " found ", arguments.size(), ")");
  }
  for (size_t i = 0; i < arguments.size(); ++i) {
    AbstractValue arg = Visit(arguments[i]);
    ChangeType(arg, label->parameters[i]);
  }
  DropRange(label->base_offset, arguments_offset);
  Goto(label->block);
}

void ImplementationVisitor::DoReturn(base::Optional<Expression*> value) {
  LocalLabel* return_label = LookupLocalLabel("_return");
  if (value) {
    GotoLabel(return_label, {*value});
  } else {
    GotoLabel(return_label, {});
  }
}

AbstractValue ImplementationVisitor::Visit(Expression* expr) {
  CurrentSourcePosition::Scope scope(expr->pos);
  switch (expr->kind) {
#define ENUM_ITEM(name)        \
  case AstNode::Kind::k##name: \
    return Visit(name::cast(expr));
    AST_EXPRESSION_NODE_KIND_LIST(ENUM_ITEM)
#undef ENUM_ITEM
    default:
      UNIMPLEMENTED();
  }
}

CanTerminate ImplementationVisitor::Visit(Statement* stmt) {
  CurrentSourcePosition::Scope scope(stmt->pos);
  switch (stmt->kind) {
#define ENUM_ITEM(name)        \
  case AstNode::Kind::k##name: \
    return Visit(name::cast(stmt));
    AST_STATEMENT_NODE_KIND_LIST(ENUM_ITEM)
#undef ENUM_ITEM
    default:
      UNIMPLEMENTED();
  }
  UNREACHABLE();
}

AbstractValue ImplementationVisitor::InlineConstant(ConstDeclaration* decl) {
  HideLocalNamesScope scope(this, decl->name);
  return ChangeType(Visit(decl->expression), decl->type);
}

AbstractValue ImplementationVisitor::InlineMacro(
    TorqueMacroDeclaration* decl, const std::vector<AbstractValue>& arguments,
    const std::vector<LocalLabel*>& labels, BottomOffset return_offset) {
  CurrentSourcePosition::Scope source_position{decl->pos};
  HideLocalNamesScope scope(this, decl->name);
  VariadicLocalNameScope bindings(this);
  DCHECK_EQ(arguments.size(), decl->signature.parameters.size());
  for (size_t i = 0; i < arguments.size(); ++i) {
    bindings.AddBinding(decl->signature.parameters.names[i],
                        LocalVariable{arguments[i], ConstOrMutable::kConst});
  }
  DCHECK_EQ(labels.size(), decl->signature.labels.size());
  for (size_t i = 0; i < arguments.size(); ++i) {
    DCHECK_EQ(labels[i]->parameters, decl->signature.labels[i].types);
    bindings.AddBinding(decl->signature.labels[i].name, *labels[i]);
  }
  const Type* return_type = decl->signature.return_type;

  LocalLabel return_label{"_return", NewBlock(), return_offset, {return_type}};
  LocalNameScope return_binding{this, "_return", return_label};
  CanTerminate body_terminates = Visit(*decl->body);
  if (body_terminates == CanTerminate::kMayTerminate) {
    if (return_type != TypeOracle::GetVoidType()) {
      ReportError(
          "control reaches end of non-void function, expected a return "
          "statement");
    }
    DoReturn();
  } else {
    DCHECK_EQ(body_terminates, CanTerminate::kNeverTerminates);
  }

  bool return_possible = TryBind(return_label.block);
  if (!return_possible && return_type != TypeOracle::GetNeverType()) {
    ReportError("macro ", decl->name,
                " that never returns must have return type never");
  }
  DCHECK(!(return_possible && return_type == TypeOracle::GetNeverType()));
  return AbstractValue::OnStack(return_offset, CurrentStack().AboveTop(),
                                return_type);
}

void ImplementationVisitor::Visit(TorqueBuiltinDeclaration* decl) {
  VariadicLocalNameScope bindings(this);
  const NamedParameterList& parameters = decl->signature.parameters;
  for (size_t i = 0; i < parameters.size(); ++i) {
    BottomOffset begin = CurrentStack().AboveTop();
    if (i == 0) {
      if (parameters.types[i] != TypeOracle::GetContextType()) {
        ReportError(
            "the first parameter of a builtin has to have type Context");
      }
      AddAndPushParameter("context", TypeOracle::GetContextType());
    } else if (decl->javascript_linkage && i == 1) {
      if (parameters.types[i] != TypeOracle::GetJSReceiverType()) {
        ReportError(
            "the second parameter of a javascript builtin has to have type "
            "JSReceiver");
      }
      AddAndPushParameter("receiver", TypeOracle::GetJSReceiverType());
    } else if (decl->javascript_linkage && i > 1) {
      ReportError(
          "except for context and reveiver, javascript builtin arguments have "
          "to be passed by varargs");
    } else {
      std::vector<const Type*> lowered_types = LowerType(parameters.types[i]);
      for (size_t j = 0; j < lowered_types.size(); ++j) {
        std::string name = parameters.names[i];
        if (lowered_types.size() > 1) name += "_" + std::to_string(j + 1);
        AddAndPushParameter(std::move(name), lowered_types[j]);
      }
    }
    BottomOffset end = CurrentStack().AboveTop();
    bindings.AddBinding(
        parameters.names[i],
        LocalVariable{AbstractValue::OnStack(begin, end, parameters.types[i]),
                      ConstOrMutable::kConst});
  }
  if (decl->signature.parameters.has_varargs) {
    if (!decl->javascript_linkage) {
      ReportError("only javascript builtins can have varags");
    }
    bindings.AddBinding(
        decl->signature.parameters.arguments_variable,
        LocalVariable{
            AbstractValue::Constexpr(CSAGenerator::ARGUMENTS_VARIABLE_STRING,
                                     TypeOracle::GetArgumentsType()),
            ConstOrMutable::kConst});
  }
  BottomOffset return_offset = CurrentStack().AboveTop();
  if (!decl->signature.return_type->IsSubtypeOf(TypeOracle::GetObjectType())) {
    ReportError("cannot return ", !decl->signature.return_type,
                ", builtins have to return a subtype of Object");
  }
  LocalLabel return_label{
      "_return", NewBlock(), return_offset, {decl->signature.return_type}};
  bindings.AddBinding("_return", return_label);
  CanTerminate body_terminates = Visit(*decl->body);
  if (body_terminates == CanTerminate::kMayTerminate) {
    ReportError("control reaches end of builtin, expected a return statement");
  }
  bool return_possible = TryBind(return_label.block);
  if (!return_possible &&
      decl->signature.return_type != TypeOracle::GetNeverType()) {
    ReportError("builtin ", decl->name,
                " that never returns must have return type never");
  } else if (return_possible) {
    Emit(ReturnInstruction{});
  }
}

// This is only called when a VarDeclarationStatement is not part of a block.
CanTerminate ImplementationVisitor::Visit(VarDeclarationStatement* stmt) {
  VariadicLocalNameScope scope(this);
  return Visit(stmt, &scope);
}

CanTerminate ImplementationVisitor::Visit(VarDeclarationStatement* stmt,
                                          VariadicLocalNameScope* scope) {
  base::Optional<AbstractValue> initial_value;
  if (stmt->initializer) {
    initial_value = Visit(*stmt->initializer);
    if (stmt->type) initial_value = ChangeType(*initial_value, *stmt->type);
  } else {
    if (stmt->const_qualified) {
      ReportError("const bindings require an initializer");
    }
    if (!stmt->type) {
      ReportError("cannot infer type of declaration without initializer");
    }
    BottomOffset var_begin = CurrentStack().AboveTop();
    size_t slot_count = LowerType(*stmt->type).size();
    for (size_t i = 0; i < slot_count; ++i) {
      Emit(PushUninitializedInstruction{});
    }
    initial_value = AbstractValue::OnStack(var_begin, CurrentStack().AboveTop(),
                                           *stmt->type);
  }
  GenerateVariableDeclaration(
      stmt->name,
      stmt->const_qualified ? ConstOrMutable::kConst : ConstOrMutable::kMutable,
      *initial_value, scope);
  return CanTerminate::kMayTerminate;
}

CanTerminate ImplementationVisitor::Visit(TailCallStatement* stmt) {
  ReportError("tail calls are currently not supported");
}

AbstractValue ImplementationVisitor::Visit(ConditionalExpression* expr) {
  Block* if_true = NewBlock();
  Block* if_true_conversion = NewBlock();
  Block* if_false = NewBlock();
  Block* done = NewBlock();

  AbstractValue condition =
      ChangeType(Visit(expr->condition), TypeOracle::GetBoolType());
  Branch(if_true, if_false);

  Bind(if_true);
  AbstractValue left = Visit(expr->if_true);
  Goto(if_true_conversion);

  Bind(if_false);
  AbstractValue right = Visit(expr->if_false);
  const Type* common_type = GetCommonType(left.type(), right.type());
  right = ChangeType(right, common_type);
  Goto(done);

  Bind(if_true_conversion);
  left = ChangeType(left, common_type);
  Goto(done);

  Bind(done);
  DCHECK_EQ(left, right);
  return left;
}

AbstractValue ImplementationVisitor::Visit(LogicalOrExpression* expr) {
  Block* left_true = NewBlock();
  Block* left_false = NewBlock();
  Block* done = NewBlock();

  AbstractValue left = ChangeType(Visit(expr->left), TypeOracle::GetBoolType());
  Branch(left_true, left_false);

  Bind(left_true);
  AbstractValue result1 = PushBoolConstant(true);
  Goto(done);

  Bind(left_false);
  AbstractValue result2 =
      ChangeType(Visit(expr->right), TypeOracle::GetBoolType());
  Goto(done);

  Bind(done);
  CHECK_EQ(result1, result2);
  return result1;
}

AbstractValue ImplementationVisitor::Visit(LogicalAndExpression* expr) {
  Block* left_true = NewBlock();
  Block* left_false = NewBlock();
  Block* done = NewBlock();

  AbstractValue left = ChangeType(Visit(expr->left), TypeOracle::GetBoolType());
  Branch(left_true, left_false);

  Bind(left_true);
  AbstractValue result1 =
      ChangeType(Visit(expr->right), TypeOracle::GetBoolType());
  Goto(done);

  Bind(left_false);
  AbstractValue result2 = PushBoolConstant(false);
  Goto(done);

  Bind(done);
  CHECK_EQ(result1, result2);
  return result1;
}

AbstractValue ImplementationVisitor::Visit(IncrementDecrementExpression* expr) {
  base::Optional<AbstractValue> result;
  LocationReference location_ref = GetLocationReference(expr->location);
  AbstractValue value = GenerateFetchFromLocation(location_ref, true);
  BottomOffset return_offset = CurrentStack().AboveTop();
  AbstractValue value_copy = CopyToTopOfStack(value);
  AbstractValue one =
      AbstractValue::Constexpr("1", TypeOracle::GetConstexprInt31Type());
  const char* op =
      expr->op == IncrementDecrementOperator::kIncrement ? "+" : "-";
  AbstractValue incremented =
      GenerateCall(RelativeId{op}, {}, {value_copy, one});
  if (!expr->postfix) {
    MoveFromTopOfStack(value, CopyToTopOfStack(incremented));
  }
  GenerateAssignToLocation(location_ref, incremented);
  return value;
}

AbstractValue ImplementationVisitor::Visit(AssignmentExpression* expr) {
  LocationReference location_ref = GetLocationReference(expr->location);
  if (expr->op) {
    BottomOffset return_offset = CurrentStack().AboveTop();
    AbstractValue left = GenerateFetchFromLocation(location_ref, true);
    AbstractValue right = Visit(expr->value);
    AbstractValue value =
        GenerateCall(RelativeId{*expr->op}, {}, {left, right});
    return GenerateAssignToLocation(location_ref, value);
  } else {
    return GenerateAssignToLocation(location_ref, Visit(expr->value));
  }
}

AbstractValue ImplementationVisitor::Visit(NumberLiteralExpression* expr) {
  // TODO(tebbi): Do not silently loose precision; support 64bit int literals.
  double d = std::stod(expr->number.c_str());
  int32_t i = static_cast<int32_t>(d);
  const Type* result_type = TypeOracle::GetConstexprFloat64Type();
  if (i == d) {
    if ((i >> 30) == (i >> 31)) {
      result_type = TypeOracle::GetConstexprInt31Type();
    } else {
      result_type = TypeOracle::GetConstexprInt32Type();
    }
  }
  return AbstractValue::Constexpr(expr->number, result_type);
}

AbstractValue ImplementationVisitor::Visit(StringLiteralExpression* expr) {
  return AbstractValue::Constexpr(
      "\"" + expr->literal.substr(1, expr->literal.size() - 2) + "\"",
      TypeOracle::GetConstexprStringType());
}

AbstractValue ImplementationVisitor::GetBuiltinCode(
    TorqueBuiltinDeclaration* builtin) {
  if (builtin->javascript_linkage) {
    ReportError(
        "cannot create function pointer for builtin with Javscript linkage");
  }
  const Type* type = TypeOracle::GetFunctionPointerType(
      builtin->signature.parameters.types, builtin->signature.return_type);
  Emit(PushCodePointerInstruction{builtin->external_name, type});
  return AbstractValue::OnStack(CurrentStack().AboveTop() - 1,
                                CurrentStack().AboveTop(), type);
}

AbstractValue ImplementationVisitor::Visit(IdentifierExpression* expr) {
  return GenerateFetchFromLocation(GetLocationReference(expr), false);
}

CanTerminate ImplementationVisitor::Visit(GotoStatement* stmt) {
  GotoLabel(LookupLocalLabel(stmt->label), stmt->arguments);
  return CanTerminate::kNeverTerminates;
}

CanTerminate ImplementationVisitor::Visit(IfStatement* stmt) {
  bool has_else = stmt->if_false.has_value();

  AbstractValue condition = Visit(stmt->condition);
  if (stmt->is_constexpr) {
    if (condition.type() != TypeOracle::GetConstexprBoolType()) {
      ReportError("if constexpr expects a condition of tpye constexpr bool");
    }
    DCHECK(condition.IsConstexpr());
    if (condition.constexpr_value() == "true") {
      return Visit(stmt->if_true);
    } else if (condition.constexpr_value() == "false") {
      return has_else ? Visit(*stmt->if_false) : CanTerminate::kMayTerminate;
    } else {
      ReportError("cannot evaluate the following at Torque-time: \"",
                  condition.constexpr_value(), "\"");
    }
  } else {
    condition = ChangeType(condition, TypeOracle::GetBoolType());

    Block* done_block = NewBlock();
    Block* true_block = NewBlock();
    Block* false_block = has_else ? NewBlock() : done_block;
    Branch(true_block, false_block);

    Bind(true_block);
    CanTerminate true_branch_terminates = Visit(stmt->if_true);
    if (true_branch_terminates == CanTerminate::kMayTerminate) Goto(done_block);

    CanTerminate false_branch_terminates = CanTerminate::kMayTerminate;
    if (has_else) {
      Bind(false_block);
      false_branch_terminates = Visit(*stmt->if_false);
      if (false_branch_terminates == CanTerminate::kMayTerminate)
        Goto(done_block);
    }

    CanTerminate terminates = true_branch_terminates | false_branch_terminates;
    if (terminates == CanTerminate::kMayTerminate) {
      Bind(done_block);
    }
    return terminates;
  }
}

CanTerminate ImplementationVisitor::Visit(WhileStatement* stmt) {
  VariadicLocalNameScope scope(this);

  Block* done_block = NewBlock();
  Block* header_block = NewBlock();
  Block* body_block = NewBlock();
  scope.AddBinding(
      "_break",
      LocalLabel{"break_", done_block, CurrentStack().AboveTop(), {}});
  scope.AddBinding(
      "_continue",
      LocalLabel{"continue_", done_block, CurrentStack().AboveTop(), {}});
  Goto(header_block);

  Bind(header_block);

  ChangeType(Visit(stmt->condition), TypeOracle::GetBoolType());
  Branch(body_block, done_block);

  Bind(body_block);
  CanTerminate body_termiantes = Visit(stmt->body);
  if (body_termiantes == CanTerminate::kMayTerminate) {
    Goto(header_block);
  }

  Bind(done_block);
  return CanTerminate::kMayTerminate;
}

CanTerminate ImplementationVisitor::Visit(BlockStatement* block) {
  VariadicLocalNameScope block_scope(this);

  CanTerminate can_terminate = CanTerminate::kMayTerminate;
  for (Statement* s : block->statements) {
    if (can_terminate == CanTerminate::kNeverTerminates) {
      std::stringstream stream;
      stream << "statement after non-returning statement";
      ReportError(stream.str());
    }
    if (auto* declaration = VarDeclarationStatement::DynamicCast(s)) {
      can_terminate = Visit(declaration, &block_scope);
    } else {
      can_terminate = Visit(s);
    }
  }
  return can_terminate;
}

CanTerminate ImplementationVisitor::Visit(DebugStatement* stmt) {
#ifdef DEBUG
  Emit(PrintConstantStringInstruction{ToString{} << "halting because of '"
                                                 << stmt->reason << "' at "
                                                 << stmt->pos});
#endif
  Emit(DebugBreakInstruction{stmt->never_continues});
}

namespace {

std::string FormatAssertSource(const std::string& str) {
  // Replace all whitespace characters with a space character.
  std::string str_no_newlines = str;
  std::replace_if(str_no_newlines.begin(), str_no_newlines.end(),
                  [](unsigned char c) { return isspace(c); }, ' ');

  // str might include indentation, squash multiple space characters into
  std::string result;
  std::unique_copy(str_no_newlines.begin(), str_no_newlines.end(),
                   std::back_inserter(result),
                   [](char a, char b) { return a == ' ' && b == ' '; });
  return result;
}

}  // namespace

CanTerminate ImplementationVisitor::Visit(AssertStatement* stmt) {
  bool do_check = !stmt->debug_only;
#if defined(DEBUG)
  do_check = true;
#endif
  if (do_check) {
    // CSA_ASSERT & co. are not used here on purpose for two reasons. First,
    // Torque allows and handles two types of expressions in the if protocol
    // automagically, ones that return TNode<BoolT> and those that use the
    // BranchIf(..., Label* true, Label* false) idiom. Because the machinery to
    // handle this is embedded in the expression handling and to it's not
    // possible to make the decision to use CSA_ASSERT or CSA_ASSERT_BRANCH
    // isn't trivial up-front. Secondly, on failure, the assert text should be
    // the corresponding Torque code, not the -gen.cc code, which would be the
    // case when using CSA_ASSERT_XXX.
    Block* true_block = NewBlock();
    Block* false_block = NewBlock();
    ChangeType(Visit(stmt->expression), TypeOracle::GetBoolType());
    Branch(true_block, false_block);

    Bind(false_block);
    Print(ToString{} << "assert '" << FormatAssertSource(stmt->source)
                     << "' failed at " << stmt->pos);
    Unreachable();

    Bind(true_block);
  }
  return CanTerminate::kMayTerminate;
}

CanTerminate ImplementationVisitor::Visit(ExpressionStatement* stmt) {
  AbstractValue result = Visit(stmt->expression);
  if (result.type() == TypeOracle::GetNeverType()) {
    return CanTerminate::kNeverTerminates;
  }
  if (result.IsOnStack()) {
    DropRange(result.stack_slot_begin(), result.stack_slot_end());
  }
  return CanTerminate::kMayTerminate;
}

CanTerminate ImplementationVisitor::Visit(ReturnStatement* stmt) {
  std::vector<Expression*> arguments;
  if (stmt->value) arguments.push_back(*stmt->value);
  GotoLabel(LookupLocalLabel("_return"), arguments);
  return CanTerminate::kNeverTerminates;
}

CanTerminate ImplementationVisitor::Visit(ForOfLoopStatement* stmt) {
  VariadicLocalNameScope scope(this);

  Block* header_block = NewBlock();
  Block* body_block = NewBlock();
  Block* increment_block = NewBlock();
  Block* done_block = NewBlock();

  BottomOffset base_offset = CurrentStack().AboveTop();

  AbstractValue iterable = Visit(stmt->iterable);
  AbstractValue begin =
      stmt->begin
          ? Visit(*stmt->begin)
          : AbstractValue::Constexpr("0", TypeOracle::GetConstexprInt31Type());

  AbstractValue end = stmt->end ? Visit(*stmt->end)
                                : GenerateCall(RelativeId{".length"}, {},
                                               {CopyToTopOfStack(iterable)});

  const Type* common_type = GetCommonType(begin.type(), end.type());
  AbstractValue index_var = ChangeType(CopyToTopOfStack(begin), common_type);
  BottomOffset header_level = CurrentStack().AboveTop();
  Goto(header_block);

  scope.AddBinding("_break",
                   LocalLabel{"_break", done_block, header_level, {}});
  scope.AddBinding("_continue",
                   LocalLabel{"_continue", increment_block, header_level, {}});

  Bind(header_block);
  ChangeType(GenerateCall(RelativeId{"<"}, {},
                          {CopyToTopOfStack(index_var), CopyToTopOfStack(end)}),
             TypeOracle::GetBoolType());
  Branch(body_block, done_block);

  Bind(body_block);
  AbstractValue element_result =
      GenerateCall(RelativeId{"[]"}, {},
                   {CopyToTopOfStack(iterable), CopyToTopOfStack(index_var)});

  GenerateVariableDeclaration(stmt->var_declaration->name,
                              ConstOrMutable::kConst, element_result, &scope);
  CanTerminate body_terminates = Visit(stmt->body);
  if (body_terminates == CanTerminate::kMayTerminate) {
    DropTo(header_level);
    Goto(increment_block);
  }

  Bind(increment_block);
  AbstractValue increment_result = GenerateCall(
      RelativeId{"+"}, {},
      {CopyToTopOfStack(index_var),
       AbstractValue::Constexpr("1", TypeOracle::GetConstexprInt31Type())});

  MoveFromTopOfStack(index_var, ChangeType(increment_result, index_var.type()));
  Goto(header_block);

  Bind(done_block);
  DropTo(base_offset);
  return CanTerminate::kMayTerminate;
}

CanTerminate ImplementationVisitor::Visit(TryLabelStatement* stmt) {
  VariadicLocalNameScope scope(this);
  Block* try_done = NewBlock();
  std::vector<LocalLabel*> labels;

  BottomOffset base_offset = CurrentStack().AboveTop();

  for (const LabelBlock& block : stmt->label_blocks) {
    CurrentSourcePosition::Scope source_position(block.pos);
    labels.push_back(scope.AddBinding(
        block.label, LocalLabel{block.label, NewBlock(), base_offset,
                                block.parameters.types}));
  }

  CanTerminate can_terminate = Visit(stmt->try_block);

  // Make sure that each label clause is actually used. It's not just a friendly
  // thing to do, it will cause problems downstream in the compiler if there are
  // bound labels that are never jumped to.
  DCHECK_EQ(labels.size(), stmt->label_blocks.size());
  for (size_t i = 0; i < labels.size(); ++i) {
    CurrentSourcePosition::Scope scope(stmt->label_blocks[i].pos);
    const LabelBlock& label_block = stmt->label_blocks[i];
    const NamedParameterList& parameters = label_block.parameters;

    if (TryBind(labels[i]->block)) {
      std::vector<AbstractValue> parameter_values;
      {
        BottomOffset end = CurrentStack().AboveTop();
        for (const Type* t : Reverse(parameters.types)) {
          if (t->IsConstexpr())
            ReportError("label parameters cannot be constexpr");
          BottomOffset begin{end.offset - LowerType(t).size()};
          parameter_values.push_back(AbstractValue::OnStack(begin, end, t));
          end = begin;
        }
      }
      std::reverse(parameter_values.begin(), parameter_values.end());

      VariadicLocalNameScope scope(this);
      DCHECK_EQ(parameters.size(), parameter_values.size());
      for (size_t j = 0; j < parameters.size(); ++j) {
        scope.AddBinding(
            parameters.names[j],
            LocalVariable{parameter_values[j], ConstOrMutable::kConst});
      }
      CanTerminate block_terminates = Visit(label_block.body);
      if (block_terminates == CanTerminate::kMayTerminate) {
        DropTo(base_offset);
        can_terminate = CanTerminate::kMayTerminate;
        Goto(try_done);
      }
    } else {
      ReportError("label ", label_block.label,
                  " has a handler block but is never referred to in try block");
    }
  }
  if (can_terminate == CanTerminate::kMayTerminate) Bind(try_done);
  return can_terminate;
}

CanTerminate ImplementationVisitor::Visit(BreakStatement* stmt) {
  base::Optional<LocalDeclarable*> break_label = LookupLocalName("_break");
  if (!break_label) ReportError("break used outside of loop");
  GotoLabel(LocalLabel::Cast(*break_label), {});
  return CanTerminate::kNeverTerminates;
}

CanTerminate ImplementationVisitor::Visit(ContinueStatement* stmt) {
  base::Optional<LocalDeclarable*> continue_label =
      LookupLocalName("_continue");
  if (!continue_label) ReportError("continue used outside of loop");
  GotoLabel(LocalLabel::Cast(*continue_label), {});
  return CanTerminate::kNeverTerminates;
}

CanTerminate ImplementationVisitor::Visit(ForLoopStatement* stmt) {
  BottomOffset base_offset = CurrentStack().AboveTop();
  Block* header_block = NewBlock();
  VariadicLocalNameScope scope(this);

  if (stmt->var_declaration) Visit(*stmt->var_declaration, &scope);
  Goto(header_block);

  Block* body_block = NewBlock();
  Block* assignment_block = NewBlock();
  Block* done_block = NewBlock();

  Bind(header_block);
  BottomOffset header_level = CurrentStack().AboveTop();
  scope.AddBinding("_break",
                   LocalLabel{"_break", done_block, header_level, {}});
  scope.AddBinding("_continue",
                   LocalLabel{"_continue", assignment_block, header_level, {}});

  if (stmt->test) {
    ChangeType(Visit(*stmt->test), TypeOracle::GetBoolType());
    Branch(body_block, done_block);
  } else {
    Goto(body_block);
  }

  Bind(body_block);
  CanTerminate body_terminates = Visit(stmt->body);

  if (body_terminates == CanTerminate::kMayTerminate) {
    Goto(assignment_block);
  }

  if (TryBind(assignment_block)) {
    CanTerminate action_terminates = CanTerminate::kMayTerminate;
    if (stmt->action) {
      action_terminates = Visit(*stmt->action);
    }
    if (action_terminates == CanTerminate::kMayTerminate) {
      Goto(header_block);
    }
  }

  if (TryBind(done_block)) {
    DropTo(base_offset);
    return CanTerminate::kMayTerminate;
  }

  return CanTerminate::kNeverTerminates;
}

const Type* ImplementationVisitor::GetCommonType(const Type* left,
                                                 const Type* right) {
  const Type* common_type;
  if (IsAssignableFrom(left, right)) {
    common_type = left;
  } else if (IsAssignableFrom(right, left)) {
    common_type = right;
  } else {
    common_type = TypeOracle::GetUnionType(left, right);
  }
  common_type = common_type->NonConstexprVersion();
  return common_type;
}

AbstractValue ImplementationVisitor::Visit(StructExpression* expr) {
  const StructType* struct_type = StructType::DynamicCast(expr->type);
  if (!struct_type) {
    ReportError("type ", *expr->type,
                " is not a struct but used as a constructor");
  }
  if (struct_type->fields().size() != expr->expressions.size()) {
    ReportError("initializer count mismatch for struct ", *expr->type,
                "    (expected ", struct_type->fields().size(), ", found ",
                expr->expressions.size(), ")");
  }
  std::vector<AbstractValue> expression_results;
  for (size_t i = 0; i < expr->expressions.size(); ++i) {
    const NameAndType& field = struct_type->fields()[i];
    expression_results.push_back(
        ChangeType(Visit(expr->expressions[i]), field.type));
  }
  return CombineTopOfStack(expression_results, struct_type);
}

namespace {

AbstractValue StructFieldAccess(AbstractValue struct_value,
                                const std::string& fieldname) {
  DCHECK(struct_value.IsOnStack());
  DCHECK(struct_value.type()->IsStructType());
  const StructType* type = StructType::cast(struct_value.type());
  BottomOffset begin = struct_value.stack_slot_begin();
  for (const NameAndType& field : type->fields()) {
    size_t fieldsize = LowerType(field.type).size();
    BottomOffset next = begin + fieldsize;
    if (field.name == fieldname) {
      return AbstractValue::OnStack(begin, next, field.type);
    }
    begin = next;
  }
  ReportError("struct ", type, " has no field named ", fieldname);
}

}  // namespace

LocationReference ImplementationVisitor::GetLocationReference(
    LocationExpression* location) {
  switch (location->kind) {
    case AstNode::Kind::kIdentifierExpression:
      return GetLocationReference(static_cast<IdentifierExpression*>(location));
    case AstNode::Kind::kFieldAccessExpression:
      return GetLocationReference(
          static_cast<FieldAccessExpression*>(location));
    case AstNode::Kind::kElementAccessExpression:
      return GetLocationReference(
          static_cast<ElementAccessExpression*>(location));
    default:
      UNREACHABLE();
  }
}

LocationReference ImplementationVisitor::GetLocationReference(
    IdentifierExpression* expr) {
  if (expr->generic_arguments.empty()) {
    // Attempt to load local variable.
    if (base::Optional<LocalDeclarable*> declarable =
            LookupLocalName(expr->name)) {
      LocalVariable* var = LocalVariable::DynamicCast(*declarable);
      if (!var) ReportError(expr->name, " is a label, not a variable");
      return LocationReference::VariableAccess(var->value, var->is_const);
    }
  }
  Declaration* declaration =
      Declarations::GetUnique(RelativeId{expr->name}, expr->generic_arguments);
  if (auto* constant = ConstDeclaration::DynamicCast(declaration)) {
    return LocationReference::VariableAccess(InlineConstant(constant),
                                             ConstOrMutable::kConst);
  } else if (auto* builtin =
                 TorqueBuiltinDeclaration::DynamicCast(declaration)) {
    return LocationReference::VariableAccess(GetBuiltinCode(builtin),
                                             ConstOrMutable::kConst);
  } else if (auto* callable = CallableDeclaration::DynamicCast(declaration)) {
    ReportError(
        "Can only form function pointers to Torque-defined builtins, but "
        "found ",
        *callable, " declared at ", callable->pos);
  }
  UNREACHABLE();
}

LocationReference ImplementationVisitor::GetLocationReference(
    FieldAccessExpression* expr) {
  base::Optional<AbstractValue> object;
  if (LocationExpression* location =
          LocationExpression::DynamicCast(expr->object)) {
    LocationReference reference = GetLocationReference(location);
    if (reference.IsVariableAccess() &&
        reference.variable().type()->IsStructType()) {
      return LocationReference::VariableAccess(
          StructFieldAccess(reference.variable(), expr->field),
          reference.IsConst());
    } else {
      object = GenerateFetchFromLocation(reference, false);
    }
  } else {
    object = Visit(expr->object);
  }
  return LocationReference::FieldAccess(*object, expr->field);
}

AbstractValue ImplementationVisitor::GenerateFetchFromLocation(
    const LocationReference& reference, bool preserve_reference) {
  if (reference.IsVariableAccess()) {
    return CopyToTopOfStack(reference.variable());
  }
  if (reference.IsTemporary()) {
    if (!preserve_reference) return reference.temporary();
    return CopyToTopOfStack(reference.temporary());
  }
  if (reference.IsFieldAccess()) {
    AbstractValue base = reference.base();
    if (preserve_reference) {
      base = CopyToTopOfStack(base);
    }
    return GenerateCall(reference.eval_function(), {}, {base});
  }
  DCHECK(reference.IsArrayAccess());
  AbstractValue base = reference.base();
  AbstractValue offset = reference.offset();
  if (preserve_reference) {
    base = CopyToTopOfStack(base);
    offset = CopyToTopOfStack(offset);
  }
  return GenerateCall(reference.eval_function(), {}, {base, offset});
}

AbstractValue ImplementationVisitor::GenerateAssignToLocation(
    const LocationReference& reference, AbstractValue assignment_value) {
  if (reference.IsVariableAccess()) {
    if (reference.IsConst == ConstOrMutable::kConst) {
      ReportError("assigning to const variable");
    }
    assignment_value =
        ChangeType(assignment_value, reference.variable().type());
    MoveFromTopOfStack(reference.variable(),
                       CopyToTopOfStack(assignment_value));
    return assignment_value;
  }
  if (reference.IsFieldAccess()) {
    return GenerateCall(reference.assign_function(), {},
                        {reference.base(), assignment_value});
  }
  if (reference.IsArrayAccess()) {
    return GenerateCall(
        reference.assign_function(), {},
        {reference.base(), reference.offset(), assignment_value});
  }
  DCHECK(reference.IsTemporary());
  ReportError("cannot assign to expression");
}

AbstractValue ImplementationVisitor::GenerateCall(
    const RelativeId& callable_name,
    const std::vector<const Type*>& generic_arguments,
    std::vector<AbstractValue> arguments,
    const std::vector<LocalLabel*>& labels) {
  std::vector<const Type*> argument_types;
  for (const AbstractValue& arg : arguments) {
    argument_types.push_back(arg.type());
  }
  std::vector<TypedLabel> label_types;
  for (LocalLabel* label : labels) {
    label_types.push_back(TypedLabel{label->name, label->parameters});
  }
  CallableDeclaration* callable = Declarations::SelectCallable(
      callable_name, generic_arguments, argument_types, label_types);

  BottomOffset return_offset = TopOfStackRange(arguments);
  {
    BottomOffset argument_start = CurrentStack().AboveTop();
    for (size_t i = 0; i < arguments.size(); ++i) {
      arguments[i] = ChangeType(CopyToTopOfStack(arguments[i]),
                                callable->signature.parameters.TypeAt(i));
    }

    // Drop slots such that the arguments start at return_offset.
    MoveValues(&arguments, return_offset);
  }

  if (auto* macro = TorqueMacroDeclaration::DynamicCast(callable)) {
    InlineMacro(macro, arguments, labels, return_offset);
  } else if (auto* macro = ExternalMacroDeclaration::DynamicCast(callable)) {
    std::vector<base::Optional<std::string>> constexpr_arguments;
    for (const AbstractValue& value : arguments) {
      if (value.IsConstexpr()) {
        constexpr_arguments.push_back(value.constexpr_value());
      } else {
        constexpr_arguments.insert(constexpr_arguments.end(), value.SlotCount(),
                                   base::nullopt);
      }
    }
    if (!labels.empty() ||
        macro->signature.return_type == TypeOracle::GetNeverType()) {
      base::Optional<Block*> return_continuation;
      if (macro->signature.return_type != TypeOracle::GetNeverType()) {
        return_continuation = NewBlock();
      }
      std::vector<Block*> label_blocks;
      std::vector<std::vector<const Type*>> label_parameters;
      for (LocalLabel* label : labels) {
        label_blocks.push_back(label->block);
        label_parameters.push_back(LowerParameterTypes(label->parameters));
      }
      Emit(CallCsaMacroAndBranchInstruction{macro, constexpr_arguments,
                                            return_continuation, label_blocks,
                                            label_parameters});
      if (return_continuation) Bind(*return_continuation);
    } else {
      Emit(CallCsaMacroInstruction{macro, constexpr_arguments});
    }
  } else if (auto* builtin = BuiltinDeclaration::DynamicCast(callable)) {
    DCHECK(labels.empty());
    Emit(CallBuiltinInstruction{
        builtin, static_cast<size_t>(CurrentStack().AboveTop().offset -
                                     return_offset.offset)});
  } else if (auto* runtime_function =
                 ExternalRuntimeDeclaration::DynamicCast(callable)) {
    DCHECK(labels.empty());
    Emit(CallRuntimeInstruction{
        runtime_function,
        CurrentStack().AboveTop().offset - return_offset.offset});
  }
  return AbstractValue::OnStack(return_offset, CurrentStack().AboveTop(),
                                callable->signature.return_type);
}

void ImplementationVisitor::GenerateVariableDeclaration(
    const std::string& name, ConstOrMutable is_const,
    AbstractValue initial_value, VariadicLocalNameScope* scope) {
  scope->AddBinding(name, LocalVariable{initial_value, is_const});
}

AbstractValue ImplementationVisitor::Visit(CallExpression* expr) {
  RelativeId name{expr->callee->name};
  std::vector<AbstractValue> arguments;
  for (Expression* arg : expr->arguments) {
    arguments.push_back(Visit(arg));
  }
  std::vector<LocalLabel*> labels;
  for (const std::string& label_name : expr->labels) {
    labels.push_back(LookupLocalLabel(label_name));
  }
  return GenerateCall(name, expr->callee->generic_arguments,
                      std::move(arguments), labels);
}

}  // namespace torque
}  // namespace internal
}  // namespace v8
