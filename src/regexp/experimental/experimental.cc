// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/regexp/experimental/experimental.h"

#include "src/objects/js-regexp-inl.h"
#include "src/regexp/experimental/dfa-interpreter.h"
#include "src/regexp/experimental/experimental-compiler.h"
#include "src/regexp/experimental/nfa-interpreter.h"
#include "src/regexp/regexp-parser.h"
#include "src/utils/ostreams.h"

namespace v8 {
namespace internal {

bool ExperimentalRegExp::CanBeHandled(RegExpTree* tree, JSRegExp::Flags flags,
                                      int capture_count) {
  return ExperimentalRegExpCompiler::CanBeHandled(tree, flags, capture_count);
}

void ExperimentalRegExp::Initialize(Isolate* isolate, Handle<JSRegExp> re,
                                    Handle<String> source,
                                    JSRegExp::Flags flags, int capture_count) {
  DCHECK(FLAG_enable_experimental_regexp_engine);
  if (FLAG_trace_experimental_regexp_engine) {
    StdoutStream{} << "Initializing experimental regexp " << *source
                   << std::endl;
  }

  isolate->factory()->SetRegExpExperimentalData(re, source, flags,
                                                capture_count);
}

bool ExperimentalRegExp::IsCompiled(Handle<JSRegExp> re, Isolate* isolate) {
  DCHECK(FLAG_enable_experimental_regexp_engine);

  DCHECK_EQ(re->TypeTag(), JSRegExp::EXPERIMENTAL);
#ifdef VERIFY_HEAP
  re->JSRegExpVerify(isolate);
#endif

  return re->DataAt(JSRegExp::kIrregexpLatin1BytecodeIndex) !=
         Smi::FromInt(JSRegExp::kUninitializedValue);
}

template <class T>
Handle<ByteArray> IntoByteArray(Vector<T> data, Isolate* isolate) {
  STATIC_ASSERT(std::is_trivially_copyable<T>::value);

  int byte_length = sizeof(T) * data.length();
  Handle<ByteArray> byte_array = isolate->factory()->NewByteArray(byte_length);
  MemCopy(byte_array->GetDataStartAddress(), data.begin(), byte_length);

  return byte_array;
}

bool ExperimentalRegExp::Compile(Isolate* isolate, Handle<JSRegExp> re) {
  DCHECK_EQ(re->TypeTag(), JSRegExp::EXPERIMENTAL);
#ifdef VERIFY_HEAP
  re->JSRegExpVerify(isolate);
#endif

  Handle<String> source(re->Pattern(), isolate);
  if (FLAG_trace_experimental_regexp_engine) {
    StdoutStream{} << "Compiling experimental regexp " << *source << std::endl;
  }

  Zone zone(isolate->allocator(), ZONE_NAME);

  // Parse and compile the regexp source.
  RegExpCompileData parse_result;
  JSRegExp::Flags flags = re->GetFlags();
  FlatStringReader reader(isolate, source);
  DCHECK(!isolate->has_pending_exception());

  bool parse_success =
      RegExpParser::ParseRegExp(isolate, &zone, &reader, flags, &parse_result);
  if (!parse_success) {
    // The pattern was already parsed successfully during initialization, so
    // the only way parsing can fail now is because of stack overflow.
    CHECK_EQ(parse_result.error, RegExpError::kStackOverflow);
    USE(RegExp::ThrowRegExpException(isolate, re, source, parse_result.error));
    return false;
  }

  ZoneList<RegExpInstruction> forward_bytecode =
      ExperimentalRegExpCompiler::Compile(parse_result.tree, flags,
                                          RegExpOrientation::FORWARD, &zone);
  ZoneList<RegExpInstruction> backward_bytecode =
      ExperimentalRegExpCompiler::Compile(parse_result.tree, flags,
                                          RegExpOrientation::BACKWARD, &zone);

  re->SetDataAt(JSRegExp::kExperimentalForwardBytecodeIndex,
                *IntoByteArray(forward_bytecode.ToVector(), isolate));
  re->SetDataAt(JSRegExp::kExperimentalBackwardBytecodeIndex,
                *IntoByteArray(backward_bytecode.ToVector(), isolate));

  Handle<Code> trampoline = BUILTIN_CODE(isolate, RegExpExperimentalTrampoline);
  re->SetDataAt(JSRegExp::kIrregexpLatin1CodeIndex, *trampoline);
  re->SetDataAt(JSRegExp::kIrregexpUC16CodeIndex, *trampoline);

  re->SetCaptureNameMap(parse_result.capture_name_map);

  return true;
}

Vector<RegExpInstruction> AsInstructionSequence(ByteArray raw_bytes) {
  RegExpInstruction* inst_begin =
      reinterpret_cast<RegExpInstruction*>(raw_bytes.GetDataStartAddress());
  int inst_num = raw_bytes.length() / sizeof(RegExpInstruction);
  DCHECK_EQ(sizeof(RegExpInstruction) * inst_num, raw_bytes.length());
  return Vector<RegExpInstruction>(inst_begin, inst_num);
}

// Returns the number of matches.
int32_t ExperimentalRegExp::ExecRaw(Isolate* isolate, JSRegExp regexp,
                                    String subject, int32_t* output_registers,
                                    int32_t output_register_count,
                                    int32_t subject_index) {
  DisallowHeapAllocation no_gc;

  DCHECK(FLAG_enable_experimental_regexp_engine);

  if (FLAG_trace_experimental_regexp_engine) {
    String source = String::cast(regexp.DataAt(JSRegExp::kSourceIndex));
    StdoutStream{} << "Executing experimental regexp " << source << std::endl;
  }

  Vector<RegExpInstruction> forward_bytecode =
      AsInstructionSequence(ByteArray::cast(
          regexp.DataAt(JSRegExp::kExperimentalForwardBytecodeIndex)));
  Vector<RegExpInstruction> backward_bytecode =
      AsInstructionSequence(ByteArray::cast(
          regexp.DataAt(JSRegExp::kExperimentalBackwardBytecodeIndex)));

  if (FLAG_print_regexp_bytecode) {
    StdoutStream{} << "Forward Bytecode:" << std::endl;
    StdoutStream{} << forward_bytecode << std::endl;
    StdoutStream{} << "Backward Bytecode:" << std::endl;
    StdoutStream{} << backward_bytecode << std::endl;
  }

  int register_count_per_match =
      JSRegExp::RegistersForCaptureCount(regexp.CaptureCount());

  DCHECK(subject.IsFlat());
  String::FlatContent subject_content = subject.GetFlatContent(no_gc);

  Zone zone(isolate->allocator(), ZONE_NAME);

  if (subject_content.IsOneByte()) {
    Vector<const uint8_t> subject_vector = subject_content.ToOneByteVector();

    if (regexp.CaptureCount() == 0 &&
        RegExpDfaInterpreter::CanHandle(forward_bytecode)) {
      DCHECK(RegExpDfaInterpreter::CanHandle(backward_bytecode));
      int match_num;
      for (match_num = 0; match_num * 2 + 1 < output_register_count &&
                          subject_index <= subject_vector.length();
           ++match_num) {
        base::Optional<int32_t> match_end =
            RegExpDfaInterpreter::FindMatchEndOneByte(
                forward_bytecode, RegExpOrientation::FORWARD,
                MatchPreference::PRIORITY, subject_vector, subject_index,
                subject_vector.length());

        if (!match_end.has_value()) break;

        output_registers[match_num * 2 + 1] = *match_end;

        if (subject_index == *match_end) {
          output_registers[match_num * 2] = subject_index;
          ++subject_index;
          continue;
        }

        base::Optional<int32_t> match_begin =
            RegExpDfaInterpreter::FindMatchEndOneByte(
                backward_bytecode, RegExpOrientation::BACKWARD,
                MatchPreference::LONGEST, subject_vector, subject_index,
                *match_end);
        DCHECK(match_begin.has_value());
        output_registers[match_num * 2] = *match_begin + 1;

        subject_index = *match_end;
        if (*match_begin + 1 == *match_end) ++subject_index;
      }
      return match_num;
    } else {
      return RegExpNfaInterpreter::FindMatchesOneByte(
          forward_bytecode, register_count_per_match, subject_vector,
          subject_index, output_registers, output_register_count, &zone);
    }
  } else {
    return RegExpNfaInterpreter::FindMatchesTwoByte(
        forward_bytecode, register_count_per_match,
        subject_content.ToUC16Vector(), subject_index, output_registers,
        output_register_count, &zone);
  }
}

int32_t ExperimentalRegExp::MatchForCallFromJs(
    Address subject, int32_t start_position, Address input_start,
    Address input_end, int* output_registers, int32_t output_register_count,
    Address backtrack_stack, RegExp::CallOrigin call_origin, Isolate* isolate,
    Address regexp) {
  DCHECK(FLAG_enable_experimental_regexp_engine);

  DCHECK_NOT_NULL(isolate);
  DCHECK_NOT_NULL(output_registers);
  DCHECK(call_origin == RegExp::CallOrigin::kFromJs);

  DisallowHeapAllocation no_gc;
  DisallowJavascriptExecution no_js(isolate);
  DisallowHandleAllocation no_handles;
  DisallowHandleDereference no_deref;

  String subject_string = String::cast(Object(subject));

  JSRegExp regexp_obj = JSRegExp::cast(Object(regexp));

  return ExecRaw(isolate, regexp_obj, subject_string, output_registers,
                 output_register_count, start_position);
}

MaybeHandle<Object> ExperimentalRegExp::Exec(
    Isolate* isolate, Handle<JSRegExp> regexp, Handle<String> subject,
    int subject_index, Handle<RegExpMatchInfo> last_match_info) {
  DCHECK(FLAG_enable_experimental_regexp_engine);

  DCHECK_EQ(regexp->TypeTag(), JSRegExp::EXPERIMENTAL);
#ifdef VERIFY_HEAP
  regexp->JSRegExpVerify(isolate);
#endif

  if (!IsCompiled(regexp, isolate) && !Compile(isolate, regexp)) {
    DCHECK(isolate->has_pending_exception());
    return MaybeHandle<Object>();
  }

  DCHECK(IsCompiled(regexp, isolate));

  subject = String::Flatten(isolate, subject);

  int capture_count = regexp->CaptureCount();
  int output_register_count = JSRegExp::RegistersForCaptureCount(capture_count);

  int32_t* output_registers;
  std::unique_ptr<int32_t[]> output_registers_release;
  if (output_register_count <= Isolate::kJSRegexpStaticOffsetsVectorSize) {
    output_registers = isolate->jsregexp_static_offsets_vector();
  } else {
    output_registers = NewArray<int32_t>(output_register_count);
    output_registers_release.reset(output_registers);
  }

  int num_matches = ExecRaw(isolate, *regexp, *subject, output_registers,
                            output_register_count, subject_index);

  if (num_matches == 0) {
    return isolate->factory()->null_value();
  } else {
    DCHECK_EQ(num_matches, 1);
    return RegExp::SetLastMatchInfo(isolate, last_match_info, subject,
                                    capture_count, output_registers);
    return last_match_info;
  }
}

}  // namespace internal
}  // namespace v8
