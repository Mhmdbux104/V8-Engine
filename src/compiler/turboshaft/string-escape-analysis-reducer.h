// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_STRING_ESCAPE_ANALYSIS_REDUCER_H_
#define V8_COMPILER_TURBOSHAFT_STRING_ESCAPE_ANALYSIS_REDUCER_H_

#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/graph.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/sidetable.h"
#include "src/compiler/turboshaft/snapshot-table.h"
#include "src/zone/zone-containers.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

class StringEscapeAnalyzer {
 public:
  StringEscapeAnalyzer(const Graph& graph, Zone* phase_zone)
      : graph_(graph),
        zone_(phase_zone),
        escaping_operations_(graph.op_id_count(), false, zone_, &graph),
        non_escaping_string_concats_(zone_) {}
  void Run();

  bool IsEscaping(OpIndex idx) const { return escaping_operations_[idx]; }

 private:
  const Graph& graph_;
  Zone* zone_;

  void ProcessBlock(const Block& block);
  void MarkAllInputsAsEscaping(const Operation& op);
  void RecursivelyMarkAllStringConcatInputsAsEscaping(
      const StringConcatOp* concat);
  void ReprocessStringConcats();

  FixedOpIndexSidetable<bool> escaping_operations_;
  ZoneAbslFlatHashSet<V<String>> non_escaping_string_concats_;
};

template <class Next>
class StringEscapeAnalysisReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(StringEscapeAnalysis)

  struct EscapedStringPart {
    enum class Kind : uint8_t { kNotEscaped, kEscaped };
    union {
      V<String> og_index;
      V<String> ig_index;
    } data;

    Kind kind;

    static EscapedStringPart Escaped(V<String> ig_index) {
      return EscapedStringPart(Kind::kEscaped, ig_index);
    }
    static EscapedStringPart NotEscaped(V<String> og_index) {
      return EscapedStringPart(Kind::kNotEscaped, og_index);
    }

    bool is_escaped() const { return kind == Kind::kEscaped; }

    V<String> og_index() const {
      DCHECK_EQ(kind, Kind::kNotEscaped);
      return data.og_index;
    }
    V<String> ig_index() const {
      DCHECK_EQ(kind, Kind::kEscaped);
      return data.ig_index;
    }

   private:
    EscapedStringPart(Kind kind, V<String> index) : data(index), kind(kind) {}
  };

  void Analyze() {
    if (v8_flags.turboshaft_string_concat_escape_analysis) {
      analyzer_.Run();
    }
    Next::Analyze();
  }

  OpIndex REDUCE_INPUT_GRAPH(StringConcat)(V<String> ig_index,
                                           const StringConcatOp& op) {
    LABEL_BLOCK(no_change) {
      return Next::ReduceInputGraphStringConcat(ig_index, op);
    }
    if (!v8_flags.turboshaft_string_concat_escape_analysis) goto no_change;
    if (analyzer_.IsEscaping(ig_index)) goto no_change;

    EscapedStringPart left = GetEscapedStringInput(op.left());
    EscapedStringPart right = GetEscapedStringInput(op.right());
    escaped_strings_.insert({ig_index, std::pair{left, right}});
    return OpIndex::Invalid();
  }

  OpIndex REDUCE_INPUT_GRAPH(FrameState)(V<FrameState> ig_index,
                                         const FrameStateOp& frame_state) {
    LABEL_BLOCK(no_change) {
      return Next::ReduceInputGraphFrameState(ig_index, frame_state);
    }
    if (!v8_flags.turboshaft_string_concat_escape_analysis) goto no_change;

    bool has_escaped_concat_input = false;
    for (OpIndex input : frame_state.inputs()) {
      if (escaped_strings_.contains(input)) {
        has_escaped_concat_input = true;
        break;
      }
    }
    if (!has_escaped_concat_input) goto no_change;

    return BuildFrameState(frame_state);
  }

  V<Word32> REDUCE_INPUT_GRAPH(StringLength)(V<Word32> ig_index,
                                             const StringLengthOp& op) {
    LABEL_BLOCK(no_change) {
      return Next::ReduceInputGraphStringLength(ig_index, op);
    }
    if (!v8_flags.turboshaft_string_concat_escape_analysis) goto no_change;

    V<String> input_index = op.string();
    if (const StringConcatOp* input = __ input_graph()
                                          .Get(input_index)
                                          .template TryCast<StringConcatOp>();
        input && !analyzer_.IsEscaping(input_index)) {
      return __ UntagSmi(__ MapToNewGraph(input->length()));
    } else {
      goto no_change;
    }
  }

  V<FrameState> BuildFrameState(const FrameStateOp& input_frame_state) {
    DCHECK(v8_flags.turboshaft_string_concat_escape_analysis);

    const FrameStateInfo& info = input_frame_state.data->frame_state_info;

    FrameStateData::Builder builder;
    auto it =
        input_frame_state.data->iterator(input_frame_state.state_values());

    if (input_frame_state.inlined) {
      builder.AddParentFrameState(
          __ MapToNewGraph(input_frame_state.parent_frame_state()));
    }

    // Closure
    BuildFrameStateInput(&builder, &it);

    // Parameters
    for (int i = 0; i < info.parameter_count(); i++) {
      BuildFrameStateInput(&builder, &it);
    }

    // Context
    BuildFrameStateInput(&builder, &it);

    // Registers/locals
    for (int i = 0; i < info.local_count(); i++) {
      BuildFrameStateInput(&builder, &it);
    }

    // Accumulator
    for (int i = 0; i < info.stack_count(); i++) {
      BuildFrameStateInput(&builder, &it);
    }

    return __ FrameState(builder.Inputs(), builder.inlined(),
                         builder.AllocateFrameStateData(info, __ graph_zone()));
  }

  void BuildFrameStateInput(FrameStateData::Builder* builder,
                            FrameStateData::Iterator* it) {
    switch (it->current_instr()) {
      using Instr = FrameStateData::Instr;
      case Instr::kInput: {
        MachineType type;
        OpIndex input;
        it->ConsumeInput(&type, &input);
        if (escaped_strings_.contains(input)) {
          DCHECK(type.IsTagged());
          BuildEscapedStringInput(builder, GetEscapedStringInput(input));
        } else {
          builder->AddInput(type, __ MapToNewGraph(input));
        }
        break;
      }
      case Instr::kDematerializedObject: {
        uint32_t obj_id;
        uint32_t field_count;
        it->ConsumeDematerializedObject(&obj_id, &field_count);
        builder->AddDematerializedObject(obj_id, field_count);
        for (uint32_t i = 0; i < field_count; ++i) {
          BuildFrameStateInput(builder, it);
        }
        break;
      }
      case Instr::kDematerializedObjectReference: {
        uint32_t obj_id;
        it->ConsumeDematerializedObjectReference(&obj_id);
        builder->AddDematerializedObjectReference(obj_id);
        break;
      }
      case Instr::kArgumentsElements: {
        CreateArgumentsType type;
        it->ConsumeArgumentsElements(&type);
        builder->AddArgumentsElements(type);
        break;
      }
      case Instr::kArgumentsLength:
        it->ConsumeArgumentsLength();
        builder->AddArgumentsLength();
        break;
      case Instr::kRestLength:
        it->ConsumeRestLength();
        builder->AddRestLength();
        break;
      case Instr::kUnusedRegister:
        it->ConsumeUnusedRegister();
        builder->AddUnusedRegister();
        break;
      case FrameStateData::Instr::kDematerializedStringConcat:
        // StringConcat should not have been escaped before this point.
        UNREACHABLE();
    }
  }

  void BuildEscapedStringInput(FrameStateData::Builder* builder,
                               EscapedStringPart escaped) {
    if (escaped.is_escaped()) {
      // TODO(dmercadier): de-duplicate repeated StringConcat inputs. This is
      // just an optimization to avoid allocating identical strings, but has no
      // impact on correcntess (unlike for escaped objects, where deduplication
      // is important for correctness).
      builder->AddDematerializedStringConcat();
      std::pair<EscapedStringPart, EscapedStringPart> inputs =
          escaped_strings_.at(escaped.ig_index());
      BuildEscapedStringInput(builder, inputs.first);
      BuildEscapedStringInput(builder, inputs.second);
    } else {
      builder->AddInput(MachineType::AnyTagged(), escaped.og_index());
    }
  }

 private:
  EscapedStringPart GetEscapedStringInput(V<String> ig_index) {
    if (escaped_strings_.contains(ig_index)) {
      return EscapedStringPart::Escaped(ig_index);
    } else {
      return EscapedStringPart::NotEscaped(__ MapToNewGraph(ig_index));
    }
  }

  StringEscapeAnalyzer analyzer_{Asm().input_graph(), Asm().phase_zone()};
  // Map from input OpIndex of escaped strings to the pair of output OpIndex
  // that are their left and right sides of the concatenation.
  ZoneAbslFlatHashMap<V<String>,
                      std::pair<EscapedStringPart, EscapedStringPart>>
      escaped_strings_{Asm().phase_zone()};
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_STRING_ESCAPE_ANALYSIS_REDUCER_H_
