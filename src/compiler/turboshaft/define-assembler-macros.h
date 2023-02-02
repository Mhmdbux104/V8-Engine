// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// PRESUBMIT_INTENTIONALLY_MISSING_INCLUDE_GUARD

// This file defines Turboshaft's assembler macros. Include this file before
// your reducers and don't forget to include 'undef-assembler-macros.h'
// afterwards.

#ifdef V8_COMPILER_TURBOSHAFT_ASSEMBLER_MACROS_DEFINED
#error \
    "Assembler macros already defined. Did you forget to #include \"undef-assembler-macros.h\" in a previous file?"
#endif

#define V8_COMPILER_TURBOSHAFT_ASSEMBLER_MACROS_DEFINED 1

#define BIND_IF(constexpr_cond, label) \
  (constexpr_cond && Asm().Bind(label.block()))
#define BIND(label) BIND_IF(true, label)
#define BIND_REACHABLE(label) Asm().BindReachable(label.block())
#define PHI_AT(label, index) (label.template Get<index>(Asm()))

#define GOTO_IF(cond, label, ...)                   \
  {                                                 \
    label.Set(Asm(), std::make_tuple(__VA_ARGS__)); \
    Asm().GotoIf(cond, label.block());              \
  }
#define GOTO_IF_NOT(cond, label, ...)               \
  {                                                 \
    label.Set(Asm(), std::make_tuple(__VA_ARGS__)); \
    Asm().GotoIfNot(cond, label.block());           \
  }
#define GOTO(label, ...)                            \
  {                                                 \
    label.Set(Asm(), std::make_tuple(__VA_ARGS__)); \
    Asm().Goto(label.block());                      \
  }

#define IF_WITH_HINT(cond, hint)                                             \
  for (Block* end_block = Asm().ControlFlowHelper_If(cond, hint); end_block; \
       end_block = (Asm().ControlFlowHelper_GotoEnd(), nullptr))
#define IF(cond) IF_WITH_HINT(cond, BranchHint::kNone)
#define ELSE_IF(cond)                                                      \
  for (Block* end_block = Asm().ControlFlowHelper_ElseIf(cond); end_block; \
       end_block = (Asm().ControlFlowHelper_GotoEnd(), nullptr))
#define ELSE                                                         \
  for (Block* end_block = Asm().ControlFlowHelper_Else(); end_block; \
       end_block = (Asm().ControlFlowHelper_GotoEnd(), nullptr))
#define END_IF Asm().ControlFlowHelper_EndIf();

#define __ Asm().
