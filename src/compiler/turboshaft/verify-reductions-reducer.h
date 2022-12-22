// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_VERIFY_REDUCTIONS_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_VERIFY_REDUCTIONS_REDUCER_H_

#include "src/compiler/turboshaft/type-inference-reducer.h"
#include "src/compiler/turboshaft/typed-optimizations-reducer.h"
#include "src/compiler/turboshaft/types.h"

namespace v8::internal::compiler::turboshaft {

#if 0
template <class Next>
class VerifyReductionsReducer : public Next {
  // Verification requires input and output to be typed.
  static_assert(next_contains_reducer<Next, TypeInferenceReducer>::value);

 public:
  using Next::Asm;

  template <typename... Args>
  explicit VerifyReductionsReducer(const std::tuple<Args...>& args)
      : Next(args),
        input_types_(Asm().input_graph().operation_types()),
        output_types_(Asm().output_graph().operation_types()) {}

  void Verify(OpIndex input_index, OpIndex output_index) {
    DCHECK(input_index.valid());
    DCHECK(output_index.valid());

    const auto& input_type = input_types_[input_index];
    const auto& output_type = output_types_[output_index];

    if (input_type.IsInvalid()) return;
    DCHECK(!output_type.IsInvalid());

    const bool is_okay = output_type.IsSubtypeOf(input_type);

    if (V8_UNLIKELY(v8_flags.turboshaft_trace_typecheck_reductions)) {
      PrintF(
          "\033[%s %3d:%-40s %-40s\n     %3d:%-40s %-40s\033[0m\n",
          is_okay ? "32mOK  " : "31mFAIL", input_index.id(),
          Asm().input_graph().Get(input_index).ToString().substr(0, 40).c_str(),
          input_type.ToString().substr(0, 40).c_str(), output_index.id(),
          Asm()
              .output_graph()
              .Get(output_index)
              .ToString()
              .substr(0, 40)
              .c_str(),
          output_type.ToString().substr(0, 40).c_str());
    }

    if (V8_UNLIKELY(!is_okay)) {
      FATAL(
          "\033[%s %3d:%-40s %-40s\n     %3d:%-40s %-40s\033[0m\n",
          is_okay ? "32mOK  " : "31mFAIL", input_index.id(),
          Asm().input_graph().Get(input_index).ToString().substr(0, 40).c_str(),
          input_type.ToString().substr(0, 40).c_str(), output_index.id(),
          Asm()
              .output_graph()
              .Get(output_index)
              .ToString()
              .substr(0, 40)
              .c_str(),
          output_type.ToString().substr(0, 40).c_str());
    }
  }

 private:
  const GrowingSidetable<Type>& input_types_;
  const GrowingSidetable<Type>& output_types_;
};
#endif
}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_VERIFY_REDUCTIONS_REDUCER_H_
