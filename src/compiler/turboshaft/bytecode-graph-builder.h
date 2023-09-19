// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_BYTECODE_GRAPH_BUILDER_H_
#define V8_COMPILER_TURBOSHAFT_BYTECODE_GRAPH_BUILDER_H_

#include "src/compiler/bytecode-graph-builder.h"
#include "src/compiler/compiler-source-position-table.h"
#include "src/compiler/js-heap-broker.h"
#include "src/compiler/js-operator.h"
#include "src/zone/zone.h"

namespace v8::internal::compiler::turboshaft {

// Note: {invocation_frequency} is taken by reference to work around a GCC bug
// on AIX (v8:8193).
void BuildTurboshaftGraphFromBytecode(
    JSHeapBroker* broker, Zone* local_zone, Linkage* linkage,
    SharedFunctionInfoRef shared_info, FeedbackCellRef feedback_cell,
    BytecodeOffset osr_offset, CallFrequency const& invocation_frequency,
    SourcePositionTable* source_positions, int inlining_id, CodeKind code_kind,
    BytecodeGraphBuilderFlags flags, TickCounter* tick_counter);

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_BYTECODE_GRAPH_BUILDER_H_
