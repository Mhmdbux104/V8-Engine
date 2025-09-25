// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/builtins-utils-gen.h"
#include "src/codegen/turboshaft-builtins-assembler-inl.h"
#include "src/common/globals.h"
#include "src/compiler/globals.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/turboshaft/string-view.h"
#include "src/compiler/write-barrier-kind.h"
#include "src/objects/instance-type.h"
#include "src/objects/instance-type-inl.h"
#include "src/objects/string.h"
#include "src/objects/tagged-field.h"

namespace v8::internal {

#include "src/compiler/turboshaft/define-assembler-macros.inc"

using namespace compiler::turboshaft;  // NOLINT(build/namespaces)

template <typename Next>
class StringBuiltinsReducer : public Next {
 public:
  BUILTIN_REDUCER(StringBuiltins)

  void CopyStringCharacters(V<String> src_string, ConstOrV<WordPtr> src_begin,
                            String::Encoding src_encoding, V<String> dst_string,
                            ConstOrV<WordPtr> dst_begin,
                            String::Encoding dst_encoding,
                            ConstOrV<WordPtr> character_count) {
    bool src_one_byte = src_encoding == String::ONE_BYTE_ENCODING;
    bool dst_one_byte = dst_encoding == String::ONE_BYTE_ENCODING;
    __ CodeComment("CopyStringCharacters ",
                   src_one_byte ? "ONE_BYTE_ENCODING" : "TWO_BYTE_ENCODING",
                   " -> ",
                   dst_one_byte ? "ONE_BYTE_ENCODING" : "TWO_BYTE_ENCODING");

    const auto dst_rep = dst_one_byte ? MemoryRepresentation::Uint8()
                                      : MemoryRepresentation::Uint16();
    static_assert(OFFSET_OF_DATA_START(SeqOneByteString) ==
                  OFFSET_OF_DATA_START(SeqTwoByteString));
    const size_t data_offset = OFFSET_OF_DATA_START(SeqOneByteString);
    const int dst_stride = dst_one_byte ? 1 : 2;

    DisallowGarbageCollection no_gc;
    V<WordPtr> dst_begin_offset =
        __ WordPtrAdd(__ BitcastTaggedToWordPtr(dst_string),
                      __ WordPtrAdd(data_offset - kHeapObjectTag,
                                    __ WordPtrMul(dst_begin, dst_stride)));

    StringView src_view(no_gc, src_string, src_encoding, src_begin,
                        character_count);
    FOREACH(src_char, dst_offset,
            Zip(src_view, Sequence(dst_begin_offset, dst_stride))) {
#if DEBUG
      // Copying two-byte characters to one-byte is okay if callers have
      // checked that this loses no information.
      if (v8_flags.debug_code && !src_one_byte && dst_one_byte) {
        TSA_DCHECK(this, __ Uint32LessThanOrEqual(src_char, 0xFF));
      }
#endif
      __ Store(dst_offset, src_char, StoreOp::Kind::RawAligned(), dst_rep,
               compiler::kNoWriteBarrier);
    }
  }

  V<SeqOneByteString> AllocateSeqOneByteString(V<WordPtr> length) {
    __ CodeComment("AllocateSeqOneByteString");
    Label<SeqOneByteString> done(this);
    GOTO_IF(__ WordPtrEqual(length, 0), done,
            V<SeqOneByteString>::Cast(__ EmptyStringConstant()));

    V<WordPtr> object_size =
        __ WordPtrAdd(sizeof(SeqOneByteString),
                      __ WordPtrMul(length, sizeof(SeqOneByteString::Char)));
    V<WordPtr> aligned_size = __ AlignTagged(object_size);
    Uninitialized<SeqOneByteString> new_string =
        __ template Allocate<SeqOneByteString>(
            aligned_size, AllocationType::kYoung, kTaggedAligned);
    __ InitializeField(new_string, AccessBuilderTS::ForMap(),
                       __ SeqOneByteStringMapConstant());

    __ InitializeField(new_string, AccessBuilderTS::ForStringLength(),
                       __ TruncateWordPtrToWord32(length));
    __ InitializeField(new_string, AccessBuilderTS::ForNameRawHashField(),
                       Name::kEmptyHashField);
    V<SeqOneByteString> string = __ FinishInitialization(std::move(new_string));
    // Clear padding.
    V<WordPtr> raw_padding_begin = __ WordPtrAdd(
        __ WordPtrAdd(__ BitcastTaggedToWordPtr(string), aligned_size),
        -kObjectAlignment - kHeapObjectTag);
    static_assert(kObjectAlignment ==
                  MemoryRepresentation::TaggedSigned().SizeInBytes());
    __ Store(raw_padding_begin, {}, __ SmiConstant(Smi::zero()),
             StoreOp::Kind::RawAligned(), MemoryRepresentation::TaggedSigned(),
             compiler::kNoWriteBarrier, 0, 0, true);
    GOTO(done, string);

    BIND(done, result);
    return result;
  }

  V<SeqTwoByteString> AllocateSeqTwoByteString(V<WordPtr> length) {
    __ CodeComment("AllocateSeqTwoByteString");
    Label<SeqTwoByteString> done(this);
    GOTO_IF(__ WordPtrEqual(length, 0), done,
            V<SeqTwoByteString>::Cast(__ EmptyStringConstant()));

    V<WordPtr> object_size =
        __ WordPtrAdd(sizeof(SeqTwoByteString),
                      __ WordPtrMul(length, sizeof(SeqTwoByteString::Char)));
    V<WordPtr> aligned_size = __ AlignTagged(object_size);
    Uninitialized<SeqTwoByteString> new_string =
        __ template Allocate<SeqTwoByteString>(
            aligned_size, AllocationType::kYoung, kTaggedAligned);
    __ InitializeField(new_string, AccessBuilderTS::ForMap(),
                       __ SeqTwoByteStringMapConstant());

    __ InitializeField(new_string, AccessBuilderTS::ForStringLength(),
                       __ TruncateWordPtrToWord32(length));
    __ InitializeField(new_string, AccessBuilderTS::ForNameRawHashField(),
                       Name::kEmptyHashField);
    V<SeqTwoByteString> string = __ FinishInitialization(std::move(new_string));
    // Clear padding.
    V<WordPtr> raw_padding_begin = __ WordPtrAdd(
        __ WordPtrAdd(__ BitcastTaggedToWordPtr(string), aligned_size),
        -kObjectAlignment - kHeapObjectTag);
    static_assert(kObjectAlignment ==
                  MemoryRepresentation::TaggedSigned().SizeInBytes());
    __ Store(raw_padding_begin, {}, __ SmiConstant(Smi::zero()),
             StoreOp::Kind::RawAligned(), MemoryRepresentation::TaggedSigned(),
             compiler::kNoWriteBarrier, 0, 0, true);
    GOTO(done, string);

    BIND(done, result);
    return result;
  }
};


#if defined(__clang__) || !defined(V8_CC_GNU)
#define NO_UNUSED \
  _Pragma("GCC diagnostic push")                     \
      _Pragma("GCC diagnostic ignored \"-Wunused-label\"")
#define RE_UNUSED _Pragma("GCC diagnostic pop")
#else
#define NO_UNUSED
#define RE_UNUSED
#endif


constexpr uint16_t kInstanceTypeBits = InstanceType::LAST_TYPE;
constexpr uint16_t kInstanceTypeBytes = (kInstanceTypeBits + 7) / 8;
 
struct Pattern;

template<typename T>
struct PatternGet {
  static Pattern Get();
};

struct Pattern {
  template<typename T>
  static Pattern From() {
    return PatternGet<typename T::type>::Get();
  }

  static Pattern All() {
    Pattern result;
    std::memset(result.bits, 0xFF, sizeof(uint8_t) * kInstanceTypeBytes);
    result.smi = true;
    return result;
  }

  void ToStream(std::ostream& stream) const {
    stream << "smi: " << (smi ? "1\n" : "0\n");
    int last_start = 0;
    bool v = bit(0);
    for(int i = 1; i <= kInstanceTypeBits; ++i) {
      const bool next_v = bit(i);
      if(v == next_v && i < kInstanceTypeBits) continue;

      const int end = i - 1;
      if(last_start == end) {
        stream << last_start << ": " << (v ? "1\n" : "0\n");
      } else {
        stream << last_start << "-" << end << ": " << (v ? "1\n" : "0\n");
      }

      last_start = i;
      v = next_v;
    }
  }

  void set_bit(int index, bool value) {
    const int k = index / 8;
    const int b = index % 8;

    uint8_t byte = bits[k];
    if(value) {
      byte |= 1u << b;
    } else {
      byte &= ~(1u << b);
    }
    bits[k] = byte;
  }

  bool bit(int index) const {
    const int k = index / 8;
    const int b = index % 8;

    uint8_t byte = bits[k];
    return (byte & (1u << b)) != 0;
  }

  bool is_empty() const {
    if(smi) return false;
    for(size_t i = 0; i < 100; ++i) {
      if(bits[i] != 0) return false;
    }
    return true;
  }

  uint8_t bits[kInstanceTypeBytes] = {0};
  bool smi = false;
};

inline Pattern operator|(const Pattern& lhs, const Pattern& rhs) {
  Pattern result;
  for(int i = 0; i < kInstanceTypeBytes; ++i) {
    result.bits[i] = lhs.bits[i] | rhs.bits[i];
  }
  result.smi = lhs.smi || rhs.smi;
  return result;
}

inline Pattern operator&(const Pattern& lhs, const Pattern& rhs) {
  Pattern result;
  for(size_t i = 0; i < kInstanceTypeBytes; ++i) {
    result.bits[i] = lhs.bits[i] & rhs.bits[i];
  }
  result.smi = lhs.smi && rhs.smi;
  return result;
}

inline Pattern operator~(const Pattern& p) {
  Pattern result;
  for(size_t i = 0; i < kInstanceTypeBytes; ++i) {
    result.bits[i] = ~p.bits[i];
  }
  result.smi = !p.smi;
  return result;
}

std::ostream& operator<<(std::ostream& stream, const Pattern& p) {
  p.ToStream(stream);
  return stream;
}


template<typename... Ts>
struct PatternGet<Union<Ts...>> {
  static Pattern Get() {
    return (PatternGet<Ts>::Get() | ...);
  }
};

template<>
struct PatternGet<Smi> {
  static Pattern Get() {
    Pattern result;
    result.smi = true;
    return result;
  }
};

template<>
struct PatternGet<Object> {
  static Pattern Get() {
    return Pattern::All();
  }
};

#define DEFINE_PATTERN_FOR_TYPE_SINGLE(cls, itype) \
    template<> \
    struct PatternGet<cls> { \
      static Pattern Get() { \
        Pattern result; \
        result.set_bit(itype, true); \
        return result; \
      } \
    };

#define DEFINE_PATTERN_FOR_TYPE_RANGE(cls, itype_from, itype_to) \
    template<> \
    struct PatternGet<cls> { \
      static Pattern Get() { \
        Pattern result; \
        for(int i = itype_from; i <= itype_to; ++i) { \
          result.set_bit(i, true); \
        } \
        return result; \
      } \
    };


DEFINE_PATTERN_FOR_TYPE_SINGLE(HeapNumber, HEAP_NUMBER_TYPE)
DEFINE_PATTERN_FOR_TYPE_SINGLE(Oddball, ODDBALL_TYPE)
DEFINE_PATTERN_FOR_TYPE_SINGLE(Symbol, SYMBOL_TYPE)



DEFINE_PATTERN_FOR_TYPE_RANGE(String, FIRST_STRING_TYPE, LAST_STRING_TYPE)
DEFINE_PATTERN_FOR_TYPE_RANGE(JSReceiver, FIRST_JS_RECEIVER_TYPE, LAST_JS_RECEIVER_TYPE)


#undef DEFINE_PATTERN_FOR_TYPE_SINGLE
#undef DEFINE_PATTERN_FOR_TYPE_RANGE


template<typename A>
struct TypeswitchBuilder {
  enum ControlState {
    kDone = -1,
    kCollectCases = 0,
  };

  struct Case {
    int ref;
    Pattern pat;
    Block* block;
  };

  explicit TypeswitchBuilder(A& assembler, Pattern value_p, OpIndex value)
    : assembler_(assembler), value_(value), value_pattern_(value_p) {
    std::cout << "Value has pattern:\n" << value_p;
    exit_block_ = __ NewBlock();
  }

  template<typename T>
  std::tuple<bool, T> RegisterCase(int case_ref, Pattern case_p, int control_state) {
    std::cout << "Registering case @" << case_ref << ":\n" << case_p;
      
    auto case_it = std::find_if(cases_.begin(), cases_.end(), [case_ref](const Case& c) {
          return c.ref == case_ref;
        });
 
    if(control_state == kCollectCases) {
      DCHECK_EQ(case_it, cases_.end());
      cases_.push_back({.ref = case_ref, .pat = case_p, .block = assembler_.NewBlock() });
      return {false, T::Invalid()};
    } else if(control_state == case_ref) {
      DCHECK_NE(case_it, cases_.end());
      DCHECK_NOT_NULL(case_it->block);
      // We emit this case now.
      __ Bind(case_it->block);
      return {true, T::Cast(value_) };
    }
    return {false, T::Invalid()};
  }

  bool EndCase(int case_ref, int control_state) {
    if(control_state == case_ref) {
      // We need to terminate this case by emitting a jump to the end block.
      __ Goto(exit_block_);
    }
    return false;
  }

  int Begin() { return control_state_; }
  int Next() {
    switch(control_state_) {
      case kCollectCases:
        SimplifyAndVerifyCases();
        // Emit branching logic.
        EmitBranches(value_, value_pattern_, cases_);
        break;
    }

    if(control_state_ < static_cast<int>(cases_.size())) {
      return cases_[control_state_++].ref;
    }

    // Bind exit block and finish.
    __ Bind(exit_block_);
    return kDone;
  }

  void SimplifyAndVerifyCases() {
    Pattern p = value_pattern_;
    for(size_t i = 0; i < cases_.size(); ++i) {
      Pattern possible_hit = p & cases_[i].pat;
      if(possible_hit.is_empty()) {
        FATAL("CASE is unreachable in TYPESWITCH");
      }
      cases_[i].pat = possible_hit;
      p = p & ~possible_hit;
    }

    if(!p.is_empty()) {
      FATAL("TYPESWITCH is not exhaustive");
    }
  }

  struct Section {
    uint16_t from;
    uint16_t to;
    size_t case_index;
  };
 
  void EmitBranch(V<Word32> instance_type, uint16_t lower_bound, uint16_t upper_bound, base::Vector<const Section> sections) {
#if 0
    static constexpr size_t kLinearThreshold = 1000;
    if(sections.size() <= kLinearThreshold) {
      for(const Section& s : sections) {
        V<Word32> cond;
        if(s.from == s.to) {
          cond = __ Word32Equal(s.from, instance_type);
        } else {
          cond = __ Word32BitwiseAnd(__ Uint32LessThanOrEqual(s.from, instance_type),
          __ Uint32LessThanOrEqual(instance_type, s.to));
        }
        __ GotoIf(cond, cases_[s.case_index].block);
      }
      return;
    }
#endif
    DCHECK_LT(0, sections.size());

    if(sections.size() == 1) {
      const Section& s = sections[0];
      DCHECK_LE(lower_bound, s.from);
      DCHECK_LE(s.to, upper_bound);

      V<Word32> cond;
      if(s.from == s.to) {
        if(lower_bound == s.from && s.to == upper_bound) {
          cond = __ Word32Constant(1);
        } else {
          cond = __ Word32Equal(instance_type, s.from);
        }
      } else {
        if(lower_bound == s.from) {
          if(upper_bound == s.to) {
            cond = __ Word32Constant(1);
          } else {
            cond = __ Uint32LessThanOrEqual(instance_type, s.to);
          }
        } else {
          cond = __ Uint32LessThanOrEqual(s.from, instance_type);
          if(upper_bound != s.to) {
            cond = __ Word32BitwiseAnd(cond, __ Uint32LessThanOrEqual(instance_type, s.to));
          }
        }
      }
      __ GotoIf(cond, cases_[s.case_index].block);
    } else if(sections.size() == 2) {
      if(sections[0].from == sections[0].to) {
        if(sections[1].from == sections[1].to) {
          // If we have two cases with both a single instance type, we just emit individual equality checks.
          EmitBranch(instance_type, lower_bound, upper_bound, sections.SubVector(0, 1));
          EmitBranch(instance_type, lower_bound, upper_bound, sections.SubVectorFrom(1));
        } else {
          // We have a singleton and then a range, we use the left range boundary to branch.
          IF(__ Uint32LessThan(instance_type, sections[1].from)) {
            EmitBranch(instance_type, lower_bound, sections[1].from-1, sections.SubVector(0, 1));
          } ELSE {
            EmitBranch(instance_type, sections[1].from, upper_bound, sections.SubVectorFrom(1));
          }
        }
      } else {
        // We have a range and then something else, we use the right range boundary to branch.
        IF(__ Uint32LessThanOrEqual(instance_type, sections[0].to)) {
          EmitBranch(instance_type, lower_bound, sections[0].to, sections.SubVector(0, 1));
        } ELSE {
          EmitBranch(instance_type, sections[0].to + 1, upper_bound, sections.SubVectorFrom(1));
        }
      }
    } else {
      DCHECK_LE(3, sections.size());
      // Ideally we want to compare against a range boundary. We look at the center 2 sections to find a candidate.
      size_t pivot = sections.size() / 2;
      if(sections[pivot].from != sections[pivot].to) {
        // Branch on the right boundary of the range.
        IF(__ Uint32LessThanOrEqual(instance_type, sections[pivot].to)) {
          EmitBranch(instance_type, lower_bound, sections[pivot].to, sections.SubVector(0, pivot + 1));
        } ELSE {
          EmitBranch(instance_type, sections[pivot].to + 1, upper_bound, sections.SubVectorFrom(pivot + 1));
        }
      } else {
        // Branch on the left boundary of the following section.
        ++pivot;
        IF(__ Uint32LessThan(instance_type, sections[pivot].from)) {
          EmitBranch(instance_type, lower_bound, sections[pivot].from - 1, sections.SubVector(0, pivot));
        } ELSE {
          EmitBranch(instance_type, sections[pivot].from, upper_bound, sections.SubVectorFrom(pivot));
        }
      }
    }
  }

  void EmitBranches(OpIndex value, Pattern value_pattern, base::SmallVector<Case, 8> cases) {
    // If we can have a smi, we need to check for that first.
    if(value_pattern.smi) {
      // Find the first block that accepts Smi.
      Block* smi_target = nullptr;
      for(size_t i = 0; i < cases.size(); ++i) {
        if(cases[i].pat.smi) {
          smi_target = cases[i].block;
          break;
        }
      }

      if(!smi_target) {
        FATAL("Smi case not handled in TYPESWITCH");
      }
      
      __ GotoIf(__ IsSmi(value), smi_target);
    }
    std::vector<Section> sections;

    for(size_t i = 0; i < cases_.size(); ++i) {
      const Pattern& p = cases_[i].pat;
      for(uint16_t start = 0; start < kInstanceTypeBits; ++start) {
        if(p.bit(start)) {
          uint16_t stop = start;
          while(stop + 1 < kInstanceTypeBits && p.bit(stop + 1)) ++stop;

          sections.push_back(Section{.from = start, .to = stop, .case_index = i});
          start = stop + 1;
        }
      }
    }

    base::sort(sections, [](const Section& lhs, const Section& rhs) {
      return lhs.from < rhs.from;
    });

    // Some validation.
    if(sections.size() > 0) {
      DCHECK_LE(sections[0].from, sections[0].to);
      for(size_t i = 1; i < sections.size(); ++i) {
        DCHECK_LT(sections[i-1].to, sections[i].from);
        DCHECK_LE(sections[i].from, sections[i].to);
      }
    }

    V<HeapObject> heap_object = V<HeapObject>::Cast(value);
    // Now load the map and instance type.
    V<Map> map = __ LoadMapField(heap_object);
    V<Word32> instance_type = __ LoadInstanceTypeField(map);

    EmitBranch(instance_type, 0, LAST_TYPE, base::VectorOf(sections));
    __ Unreachable();
  }

  A& Asm() { return assembler_; }

  A& assembler_;
  OpIndex value_;
  Pattern value_pattern_;
  base::SmallVector<Case, 8> cases_;
  Block* exit_block_ = nullptr;
  int control_state_ = ControlState::kCollectCases;
};

#define TYPESWITCH(expr) \
  TypeswitchBuilder<decltype(Asm())> tsb(Asm(), Pattern::From<decltype(expr)>(), expr); \
  for(int i = tsb.Begin(); i != -1; i = tsb.Next())

#define CASE(cs_t, cs_n) \
  for(auto [emit_c, cs_n] = tsb.RegisterCase<cs_t>(__LINE__, Pattern::From<cs_t>(), i); emit_c; emit_c = tsb.EndCase(__LINE__, i)) \
    NO_UNUSED CONCAT(_ts_label_, __LINE__) RE_UNUSED
  



class StringBuiltinsAssemblerTS
    : public TurboshaftBuiltinsAssembler<StringBuiltinsReducer,
                                         NoFeedbackCollectorReducer> {
 public:
  using Base = TurboshaftBuiltinsAssembler;

  StringBuiltinsAssemblerTS(compiler::turboshaft::PipelineData* data,
                            compiler::turboshaft::Graph& graph,
                            Zone* phase_zone)
      : Base(data, graph, phase_zone) {}
  using Base::Asm;

  V<String> ToStringImpl(V<Context> context, V<Object> o) {
    TYPESWITCH(o) {
      CASE(V<Number>, num): {
        DebugPrint("CASE Number: ", num);
      }
      CASE(V<String>, str): {
        DebugPrint("CASE String: ", str);
      }
      CASE(V<Oddball>, oddball): {
        DebugPrint("CASE Oddball: ", oddball);
      }
      CASE(V<JSReceiver>, receiver): {
        DebugPrint("CASE JSReceiver: ", receiver);
      }
      CASE(V<Symbol>, symbol): {
        DebugPrint("CASE Symbol: ", symbol);
      }
      CASE(V<Object>, obj): {
        DebugPrint("CASE Object: ", obj);
      }
    }

    return StringFromSingleCodePoint(Word32Constant(static_cast<uint32_t>('A')), UnicodeEncoding::UTF16);
  }
};

#ifdef V8_ENABLE_EXPERIMENTAL_TSA_BUILTINS

TS_BUILTIN(ToString, StringBuiltinsAssemblerTS) {
  auto context = Parameter<Context>(Descriptor::kContext);
  auto o = Parameter<Object>(Descriptor::kO);

  // Return(StringFromSingleCodePoint(Word32Constant(static_cast<uint32_t>('A')), UnicodeEncoding::UTF16));
  Return(ToStringImpl(context, o));
}

TS_BUILTIN(StringFromCodePointAt, StringBuiltinsAssemblerTS) {
  auto receiver = Parameter<String>(Descriptor::kReceiver);
  auto position = Parameter<WordPtr>(Descriptor::kPosition);

  // Load the character code at the {position} from the {receiver}.
  V<Word32> codepoint =
      LoadSurrogatePairAt(receiver, {}, position, UnicodeEncoding::UTF16);
  // Create a String from the UTF16 encoded code point
  V<String> result =
      StringFromSingleCodePoint(codepoint, UnicodeEncoding::UTF16);
  Return(result);
}

// ES6 #sec-string.fromcharcode
TS_BUILTIN(StringFromCharCode, StringBuiltinsAssemblerTS) {
  V<Context> context = Parameter<Context>(Descriptor::kContext);
  V<Word32> argc = Parameter<Word32>(Descriptor::kJSActualArgumentsCount);
  BuiltinArgumentsTS arguments(this, argc);

  V<WordPtr> character_count = arguments.GetLengthWithoutReceiver();
  // Check if we have exactly one argument (plus the implicit receiver), i.e.
  // if the parent frame is not an inlined arguments frame.
  IF (WordPtrEqual(arguments.GetLengthWithoutReceiver(), 1)) {
    // Single argument case, perform fast single character string cache lookup
    // for one-byte code units, or fall back to creating a single character
    // string on the fly otherwise.
    V<Object> code = arguments.AtIndex(0);
    V<Word32> code32 = TruncateTaggedToWord32(context, code);
    V<Word32> code16 = Word32BitwiseAnd(code32, String::kMaxUtf16CodeUnit);
    V<String> result = StringFromSingleCharCode(code16);
    PopAndReturn(arguments, result);
  } ELSE {
    Label<> contains_two_byte_characters(this);

    // Assume that the resulting string contains only one-byte characters.
    V<SeqOneByteString> one_byte_result =
        AllocateSeqOneByteString(character_count);

    ScopedVar<WordPtr> var_max_index(this, 0);
    // Iterate over the incoming arguments, converting them to 8-bit character
    // codes. Stop if any of the conversions generates a code that doesn't fit
    // in 8 bits.
    FOREACH(arg, arguments.Range()) {
      V<Word32> code32 = TruncateTaggedToWord32(context, arg);
      V<Word32> code16 = Word32BitwiseAnd(code32, String::kMaxUtf16CodeUnit);

      IF (UNLIKELY(Int32LessThan(String::kMaxOneByteCharCode, code16))) {
        // At least one of the characters in the string requires a 16-bit
        // representation.  Allocate a SeqTwoByteString to hold the resulting
        // string.
        V<SeqTwoByteString> two_byte_result =
            AllocateSeqTwoByteString(character_count);

        // Copy the characters that have already been put in the 8-bit string
        // into their corresponding positions in the new 16-bit string.
        CopyStringCharacters(one_byte_result, 0, String::ONE_BYTE_ENCODING,
                             two_byte_result, 0, String::TWO_BYTE_ENCODING,
                             var_max_index);

        // Write the character that caused the 8-bit to 16-bit fault.
        StoreElement(two_byte_result,
                     AccessBuilderTS::ForSeqTwoByteStringCharacter(),
                     var_max_index, code16);
        var_max_index = WordPtrAdd(var_max_index, 1);

        // Resume copying the passed-in arguments from the same place where the
        // 8-bit copy stopped, but this time copying over all of the characters
        // using a 16-bit representation.
        FOREACH(rem_arg, arguments.Range(var_max_index)) {
          V<Word32> rem_code32 = TruncateTaggedToWord32(context, rem_arg);
          V<Word32> rem_code16 =
              Word32BitwiseAnd(rem_code32, String::kMaxUtf16CodeUnit);

          StoreElement(two_byte_result,
                       AccessBuilderTS::ForSeqTwoByteStringCharacter(),
                       var_max_index, rem_code16);
          var_max_index = WordPtrAdd(var_max_index, 1);
        }
        PopAndReturn(arguments, two_byte_result);
      }

      // The {code16} fits into the SeqOneByteString {one_byte_result}.
      StoreElement(one_byte_result,
                   AccessBuilderTS::ForSeqOneByteStringCharacter(),
                   var_max_index, code16);
      var_max_index = WordPtrAdd(var_max_index, 1);
    }
    PopAndReturn(arguments, one_byte_result);
  }
}

#endif  // V8_ENABLE_EXPERIMENTAL_TSA_BUILTINS

#include "src/compiler/turboshaft/undef-assembler-macros.inc"

}  // namespace v8::internal
