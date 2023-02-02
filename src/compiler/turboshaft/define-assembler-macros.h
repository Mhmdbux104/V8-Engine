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
  for (bool b = constexpr_cond; b && __ Bind(label.block()); b = false)
#define BIND(label) BIND_IF(true, label)
#define BIND_REACHABLE(label) __ BindReachable(label.block())

#define GOTO_IF(cond, label, ...)                   \
  {                                                 \
    Block* fallthrough = Asm().NewBlock();          \
    label.Set(Asm(), std::make_tuple(__VA_ARGS__)); \
    Asm().Branch(cond, label.block(), fallthrough); \
    if (!Asm().Bind(fallthrough)) break;            \
  }
#define GOTO_IF_NOT(cond, label, ...)               \
  {                                                 \
    Block* fallthrough = Asm().NewBlock();          \
    label.Set(Asm(), std::make_tuple(__VA_ARGS__)); \
    Asm().Branch(cond, fallthrough, label.block()); \
    if (!Asm().Bind(fallthrough)) break;            \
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
#define END_IF Asm().ControlFlowHelper_EndIf();
#define ELSE                                                         \
  for (Block* end_block = Asm().ControlFlowHelper_Else(); end_block; \
       end_block = (Asm().ControlFlowHelper_GotoEnd(), nullptr))

#define __ Asm().
