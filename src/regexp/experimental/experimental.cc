// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/regexp/experimental/experimental.h"

#include <iomanip>
#include <ios>

#include "src/base/optional.h"
#include "src/base/small-vector.h"
#include "src/objects/js-regexp-inl.h"
#include "src/regexp/regexp-ast.h"
#include "src/regexp/regexp-parser.h"

namespace v8 {
namespace internal {

namespace {

bool AreSuitableFlags(JSRegExp::Flags flags) {
  static constexpr JSRegExp::Flags allowed_flags = JSRegExp::kGlobal;
  return (flags & ~allowed_flags) == 0;
}

class IsSuitableRegExpVisitor final : public RegExpVisitor {
 public:
  explicit IsSuitableRegExpVisitor(Zone* zone) : result_(true), zone_(zone) {}

  bool check(RegExpTree* that) && {
    that->Accept(this, nullptr);
    return result_;
  }

  void* VisitDisjunction(RegExpDisjunction* that, void*) override {
    for (RegExpTree* alt : *that->alternatives()) {
      alt->Accept(this, nullptr);
    }
    return nullptr;
  }
  void* VisitAlternative(RegExpAlternative* that, void*) override {
    for (RegExpTree* node : *that->nodes()) {
      node->Accept(this, nullptr);
    }
    return nullptr;
  }
  void* VisitCharacterClass(RegExpCharacterClass* that, void*) override {
    result_ = result_ && AreSuitableFlags(that->flags());
    for (CharacterRange r : *that->ranges(zone_)) {
      if (r.to() > 0xFFFF) {
        result_ = false;
      }
    }
    return nullptr;
  }
  void* VisitAssertion(RegExpAssertion* that, void*) override {
    result_ = false;
    return nullptr;
  }
  void* VisitAtom(RegExpAtom* that, void*) override {
    result_ = result_ && AreSuitableFlags(that->flags());
    return nullptr;
  }
  void* VisitText(RegExpText* that, void*) override {
    for (TextElement& el : *that->elements()) {
      el.tree()->Accept(this, nullptr);
    }
    return nullptr;
  }
  void* VisitQuantifier(RegExpQuantifier* that, void*) override {
    result_ = result_ && that->min() == 0 &&
              that->max() == RegExpTree::kInfinity && that->is_greedy();
    that->body()->Accept(this, nullptr);
    return nullptr;
  }
  void* VisitCapture(RegExpCapture* that, void*) override {
    result_ = false;
    return nullptr;
  }
  void* VisitGroup(RegExpGroup* that, void*) override {
    that->body()->Accept(this, nullptr);
    return nullptr;
  }
  void* VisitLookaround(RegExpLookaround* that, void*) override {
    result_ = false;
    return nullptr;
  }
  void* VisitBackReference(RegExpBackReference* that, void*) override {
    result_ = false;
    return nullptr;
  }
  void* VisitEmpty(RegExpEmpty* that, void*) override {
    // OK.
    return nullptr;
  }

 private:
  bool result_;
  Zone* zone_;
};

}  // namespace

bool ExperimentalRegExp::IsSuitableRegExp(RegExpTree* tree,
                                          JSRegExp::Flags flags, Zone* zone) {
  return AreSuitableFlags(flags) && IsSuitableRegExpVisitor(zone).check(tree);
}

void ExperimentalRegExp::Initialize(Isolate* isolate, Handle<JSRegExp> re,
                                    Handle<String> source,
                                    JSRegExp::Flags flags, int capture_count) {
  if (FLAG_trace_experimental_regexp_engine) {
    std::cout << "Using experimental regexp engine for: " << *source
              << std::endl;
  }

  isolate->factory()->SetRegExpExperimentalData(re, source, flags,
                                                capture_count);
}

bool ExperimentalRegExp::IsCompiled(Handle<JSRegExp> re) {
  return re->DataAt(JSRegExp::kIrregexpLatin1BytecodeIndex) !=
         Smi::FromInt(JSRegExp::kUninitializedValue);
}

namespace {

struct Uc16Range {
  uc16 min;
  uc16 max;
};

// Bytecode format.
struct Instruction {
  enum Opcode {
    CONSUME_RANGE,
    FORK,
    JMP,
    ACCEPT,
    NOP,
  };

  static Instruction ConsumeRange(uc16 min, uc16 max) {
    Instruction result;
    result.opcode = CONSUME_RANGE;
    result.payload.consume_range.min = min;
    result.payload.consume_range.max = max;
    return result;
  }
  static Instruction Fork(int32_t alt_index) {
    Instruction result;
    result.opcode = FORK;
    result.payload.pc = alt_index;
    return result;
  }
  static Instruction Jmp(int32_t alt_index) {
    Instruction result;
    result.opcode = JMP;
    result.payload.pc = alt_index;
    return result;
  }
  static Instruction Accept() {
    Instruction result;
    result.opcode = ACCEPT;
    return result;
  }
  static Instruction Nop() {
    Instruction result;
    result.opcode = NOP;
    return result;
  }

  Opcode opcode;
  union {
    // Payload of CONSUME_RANGE:
    Uc16Range consume_range;
    // Payload of FORK and JMP:
    int32_t pc;
  } payload;
};

std::ostream& operator<<(std::ostream& os, const Instruction& inst) {
  switch (inst.opcode) {
    case Instruction::CONSUME_RANGE: {
      uc16 min = inst.payload.consume_range.min;
      uc16 max = inst.payload.consume_range.max;

      os << "CONSUME_RANGE [";
      if (min < 128 && std::isprint(min)) {
        os << static_cast<char>(min);
      } else {
        os << "0x" << std::hex << static_cast<int>(min);
      }
      os << ", ";
      if (max < 128 && std::isprint(max)) {
        os << static_cast<char>(max);
      } else {
        os << "0x" << std::hex << static_cast<int>(max);
      }
      os << "]";
      break;
    }
    case Instruction::FORK:
      os << "FORK " << inst.payload.pc;
      break;
    case Instruction::JMP:
      os << "JMP " << inst.payload.pc;
      break;
    case Instruction::ACCEPT:
      os << "ACCEPT";
      break;
    case Instruction::NOP:
      os << "NOP";
      break;
  }
  return os;
}

int digits_up_to(int n) {
  int result = 1;
  for (int i = 10; n > i; i *= 10) {
    result += 1;
  }
  return result;
}

std::ostream& operator<<(std::ostream& os, Vector<const Instruction> insts) {
  int inst_num = insts.length();
  int line_digit_num = digits_up_to(inst_num);

  for (int i = 0; i != inst_num; ++i) {
    const Instruction& inst = insts[i];
    os << std::setfill('0') << std::setw(line_digit_num) << i << ": " << inst
       << std::endl;
  }
  return os;
}

Vector<Instruction> AsBytecode(ByteArray raw_bytes) {
  Instruction* inst_begin =
      reinterpret_cast<Instruction*>(raw_bytes.GetDataStartAddress());
  int inst_num = raw_bytes.length() / sizeof(Instruction);
  DCHECK_EQ(sizeof(Instruction) * inst_num, raw_bytes.length());
  return Vector<Instruction>(inst_begin, inst_num);
}

class Compiler : public RegExpVisitor {
 public:
  // TODO(mbid,v8:10765): Use some upper bound for code_ capacity computed from
  // the `tree` size we're going to compile?
  explicit Compiler(Zone* zone) : zone_(zone), code_(0, zone) {}

  Handle<ByteArray> compile(RegExpTree* tree, Isolate* isolate) && {
    tree->Accept(this, nullptr);
    code_.Add(Instruction::Accept(), zone_);

    int byte_length = sizeof(Instruction) * code_.length();
    Handle<ByteArray> array = isolate->factory()->NewByteArray(byte_length);
    MemCopy(array->GetDataStartAddress(), code_.begin(), byte_length);

    return array;
  }

  // Generate a disjunction of code fragments compiled by a function `alt_gen`.
  // `alt_gen` is called repeatedly with argument `int i = 0, 1, ..., alt_num -
  // 1` and should push code corresponding to the ith alternative onto `code_`.
  template <class F>
  void CompileDisjunction(int alt_num, F gen_alt) {
    // An alternative a0 | a1 | a2 is compiled into
    //   FORK <a2>
    //   FORK <a1>
    //   <a0>
    //   JMP $end
    //   <a1>
    //   JMP $end
    //   <a2>
    // where $end is the index of the next instruction after <a2>.

    if (alt_num == 0) {
      return;
    }

    // Record the index of the first of the alt_num - 1 fork instructions in the
    // beginning.
    int32_t forks_begin = code_.length();
    // Add FORKs to alts[alt_num - 1], alts[alt_num - 2], ..., alts[1].
    for (int i = alt_num - 1; i != 0; i--) {
      code_.Add(Instruction::Fork(-1), zone_);
    }

    // List containing the index of the final JMP instruction after each
    // alternative but the last one.
    ZoneList<int32_t> jmp_indices(alt_num - 1, zone_);

    for (int i = 0; i != alt_num; ++i) {
      if (i != 0) {
        code_[forks_begin + alt_num - 1 - i].payload.pc = code_.length();
      }
      gen_alt(i);
      if (i != alt_num - 1) {
        jmp_indices.Add(code_.length(), zone_);
        code_.Add(Instruction::Jmp(-1), zone_);
      }
    }

    int32_t end_index = code_.length();
    for (int32_t jmp_index : jmp_indices) {
      code_[jmp_index].payload.pc = end_index;
    }
  }

  void* VisitDisjunction(RegExpDisjunction* that, void*) override {
    ZoneList<RegExpTree*>& alts = *that->alternatives();
    CompileDisjunction(alts.length(),
                       [&](int i) { alts[i]->Accept(this, nullptr); });
    return nullptr;
  }
  void* VisitAlternative(RegExpAlternative* that, void*) override {
    for (RegExpTree* child : *that->nodes()) {
      child->Accept(this, nullptr);
    }
    return nullptr;
  }
  void* VisitAssertion(RegExpAssertion* that, void*) override {
    // TODO(mbid,v8:10765): Support this case.
    UNREACHABLE();
  }
  void* VisitCharacterClass(RegExpCharacterClass* that, void*) override {
    // A character class is compiled as Disjunction over its `CharacterRange`s.
    ZoneList<CharacterRange>* ranges = that->ranges(zone_);
    CharacterRange::Canonicalize(ranges);
    if (that->is_negated()) {
      // TODO(mbid,v8:10765): Why capacity 2? That's what `ToNode` uses.
      ZoneList<CharacterRange>* negated =
          zone_->New<ZoneList<CharacterRange>>(2, zone_);
      CharacterRange::Negate(ranges, negated, zone_);
      ranges = negated;
    }

    CompileDisjunction(ranges->length(), [&](int i) {
      // We don't support utf16 for now, so only ranges that can be specified
      // by (complements of) ranges within 0x0000 and 0xFFFF are allowed.
      uc32 from = (*ranges)[i].from();
      uc32 to = (*ranges)[i].to();

      DCHECK_LE(from, 0xFFFFu);
      DCHECK_IMPLIES(to > 0xFFFFu, to == String::kMaxCodePoint);

      code_.Add(Instruction::ConsumeRange(from, std::min(to, 0xFFFFu)), zone_);
    });
    return nullptr;
  }
  void* VisitAtom(RegExpAtom* that, void*) override {
    for (uc16 c : that->data()) {
      code_.Add(Instruction::ConsumeRange(c, c), zone_);
    }
    return nullptr;
  }
  void* VisitQuantifier(RegExpQuantifier* that, void*) override {
    // Currently only a quanitifier of the form /x*/ is supported, i.e. greedy
    // match of any number of /x/. This is compiled into
    //
    //   a: FORK d
    //   b: <x>
    //   c: JMP a
    //   d: ...
    int32_t initial_fork_index = code_.length();
    code_.Add(Instruction::Fork(-1), zone_);
    that->body()->Accept(this, nullptr);
    code_.Add(Instruction::Jmp(initial_fork_index), zone_);
    int32_t end_index = code_.length();
    code_[initial_fork_index].payload.pc = end_index;
    return nullptr;
  }
  void* VisitCapture(RegExpCapture* that, void*) override {
    // TODO(mbid,v8:10765): Support this case.
    UNREACHABLE();
  }
  void* VisitGroup(RegExpGroup* that, void*) override {
    that->body()->Accept(this, nullptr);
    return nullptr;
  }
  void* VisitLookaround(RegExpLookaround* that, void*) override {
    // TODO(mbid,v8:10765): Support this case.
    UNREACHABLE();
  }
  void* VisitBackReference(RegExpBackReference* that, void*) override {
    UNREACHABLE();
  }
  void* VisitEmpty(RegExpEmpty* that, void*) override { return nullptr; }
  void* VisitText(RegExpText* that, void*) override {
    for (TextElement& text_el : *that->elements()) {
      text_el.tree()->Accept(this, nullptr);
    }
    return nullptr;
  }

 private:
  Zone* zone_;
  ZoneList<Instruction> code_;
};

}  // namespace

void ExperimentalRegExp::Compile(Isolate* isolate, Handle<JSRegExp> re) {
  DCHECK_EQ(re->TypeTag(), JSRegExp::EXPERIMENTAL);

  Zone zone(isolate->allocator(), ZONE_NAME);

  // Parse and compile the regexp source.
  RegExpCompileData parse_result;
  JSRegExp::Flags flags = re->GetFlags();
  Handle<String> source(re->Pattern(), isolate);
  FlatStringReader reader(isolate, source);
  // TODO(mbid,v8:10765): What's the purpose of the next DCHECK? I found this in
  // `Regexp::Compile`.
  DCHECK(!isolate->has_pending_exception());
  bool parse_success =
      RegExpParser::ParseRegExp(isolate, &zone, &reader, flags, &parse_result);
  CHECK(parse_success);  // DCHECK? This should never fail.
  Handle<ByteArray> bytecode =
      Compiler(&zone).compile(parse_result.tree, isolate);
  if (FLAG_trace_experimental_regexp_engine) {
    std::cout << "Compiled pattern " << *source << " into bytecode program"
              << std::endl;
    std::cout << AsBytecode(*bytecode);
  }
  re->SetDataAt(JSRegExp::kIrregexpLatin1BytecodeIndex, *bytecode);

  // Set CodeIndex to the trampoline.
  Handle<Code> trampoline = BUILTIN_CODE(isolate, RegExpExperimentalTrampoline);
  re->SetDataAt(JSRegExp::kIrregexpLatin1CodeIndex, *trampoline);
  re->SetDataAt(JSRegExp::kIrregexpUC16CodeIndex, *trampoline);
}

namespace {

struct MatchRange {
  int32_t begin;
  int32_t end;
};

template <class Character>
class NfaSimulation {
 public:
  explicit NfaSimulation(Vector<Instruction> bytecode,
                         Vector<const Character> input, int32_t input_index)
      : bytecode_(bytecode),
        input_(input),
        input_index_(input_index),
        pc_last_input_index_(bytecode.size()),
        active_threads_(),
        blocked_threads_(),
        best_match_(base::nullopt) {
    DCHECK(!bytecode_.empty());
    DCHECK_GE(input_index_, 0);
    DCHECK_LE(input_index_, input_.length());

    for (int32_t& k : pc_last_input_index_) {
      k = -1;
    }
  }
  int32_t FindMatches(MatchRange* matches_out, int32_t max_match_num) {
    int32_t match_num;
    for (match_num = 0; match_num != max_match_num; ++match_num) {
      base::Optional<MatchRange> match = FindNextMatch();
      if (match.has_value()) {
        if (FLAG_trace_experimental_regexp_engine) {
          std::cout << "Found match at [" << match->begin << ", " << match->end
                    << ")" << std::endl;
        }
        matches_out[match_num] = *match;
        SetInputIndex(match->end);
      } else {
        return match_num;
      }
    }
    DCHECK_EQ(match_num, max_match_num);
    return match_num;
  }
  base::Optional<MatchRange> FindNextMatch() {
    DCHECK(active_threads_.empty());
    // TODO(mbid,v8:10765): Can we get around resetting `pc_last_input_index_`
    // here? As long as
    //   `pc_last_input_index_[k] < input_index_`
    // for all values `k` of `pc` that are reachable without input from `pc =
    // 0`, and
    //   `pc_last_input_index_[k] <= input_index_`
    // for all `k > 0` hold I think everything should be fine. Maybe we can do
    // something about this in `SetInputIndex`.
    for (int32_t& k : pc_last_input_index_) {
      k = -1;
    }
    blocked_threads_.clear();
    best_match_ = base::nullopt;

    PushActiveThreadUnchecked(Thread{0, input_index_});
    RunActiveThreads();
    while (input_index_ != input_.length() &&
           !(best_match_.has_value() && blocked_threads_.empty())) {
      DCHECK(active_threads_.empty());
      uc16 input_char = input_[input_index_];
      // input_index_ is the index of the character *after* `input_char`.
      ++input_index_;

      // If we haven't found a match yet, we add a thread with least priority
      // that attempts a match starting at `input_index_`.
      if (!best_match_.has_value()) {
        PushActiveThreadUnchecked(Thread{0, input_index_});
      }

      // TODO(mbid,v8:10765): base::SmallVector doesn't support `rbegin()` and
      // `rend()`, should we implement that instead of this awkward iteration?
      for (size_t i = blocked_threads_.size(); i != 0; --i) {
        Thread t = blocked_threads_[i - 1];
        Instruction inst = bytecode_[t.pc];
        DCHECK_EQ(inst.opcode, Instruction::CONSUME_RANGE);
        Uc16Range range = inst.payload.consume_range;
        if (input_char >= range.min && input_char <= range.max) {
          ++t.pc;
          PushActiveThreadUnchecked(t);
        }
      }
      blocked_threads_.clear();
      RunActiveThreads();
    }
    return best_match_;
  }
  void SetInputIndex(int32_t new_input_index) {
    DCHECK_GE(input_index_, 0);
    DCHECK_LE(input_index_, input_.length());

    input_index_ = new_input_index;
  }

 private:
  struct Thread {
    int32_t pc;
    int32_t match_begin;
  };

  // Check whether there has been an active thread with a given pc value since
  // the last increment of `input_index_`.
  bool PcActive(int32_t pc) {
    DCHECK_LE(pc_last_input_index_[pc], input_index_);
    return pc_last_input_index_[pc] == input_index_;
  }
  // Mark a pc as having been activated since the last increment of
  // `input_index_`.
  void SetPcActive(int32_t pc) {
    DCHECK_LE(pc_last_input_index_[pc], input_index_);
    pc_last_input_index_[pc] = input_index_;
  }

  // Functions to push a thread `t` onto the list of active threads, but only
  // if `t.pc` was not already the pc of some other thread at the current
  // subject index.
  void PushActiveThreadUnchecked(Thread t) {
    DCHECK(!PcActive(t.pc));

    SetPcActive(t.pc);
    active_threads_.emplace_back(t);
  }
  void PushActiveThread(Thread t) {
    if (PcActive(t.pc)) {
      return;
    }
    PushActiveThreadUnchecked(t);
  }

  // Run each active thread  `t` until it executes a CONSUME_RANGE or ACCEPT
  // instruction.
  // - If processing of `t` can't continue because of CONSUME_RANGE, move it to
  //   `blocked_threads`.
  // - If `t` executes ACCEPT, set `best_match` according to `t.match_begin` and
  //   the current input index. Discard all remaining `active_threads` and
  //   return.
  // In any case, `active_threads` is empty afterwards.
  void RunActiveThreads() {
    while (!active_threads_.empty()) {
      Thread t = active_threads_.back();
      active_threads_.pop_back();
    LOOP:
      Instruction inst = bytecode_[t.pc];
      switch (inst.opcode) {
        case Instruction::CONSUME_RANGE: {
          blocked_threads_.emplace_back(t);
          break;
        }
        case Instruction::FORK: {
          Thread fork = t;
          fork.pc = inst.payload.pc;
          ++t.pc;

          // `t` has higher priority than `fork`.  If `t.pc` was not active for
          // this input_index_, we push `fork` on the `active_thread_` stack
          // and continue directly with `t`.  Otherwise we continue directly
          // with `fork`.
          if (!PcActive(t.pc)) {
            SetPcActive(t.pc);
            PushActiveThread(fork);
            goto LOOP;
          } else if (!PcActive(t.pc)) {
            t = fork;
            SetPcActive(t.pc);
            goto LOOP;
          }
          break;
        }
        case Instruction::JMP:
          t.pc = inst.payload.pc;
          if (!PcActive(t.pc)) {
            SetPcActive(t.pc);
            goto LOOP;
          }
          break;
        case Instruction::ACCEPT:
          best_match_ = MatchRange{t.match_begin, input_index_};
          active_threads_.clear();
          return;
        case Instruction::NOP:
          ++t.pc;
          if (!PcActive(t.pc)) {
            SetPcActive(t.pc);
            goto LOOP;
          }
          break;
      }
    }
  }

  Vector<Instruction> bytecode_;
  Vector<const Character> input_;
  int32_t input_index_;

  // TODO(mbid,v8:10765): The following `SmallVector`s have somehwat
  // arbitrarily chosen small capacity sizes; should benchmark to find a good
  // value.

  // `pc_last_input_index_[k]` records the value of `input_index` the last
  // time a thread `t` such that `t.pc == k ` was activated, i.e. put on
  // `active_threads_`.
  base::SmallVector<int32_t, 64> pc_last_input_index_;

  // Active threads can potentially (but not necessarily) continue without
  // input. Later threads have higher priority.
  base::SmallVector<Thread, 64> active_threads_;

  // The pc of a blocked thread points to an instruction that consumes a
  // character. Earlier threads have higher priority.
  base::SmallVector<Thread, 64> blocked_threads_;

  // The best match found so far in the current search.
  base::Optional<MatchRange> best_match_;
};

}  // namespace

// Returns the number of matches.
int32_t ExperimentalRegExp::ExecRaw(JSRegExp regexp, String subject,
                                    int32_t* output_registers,
                                    int32_t output_register_count,
                                    int32_t subject_index) {
  Vector<Instruction> bytecode = AsBytecode(
      ByteArray::cast(regexp.DataAt(JSRegExp::kIrregexpLatin1BytecodeIndex)));

  if (FLAG_trace_experimental_regexp_engine) {
    String source = String::cast(regexp.DataAt(JSRegExp::kSourceIndex));
    std::cout << "Searching for " << output_register_count / 2
              << " occurences of " << source << " in " << subject
              << " using bytecode" << std::endl
              << bytecode;
  }

  DCHECK(subject.IsFlat());
  DisallowHeapAllocation no_gc;
  String::FlatContent subject_content = subject.GetFlatContent(no_gc);

  DCHECK_EQ(output_register_count % 2, 0);
  MatchRange* matches = reinterpret_cast<MatchRange*>(output_registers);
  const int32_t max_match_num = output_register_count / 2;

  if (subject_content.IsOneByte()) {
    NfaSimulation<uint8_t> simulation(
        bytecode, subject_content.ToOneByteVector(), subject_index);
    return simulation.FindMatches(matches, max_match_num);
  } else {
    NfaSimulation<uc16> simulation(bytecode, subject_content.ToUC16Vector(),
                                   subject_index);
    return simulation.FindMatches(matches, max_match_num);
  }
}

int32_t ExperimentalRegExp::MatchForCallFromJs(
    Address subject, int32_t start_position, Address input_start,
    Address input_end, int* output_registers, int32_t output_register_count,
    Address backtrack_stack, RegExp::CallOrigin call_origin, Isolate* isolate,
    Address regexp) {
  DCHECK_NOT_NULL(isolate);
  DCHECK_NOT_NULL(output_registers);
  DCHECK(call_origin == RegExp::CallOrigin::kFromJs);

  DisallowHeapAllocation no_gc;
  DisallowJavascriptExecution no_js(isolate);
  DisallowHandleAllocation no_handles;
  DisallowHandleDereference no_deref;

  String subject_string = String::cast(Object(subject));

  JSRegExp regexp_obj = JSRegExp::cast(Object(regexp));

  return ExecRaw(regexp_obj, subject_string, output_registers,
                 output_register_count, start_position);
}

MaybeHandle<Object> ExperimentalRegExp::Exec(
    Isolate* isolate, Handle<JSRegExp> regexp, Handle<String> subject,
    int subject_index, Handle<RegExpMatchInfo> last_match_info) {
  if (!IsCompiled(regexp)) {
    Compile(isolate, regexp);
  }

  subject = String::Flatten(isolate, subject);

  MatchRange match;

  int32_t* output_registers = &match.begin;
  int32_t output_register_count = sizeof(MatchRange) / sizeof(int32_t);

  int capture_count = regexp->CaptureCount();

  int num_matches = ExecRaw(*regexp, *subject, output_registers,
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
