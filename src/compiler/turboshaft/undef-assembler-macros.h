// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// PRESUBMIT_INTENTIONALLY_MISSING_INCLUDE_GUARD

// This file undefineds Turboshaft's assembler macros. Include this file after
// your reducer and don't forget to include 'define-assembler-macros.h' before.

#ifndef V8_COMPILER_TURBOSHAFT_ASSEMBLER_MACROS_DEFINED
#error \
    "Assembler macros not defined. Did you forget to #include \"define-assembler-macros.h\" in this file?"
#endif

#undef __

#undef BIND
#undef BIND_IF
#undef BIND_REACHABLE
#undef ELSE
#undef END_IF
#undef GOTO
#undef GOTO_IF
#undef GOTO_IF_NOT
#undef IF_WITH_HINT
#undef IF
#undef PHI_AT

#undef V8_COMPILER_TURBOSHAFT_ASSEMBLER_MACROS_DEFINED
