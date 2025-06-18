// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_STRING_BUILDER_OPTIMIZATION_REDUCER_INL_H_
#define V8_COMPILER_TURBOSHAFT_STRING_BUILDER_OPTIMIZATION_REDUCER_INL_H_

#include "absl/container/flat_hash_map.h"
#include "src/common/globals.h"
#include "src/compiler/access-builder.h"
#include "src/compiler/js-heap-broker.h"
#include "src/compiler/turboshaft/assembler.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/opmasks.h"
#include "src/compiler/turboshaft/sidetable.h"
#include "src/compiler/turboshaft/snapshot-table-opindex.h"
#include "src/compiler/write-barrier-kind.h"
#include "src/objects/string.h"

namespace v8::internal::compiler::turboshaft {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

#ifdef DEBUG
#define TRACE(x)                                  \
  do {                                            \
    /* TODO: use flag instead of "true". */\
    if ((true)) StdoutStream() << x << std::endl; \
  } while (false)
#else
#define TRACE(x)
#endif

struct StringConcatView {
  StringConcatView(const StringConcatOp& op) : left(op.left()), right(op.right()) {}
  StringConcatView(const NewConsStringOp& op) : left(op.first()), right(op.second()) {}

  V<String> left;
  V<String> right;
};

struct StringBuilder {
  OpIndex start;
  int id;
  bool has_loop_phi;
  bool valid;
  // TODO: we could also record node count which could be useful to enable
  // string builders that don't contain loop phis.
  // TODO: add information about 1/2-byteness.
};

class StringBuilderOptimizationAnalyzer {
 public:
  StringBuilderOptimizationAnalyzer(Zone* phase_zone, const Graph& graph, JSHeapBroker* broker)
      : phase_zone_(phase_zone),
        graph_(graph),
        broker_(broker),
        status_(graph_.op_id_count(), Status{kInvalidId, State::kUnvisited}, phase_zone, &graph),
        availability_(phase_zone),
        block_availability_snapshots_(graph.block_count(), phase_zone) {}

  void Run();

  bool IsStringBuilderStart(OpIndex idx) {
    return IsInStringBuilderWithState(idx, State::kBeginStringBuilder);
  }

  bool IsStringBuilderMember(OpIndex idx) {
    return IsInStringBuilderWithState(idx, State::kInStringBuilder);
  }

  bool IsStringBuilderEnd(OpIndex idx) {
    return IsInStringBuilderWithState(idx, State::kEndStringBuilder);
  }

  bool IsLiteralString(V<String> idx);

 private:
 enum class State : uint8_t {
    kUnvisited = 0,
    kBeginStringBuilder,        // A (potential) beginning of a StringBuilder
    kInStringBuilder,           // A node that could be in a StringBuilder
    kPendingPhi,                // A phi that could be in a StringBuilder
    kConfirmedInStringBuilder,  // A node that is definitely in a StringBuilder
    kEndStringBuilder,  // A node that ends definitely a StringBuilder, and that
                        // can be trimmed right away
    kEndStringBuilderLoopPhi,  // A phi that ends a StringBuilder, and whose
                               // trimming need to be done at the beginning of
                               // the following blocks.
    kInvalid,  // A node that we visited and that we can't optimize.
    kNumberOfState
  };
  struct Status {
    int id;       // The id of the StringBuilder that the node belongs to (or
                  // kInvalidId).
    State state;  // The state of the node.
  };
  static constexpr int kInvalidId = -1;

  Status GetStatus(OpIndex idx) const { return status_[idx]; }
  Status& GetStatus(OpIndex idx) { return status_[idx]; }
  std::optional<Status> TryGetStatus(OpIndex idx) {
    Status status = GetStatus(idx);
    if (status.id == kInvalidId) return {};
    if (!string_builders_[status.id].valid) return {};
    return status;
  }
  void Invalidate(int string_builder_id) {
      string_builders_[string_builder_id].valid = false;
  }
  void InvalidateIfStringBuilder(OpIndex idx) {
    if (std::optional<Status> status = TryGetStatus(idx)) {
      string_builders_[status->id].valid = false;
    }
  }

  void StartStringBuilder(V<String> idx) {
    int id = next_string_builder_id_++;
    status_[idx] =
        Status{id, State::kBeginStringBuilder};
    availability_.Set(idx, true);
    string_builders_[id] = StringBuilder{idx, id, false, true};
  }
  void AppendToStringBuilderAfter(V<String> new_concat, V<String> previous) {
    Status& previous_status = GetStatus(previous);
    availability_.Set(previous, false);
    status_[new_concat] =
        Status{previous_status.id, State::kInStringBuilder};
    availability_.Set(new_concat, true);
  }
  void AppendToStringBuilderAfter(V<String> phi, base::Vector<const OpIndex> previous, int id) {
    status_[phi] = Status{id, State::kInStringBuilder};
    availability_.Set(phi, true);
    for (OpIndex idx : previous) {
      availability_.Set(idx, false);
    }
  }
  void AppendLoopPhiToStringBuilderAfter(V<String> new_concat, V<String> previous) {
    Status& previous_status = GetStatus(previous);
    availability_.Set(previous, false);
    status_[new_concat] =
        Status{previous_status.id, State::kPendingPhi};
    availability_.Set(new_concat, true);
  }
  void MarkAsEnd(V<String> idx) {
    DCHECK_EQ(status_[idx].state, State::kInStringBuilder);
    status_[idx].state = State::kEndStringBuilder;
    // TODO: check if availability needs to be updated.
  }

  bool IsInStringBuilderWithState(OpIndex idx, State state) {
    if (std::optional<Status> status = TryGetStatus(idx);
        status.has_value() && status->state == state) {
      return true;
    }
    return false;
  }


  // void SetStatus(OpIndex idx, State state, int id = kInvalidId) {
  //   DCHECK_NE(state, State::kUnvisited);
  //   DCHECK_IMPLIES(id != kInvalidId, state != State::kInvalid);
  //   status_[idx] = Status{id, state};
  // }
  // void UpdateStatus(OpIndex idx, State state) {
  //   int id = state == State::kInvalid ? kInvalidId : GetStatus(idx).id;
  //   status_[idx] = Status{id, state};
  // }

  void MarkExit(const Operation& op);
  void ProcessStringConcat(OpIndex idx, StringConcatView op);
  void ProcessPhi(OpIndex idx, const PhiOp& op);
  void ProcessGoto(OpIndex idx, const GotoOp& op);
  void ProcessOther(OpIndex idx, const Operation& op);

  void BeginBlock(const Block& block);
  void FinishBlock(const Block& block);

  Zone* phase_zone_;
  const Graph& graph_;
  JSHeapBroker* broker_;
  const Block* current_block_;

  FixedOpIndexSidetable<Status> status_;

  absl::flat_hash_map<int, StringBuilder> string_builders_;

  // {availability_} records whether a given StringBuilder node can be used
  // currently (which means more or less: has it already been used as part of
  // the next node of the string builder or not?). We use a SnapshotTable to
  // store this rather than a simple boolean field on `Status`, because this
  // needs to be control-flow dependent in order to support diamonds, like
  //
  //   let str = "a" + "b";
  //   if (c) {
  //     str += "abc";
  //   } else {
  //     str += "def";
  //   }
  //
  // In this example, if we mark the "str" as unavailable as soon as we do
  // `str+="abc"`, then it will look unavailable in the 2nd block as well.
  using AvailabilityTable = SparseOpIndexSnapshotTable<bool>;
  AvailabilityTable availability_;
  FixedBlockSidetable<AvailabilityTable::MaybeSnapshot> block_availability_snapshots_;

  int next_string_builder_id_ = 0;
};

template <class Next>
class StringBuilderOptimizerReducer : public Next {
 public:
  TURBOSHAFT_REDUCER_BOILERPLATE(StringBuilderOptimizer)

  void Analyze() {
    if (v8_flags.turboshaft_string_builder) {
      analyzer_.Run();
    }
    Next::Analyze();
  }

  // TODO: currently, we keep a SlicedString view over the mutable SeqString
  // buffer. We could probably do without this SlicedString and instead use a
  // Turboshaft Variable to keep track of what the SlicedString keeps track of
  // (ie, buffer + length).

  OpIndex REDUCE_INPUT_GRAPH(StringConcat)(OpIndex ig_index,
                                           const StringConcatOp& concat) {
    if (!v8_flags.turboshaft_string_builder) {
      return Next::ReduceInputGraphStringConcat(ig_index, concat);
    }

    if (analyzer_.IsStringBuilderStart(ig_index)) {
      TRACE("Starting string builder on " << ig_index << "\n");
      return StartStringBuilder(__ UntagSmi(__ MapToNewGraph(concat.length())),
                                concat.left(),
                                concat.right());
    } else if (analyzer_.IsStringBuilderMember(ig_index)) {
      TRACE("Regular string builder member " << ig_index << "\n");
      return AppendToStringBuilder(
          __ UntagSmi(__ MapToNewGraph(concat.length())),
          V<SlicedString>::Cast(__ MapToNewGraph(concat.left())),
          concat.right());
    } else if (analyzer_.IsStringBuilderEnd(ig_index)) {
      TRACE("Ending string builder on " << ig_index << "\n");
      return FinalizeStringBuilder(
          __ UntagSmi(__ MapToNewGraph(concat.length())),
          V<SlicedString>::Cast(__ MapToNewGraph(concat.left())),
          concat.right());
    }

    return Next::ReduceInputGraphStringConcat(ig_index, concat);
  }
  OpIndex REDUCE_INPUT_GRAPH(NewConsString)(OpIndex ig_index,
                                            const NewConsStringOp& concat) {
    if (!v8_flags.turboshaft_string_builder) {
      return Next::ReduceInputGraphNewConsString(ig_index, concat);
    }

    if (analyzer_.IsStringBuilderStart(ig_index)) {
      TRACE("Starting string builder on " << ig_index << "\n");
      return StartStringBuilder(__ MapToNewGraph(concat.length()),
                                concat.first(),
                                concat.second());
    } else if (analyzer_.IsStringBuilderMember(ig_index)) {
      TRACE("Regular string builder member " << ig_index << "\n");
      return AppendToStringBuilder(
          __ MapToNewGraph(concat.length()),
          V<SlicedString>::Cast(__ MapToNewGraph(concat.first())),
          concat.second());
    } else if (analyzer_.IsStringBuilderEnd(ig_index)) {
      TRACE("Ending string builder on " << ig_index << "\n");
      return FinalizeStringBuilder(
          __ MapToNewGraph(concat.length()),
          V<SlicedString>::Cast(__ MapToNewGraph(concat.first())),
          concat.second());
    }

    return Next::ReduceInputGraphNewConsString(ig_index, concat);
  }

 private:
 // TODO: return a V<SeqString>.
  V<String> FinalizeStringBuilder(V<Word32> result_len,
                                  V<SlicedString> string_builder,
                                  V<String> ig_right) {
    V<SlicedString> final_string_builder =
        AppendToStringBuilder(result_len, string_builder, ig_right);

    // TODO: extract underlying buffer, truncate it, and insert fillers at the
    // end.

    return final_string_builder;
  }

  V<SlicedString> AppendToStringBuilder(V<Word32> result_len,
                                        V<SlicedString> string_builder,
                                        V<String> ig_right) {
    ScopedVar<SlicedString> result(this, string_builder);

    V<SeqString> buffer = __ template LoadField<SeqString>(
        string_builder, AccessBuilder::ForSlicedStringParent());
    V<Word32> buffer_capacity =
        __ template LoadField<Word32>(buffer, AccessBuilder::ForStringLength());
    V<Word32> curr_len =
        __ template LoadField<Word32>(string_builder, AccessBuilder::ForStringLength());
    
    IF (__ Int32LessThan(buffer_capacity, result_len)) {
      // We need to reallocate a String builder. We just resize {buffer} to make
      // it look like a regular SeqString of the current size of the string
      // builder, and then call StartStringBuilder.
      // TODO(dmercadier): reallocating the string builder is introducing a lot
      // of operations in the graph. Consider just calling a builtin.
      V<Word32> old_size = __ template LoadField<Word32>(
          buffer, AccessBuilder::ForStringLength());
      __ StoreField(buffer, AccessBuilder::ForStringLength(), curr_len);
      result = StartStringBuilder(result_len, OptionalV<String>::Nullopt(),
                                  ig_right, buffer);
      // We need to resize {buffer} to its old size to make the GC happy.
      __ StoreField(buffer, AccessBuilder::ForStringLength(), old_size);
    } ELSE {
      StoreInputGraphStringToBuffer(ig_right, buffer, __ ChangeInt32ToInt64(curr_len));
      __ StoreField(string_builder, AccessBuilder::ForStringLength(),
                    result_len);
    }

    return result;
  }

  V<SlicedString> StartStringBuilder(
      V<Word32> init_len, OptionalV<String> ig_left, V<String> ig_right,
      OptionalV<String> og_left = OptionalV<String>::Nullopt()) {
    DCHECK_NE(ig_left.has_value(), og_left.has_value());
    // TODO: handle 2−bytes strings.

    // TODO: less aggressive growth?
    V<Word32> backing_store_init_len =
        __ Word32Mul(init_len, 4);  // TODO: overflow check?

    // Allocating backing store seq string
    V<Word32> size = __ Word32Add(backing_store_init_len, sizeof(SeqString));
    Uninitialized<SeqString> seq_string_init = __ template Allocate<SeqString>(
        __ ChangeInt32ToIntPtr(size), AllocationType::kYoung,
        AllocationAlignment::kTaggedAligned);
    __ InitializeField(seq_string_init, AccessBuilder::ForMap(),
                       __ HeapConstant(factory_->seq_one_byte_string_map()));
    __ InitializeField(seq_string_init, AccessBuilder::ForNameRawHashField(),
                       __ Word32Constant(Name::kEmptyHashField));
    __ InitializeField(seq_string_init, AccessBuilder::ForStringLength(),
                       backing_store_init_len);
    V<SeqString> seq_string = __ FinishInitialization(std::move(seq_string_init));
    // zero-ing the padding bytes. What?
    // TODO: is this really needed?
    __ Store(seq_string, __ ChangeInt32ToIntPtr(backing_store_init_len),
             __ SmiZeroConstant(), StoreOp::Kind::TaggedBase(),
             MemoryRepresentation::TaggedSigned(),
             WriteBarrierKind::kNoWriteBarrier, kObjectAlignment);

    if (ig_left.has_value()) {
      StoreInputGraphStringToBuffer(ig_left.value(), seq_string, __ WordPtrConstant(0));
    } else {
      StoreOutputGraphStringToBuffer(og_left.value(), seq_string, __ WordPtrConstant(0));
    }
    // TODO(dmercadier): if {ig_left} doesn't have a value, then we're
    // reallocating a StringBuilder, and the length should be available
    // somewhere.
    V<Word32> left_len = ig_left.has_value() ? Length(ig_left.value())
                                              : __ StringLength(og_left.value());
    StoreInputGraphStringToBuffer(ig_right, seq_string,
                                  __ ChangeInt32ToIntPtr(left_len));

    // Allocating SlicedString view
    Uninitialized<SlicedString> view = __ template Allocate<SlicedString>(
        sizeof(SlicedString), AllocationType::kYoung,
        AllocationAlignment::kTaggedAligned);
    __ InitializeField(view, AccessBuilder::ForMap(),
                       __ HeapConstant(factory_->sliced_one_byte_string_map()));
    __ InitializeField(view, AccessBuilder::ForNameRawHashField(),
                        __ Word32Constant(Name::kEmptyHashField));
    __ InitializeField(view, AccessBuilder::ForSlicedStringParent(),
                        seq_string);
    __ InitializeField(view, AccessBuilder::ForSlicedStringOffset(),
                        __ Word32Constant(0));
    __ InitializeField(view, AccessBuilder::ForStringLength(), init_len);

    return __ FinishInitialization(std::move(view));
  }

  void StoreInputGraphStringToBuffer(V<String> ig_source, V<SeqString> target,
                           V<WordPtr> start_offset) {
    // TODO: this assumes that {source} is SeqString; flatten if not.

    TRACE("Storing o" << ig_source << " in string builder.");

    if (analyzer_.IsLiteralString(ig_source)) {
      TRACE("> litteral, unrolling store loop.");
      return StoreLiteralStringToBuffer(ig_source, target, start_offset);
    }

    TRACE("> non-literal, generating loop.");
    StoreOutputGraphStringToBuffer(__ MapToNewGraph(ig_source), target,
                                   start_offset);
  }

  void StoreOutputGraphStringToBuffer(V<String> source, V<SeqString> target,
                                      V<WordPtr> start_offset) {
    TRACE("Full loop for store n" << source << " to string builder.");
    V<WordPtr> source_len = __ ChangeInt32ToIntPtr(__ StringLength(source));
    ScopedVar<WordPtr> index(this, 0);

    WHILE(__ UintPtrLessThan(index, source_len)) {
      V<Word32> c = __ template LoadNonArrayBufferElement<Word32>(
          source, AccessBuilder::ForSeqOneByteStringCharacter(), index);
      __ StoreNonArrayBufferElement(
          target, AccessBuilder::ForSeqOneByteStringCharacter(),
          __ WordPtrAdd(index, start_offset), c);
      // Advance the {index}.
      index = __ WordPtrAdd(index, 1);
    }
  }

  V<Word32> Length(V<String> ig_idx) {
    const Operation& op = __ input_graph().Get(ig_idx);
    if (const ConstantOp* cst = op.TryCast<Opmask::kHeapConstant>()) {
      HeapObjectRef heap_obj = MakeRefAssumeMemoryFence(broker_, cst->handle());
      if (heap_obj.IsString() && heap_obj.AsString().IsContentAccessible()) {
        return __ Word32Constant(heap_obj.AsString().length());
      }
    } else if (const ConvertUntaggedToJSPrimitiveOp* convert =
                   op.TryCast<ConvertUntaggedToJSPrimitiveOp>()) {
      // Check if this is a CharCode->String conversion.
      if (convert->input_interpretation ==
              ConvertUntaggedToJSPrimitiveOp::InputInterpretation::kCharCode &&
          convert->kind ==
              ConvertUntaggedToJSPrimitiveOp::JSPrimitiveKind::kString) {
        return __ Word32Constant(1);
      }
    }

    return __ StringLength(ig_idx);
  }

  void StoreLiteralStringToBuffer(V<String> ig_source, V<SeqString> target,
                                  V<WordPtr> start_offset) {
    const Operation& source = __ input_graph().Get(ig_source);
    switch (source.opcode) {
      case Opcode::kConstant:
        StoreConstantLiteralStringToBuffer(source.Cast<ConstantOp>(), target,
                                           start_offset);
        break;

      case Opcode::kConvertUntaggedToJSPrimitive: {
        const ConvertUntaggedToJSPrimitiveOp& convert =
            source.Cast<ConvertUntaggedToJSPrimitiveOp>();
        DCHECK(convert.input_interpretation ==
                   ConvertUntaggedToJSPrimitiveOp::InputInterpretation::
                       kCharCode &&
               convert.kind ==
                   ConvertUntaggedToJSPrimitiveOp::JSPrimitiveKind::kString);
        __ StoreNonArrayBufferElement(
            target, AccessBuilder::ForSeqOneByteStringCharacter(), start_offset,
            __ Word32BitwiseAnd(
                V<Word32>::Cast(__ MapToNewGraph(convert.input())), 0xff));
        break;
      }

      default:
        UNREACHABLE();
    }
  }

  void StoreConstantLiteralStringToBuffer(const ConstantOp& cst,
                                          V<SeqString> target,
                                          V<WordPtr> start_offset) {
    DCHECK(cst.Is<Opmask::kHeapConstant>());
    StringRef str = MakeRefAssumeMemoryFence(broker_, cst.handle()).AsString();
    DCHECK(str.IsContentAccessible());
    for (uint32_t i = 0; i < str.length(); i++) {
      __ StoreNonArrayBufferElement(
          target, AccessBuilder::ForSeqOneByteStringCharacter(),
          __ WordPtrAdd(start_offset, i),
          __ Word32Constant(str.GetChar(broker_, i).value()));
    }
  }

  StringBuilderOptimizationAnalyzer analyzer_{__ phase_zone(), __ input_graph(),
                                              __ data()->broker()};
  Isolate* isolate_ = __ data() -> isolate();
  Factory* factory_ = isolate_ ? isolate_->factory() : nullptr;
  JSHeapBroker* broker_ = __ data() -> broker();
};

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal::compiler::turboshaft

#undef TRACE

#endif
