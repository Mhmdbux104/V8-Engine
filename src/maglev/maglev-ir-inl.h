// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_MAGLEV_MAGLEV_IR_INL_H_
#define V8_MAGLEV_MAGLEV_IR_INL_H_

#include "src/maglev/maglev-interpreter-frame-state.h"
#include "src/maglev/maglev-ir.h"

namespace v8 {
namespace internal {
namespace maglev {

template <typename Function>
void EagerDeoptInfo::ForEachInput(Function&& f) const {
  int index = 0;
  EagerDeoptInfo::ForEachInput(unit, &state, input_locations, index, f);
}

// static
template <typename Function>
void EagerDeoptInfo::ForEachInput(const MaglevCompilationUnit& unit,
                                  const CheckpointedInterpreterState* state,
                                  InputLocation* input_locations, int& index,
                                  Function&& f) {
  if (state->parent) {
    ForEachInput(*unit.caller(), state->parent, input_locations, index, f);
  }
  state->register_frame->ForEachValue(
      unit, [&](ValueNode* node, interpreter::Register reg) {
        f(node, reg, &input_locations[index++]);
      });
}

}  // namespace maglev
}  // namespace internal
}  // namespace v8

#endif  // V8_MAGLEV_MAGLEV_IR_INL_H_
