// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MACRO_ASSEMBLER_INL_H_
#define V8_MACRO_ASSEMBLER_INL_H_

#include "src/macro-assembler.h"

#if V8_TARGET_ARCH_IA32
#include "src/ia32/macro-assembler-ia32-inl.h"
#elif V8_TARGET_ARCH_X64
#include "src/x64/macro-assembler-x64-inl.h"
#elif V8_TARGET_ARCH_ARM64
#include "src/arm64/macro-assembler-arm64-inl.h"
#elif V8_TARGET_ARCH_ARM
#include "src/arm/macro-assembler-arm-inl.h"
#elif V8_TARGET_ARCH_PPC
#include "src/ppc/macro-assembler-ppc-inl.h"
#elif V8_TARGET_ARCH_MIPS
#include "src/mips/macro-assembler-mips-inl.h"
#elif V8_TARGET_ARCH_MIPS64
#include "src/mips64/macro-assembler-mips64-inl.h"
#elif V8_TARGET_ARCH_S390
#include "src/s390/macro-assembler-s390-inl.h"
#elif V8_TARGET_ARCH_X87
#include "src/x87/macro-assembler-x87-inl.h"
#else
#error Unsupported target architecture.
#endif

#endif  // V8_MACRO_ASSEMBLER_INL_H_
