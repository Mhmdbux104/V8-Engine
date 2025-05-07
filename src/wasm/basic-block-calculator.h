// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_BASIC_BLOCK_CALCULATOR_H_
#define V8_WASM_BASIC_BLOCK_CALCULATOR_H_

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#include "src/wasm/function-body-decoder-impl.h"
#include "src/wasm/wasm-code-coverage.h"

namespace v8::internal::wasm {

class BasicBlockCalculator {
 public:
  using ValidationTag = Decoder::NoValidationTag;
  using Value = ValueBase<ValidationTag>;
  static constexpr bool kUsesPoppedArgs = false;
  using FullDecoder = WasmFullDecoder<ValidationTag, BasicBlockCalculator>;

  struct Control : public ControlBase<Value, ValidationTag> {
    MOVE_ONLY_NO_DEFAULT_CONSTRUCTOR(Control);

    template <typename... Args>
    explicit Control(Zone* zone, Args&&... args) V8_NOEXCEPT
        : ControlBase(zone, std::forward<Args>(args)...) {}
  };

  std::vector<WasmCodeRange>& GetCodeRanges() { return basic_block_ranges_; }

  // Decoder interface.
  void V8_EXPORT_PRIVATE NextInstruction(FullDecoder* decoder,
                                         WasmOpcode opcode);

  void TraceInstruction(FullDecoder* decoder, uint32_t markid) {}
  void StartFunction(FullDecoder* decoder) {
    current_basic_block_ = 0;
    current_basic_block_start_pos_ = 0;
  }
  void StartFunctionBody(FullDecoder* decoder, Control* block) {}
  void FinishFunction(FullDecoder* decoder) {
    if (!at_block_end_) {
      basic_block_ranges_.emplace_back(current_basic_block_start_pos_,
                                       decoder->position() - 1);
    }
  }
  void OnFirstError(FullDecoder* decoder) {}

  void I32Const(FullDecoder* decoder, Value* result, int32_t value) {}
  void I64Const(FullDecoder* decoder, Value* result, int64_t value) {}
  void F32Const(FullDecoder* decoder, Value* result, float value) {}
  void F64Const(FullDecoder* decoder, Value* result, double value) {}
  void S128Const(FullDecoder* decoder, const Simd128Immediate& imm,
                 Value* result) {}
  void GlobalGet(FullDecoder* decoder, Value* result,
                 const GlobalIndexImmediate& imm) {}
  void DoReturn(FullDecoder* decoder, uint32_t drop_values) {}
  void UnOp(FullDecoder* decoder, WasmOpcode opcode, const Value& value,
            Value* result) {}
  void BinOp(FullDecoder* decoder, WasmOpcode opcode, const Value& lhs,
             const Value& rhs, Value* result) {}
  void RefNull(FullDecoder* decoder, ValueType type, Value* result) {}
  void RefFunc(FullDecoder* decoder, uint32_t function_index, Value* result) {}
  void StructNew(FullDecoder* decoder, const StructIndexImmediate& imm,
                 const Value& descriptor, const Value args[], Value* result) {}
  void StructNewDefault(FullDecoder* decoder, const StructIndexImmediate& imm,
                        const Value& descriptor, Value* result) {}
  void ArrayNew(FullDecoder* decoder, const ArrayIndexImmediate& imm,
                const Value& length, const Value& initial_value,
                Value* result) {}
  void ArrayNewDefault(FullDecoder* decoder, const ArrayIndexImmediate& imm,
                       const Value& length, Value* result) {}
  void ArrayNewFixed(FullDecoder* decoder, const ArrayIndexImmediate& imm,
                     const IndexImmediate& length_imm, const Value elements[],
                     Value* result) {}
  void ArrayNewSegment(FullDecoder* decoder,
                       const ArrayIndexImmediate& array_imm,
                       const IndexImmediate& data_segment, const Value& offset,
                       const Value& length, Value* result) {}
  void RefI31(FullDecoder* decoder, const Value& input, Value* result) {}
  void StringConst(FullDecoder* decoder, const StringConstImmediate& imm,
                   Value* result) {}

  void Block(FullDecoder* decoder, Control* block) {}
  void Loop(FullDecoder* decoder, Control* block) {}
  void Try(FullDecoder* decoder, Control* block) {}
  void TryTable(FullDecoder* decoder, Control* block) {}
  void CatchCase(FullDecoder* decoder, Control* block,
                 const CatchCase& catch_case,
                 base::Vector<Value> caught_values) {}
  void If(FullDecoder* decoder, const Value& cond, Control* if_block) {}
  void FallThruTo(FullDecoder* decoder, Control* c) {}
  void PopControl(FullDecoder* decoder, Control* block) {}

  void RefAsNonNull(FullDecoder* decoder, const Value& arg, Value* result) {}
  void Drop(FullDecoder* decoder) {}
  void LocalGet(FullDecoder* decoder, Value* result,
                const IndexImmediate& imm) {}
  void LocalSet(FullDecoder* decoder, const Value& value,
                const IndexImmediate& imm) {}
  void LocalTee(FullDecoder* decoder, const Value& value, Value* result,
                const IndexImmediate& imm) {}
  void GlobalSet(FullDecoder* decoder, const Value& value,
                 const GlobalIndexImmediate& imm) {}
  void TableGet(FullDecoder* decoder, const Value& index, Value* result,
                const IndexImmediate& imm) {}
  void TableSet(FullDecoder* decoder, const Value& index, const Value& value,
                const IndexImmediate& imm) {}
  void Trap(FullDecoder* decoder, TrapReason reason) {}
  void NopForTestingUnsupportedInLiftoff(FullDecoder* decoder) {}
  void Forward(FullDecoder* decoder, const Value& from, Value* to) {}
  void Select(FullDecoder* decoder, const Value& cond, const Value& fval,
              const Value& tval, Value* result) {}
  void BrOrRet(FullDecoder* decoder, uint32_t depth) {}
  void BrIf(FullDecoder* decoder, const Value& cond, uint32_t depth) {}
  void BrTable(FullDecoder* decoder, const BranchTableImmediate& imm,
               const Value& key) {}
  void Else(FullDecoder* decoder, Control* c) {}
  void LoadMem(FullDecoder* decoder, LoadType type,
               const MemoryAccessImmediate& imm, const Value& index,
               Value* result) {}
  void LoadTransform(FullDecoder* decoder, LoadType type,
                     LoadTransformationKind transform,
                     const MemoryAccessImmediate& imm, const Value& index,
                     Value* result) {}
  void LoadLane(FullDecoder* decoder, LoadType type, const Value& value,
                const Value& index, const MemoryAccessImmediate& imm,
                const uint8_t laneidx, Value* result) {}
  void StoreMem(FullDecoder* decoder, StoreType type,
                const MemoryAccessImmediate& imm, const Value& index,
                const Value& value) {}
  void StoreLane(FullDecoder* decoder, StoreType type,
                 const MemoryAccessImmediate& imm, const Value& index,
                 const Value& value, const uint8_t laneidx) {}
  void CurrentMemoryPages(FullDecoder* decoder, const MemoryIndexImmediate& imm,
                          Value* result) {}
  void MemoryGrow(FullDecoder* decoder, const MemoryIndexImmediate& imm,
                  const Value& value, Value* result) {}
  void CallDirect(FullDecoder* decoder, const CallFunctionImmediate& imm,
                  const Value args[], Value returns[]) {}
  void CallIndirect(FullDecoder* decoder, const Value& index,
                    const CallIndirectImmediate& imm, const Value args[],
                    Value returns[]) {}
  void CallRef(FullDecoder* decoder, const Value& func_ref,
               const FunctionSig* sig, const Value args[],
               const Value returns[]) {}
  void ReturnCallRef(FullDecoder* decoder, const Value& func_ref,
                     const FunctionSig* sig, const Value args[]) {}
  void ReturnCall(FullDecoder* decoder, const CallFunctionImmediate& imm,
                  const Value args[]) {}
  void ReturnCallIndirect(FullDecoder* decoder, const Value& index,
                          const CallIndirectImmediate& imm,
                          const Value args[]) {}
  void BrOnNull(FullDecoder* decoder, const Value& ref_object, uint32_t depth,
                bool pass_null_along_branch, Value* result_on_fallthrough) {}
  void BrOnNonNull(FullDecoder* decoder, const Value& ref_object, Value* result,
                   uint32_t depth, bool drop_null_on_fallthrough) {}
  void SimdOp(FullDecoder* decoder, WasmOpcode opcode, const Value args[],
              Value* result) {}
  void SimdLaneOp(FullDecoder* decoder, WasmOpcode opcode,
                  const SimdLaneImmediate& imm,
                  base::Vector<const Value> inputs, Value* result) {}
  void Simd8x16ShuffleOp(FullDecoder* decoder, const Simd128Immediate& imm,
                         const Value& input0, const Value& input1,
                         Value* result) {}
  void Throw(FullDecoder* decoder, const TagIndexImmediate& imm,
             const Value* args) {}
  void ThrowRef(FullDecoder* decoder, Value* value) {}
  void Rethrow(FullDecoder* decoder, Control* block) {}
  void CatchException(FullDecoder* decoder, const TagIndexImmediate& imm,
                      Control* block, base::Vector<Value> caught_values) {}
  void Delegate(FullDecoder* decoder, uint32_t depth, Control* block) {}
  void CatchAll(FullDecoder* decoder, Control* block) {}
  void ContNew(FullDecoder* decoder, const ContIndexImmediate& imm,
               const Value& func_ref, Value* result) {}
  void ContBind(FullDecoder* decoder, const ContIndexImmediate& orig_imm,
                Value input_cont, const Value args[],
                const ContIndexImmediate& new_imm, Value* result) {}
  void Resume(FullDecoder* decoder, const ContIndexImmediate& imm,
              base::Vector<HandlerCase> handlers, const Value args[],
              const Value returns[]) {}
  void ResumeThrow(FullDecoder* decoder, const ContIndexImmediate& cont_imm,
                   const TagIndexImmediate& exc_imm,
                   base::Vector<HandlerCase> handlers, const Value args[],
                   const Value returns[]) {}
  void Suspend(FullDecoder* decoder, const TagIndexImmediate& imm,
               const Value args[], const Value returns[]) {}
  void Switch(FullDecoder* decoder, const TagIndexImmediate& tag_imm,
              const ContIndexImmediate& con_imm, const Value& cont_ref,
              const Value args[], Value returns[]) {}
  void AtomicOp(FullDecoder* decoder, WasmOpcode opcode, const Value args[],
                const size_t argc, const MemoryAccessImmediate& imm,
                Value* result) {}
  void AtomicFence(FullDecoder* decoder) {}
  void MemoryInit(FullDecoder* decoder, const MemoryInitImmediate& imm,
                  const Value& dst, const Value& src, const Value& size) {}
  void DataDrop(FullDecoder* decoder, const IndexImmediate& imm) {}
  void MemoryCopy(FullDecoder* decoder, const MemoryCopyImmediate& imm,
                  const Value& dst, const Value& src, const Value& size) {}
  void MemoryFill(FullDecoder* decoder, const MemoryIndexImmediate& imm,
                  const Value& dst, const Value& value, const Value& size) {}
  void TableInit(FullDecoder* decoder, const TableInitImmediate& imm,
                 const Value& dst, const Value& src, const Value& size) {}
  void ElemDrop(FullDecoder* decoder, const IndexImmediate& imm) {}
  void TableCopy(FullDecoder* decoder, const TableCopyImmediate& imm,
                 const Value& dst, const Value& src, const Value& size) {}
  void TableGrow(FullDecoder* decoder, const IndexImmediate& imm,
                 const Value& value, const Value& delta, Value* result) {}
  void TableSize(FullDecoder* decoder, const IndexImmediate& imm,
                 Value* result) {}
  void TableFill(FullDecoder* decoder, const IndexImmediate& imm,
                 const Value& start, const Value& value, const Value& count) {}
  void StructGet(FullDecoder* decoder, const Value& struct_object,
                 const FieldImmediate& field, bool is_signed, Value* result) {}
  void StructSet(FullDecoder* decoder, const Value& struct_object,
                 const FieldImmediate& field, const Value& field_value) {}
  void ArrayGet(FullDecoder* decoder, const Value& array_obj,
                const ArrayIndexImmediate& imm, const Value& index,
                bool is_signed, Value* result) {}
  void ArraySet(FullDecoder* decoder, const Value& array_obj,
                const ArrayIndexImmediate& imm, const Value& index,
                const Value& value) {}
  void ArrayLen(FullDecoder* decoder, const Value& array_obj, Value* result) {}
  void ArrayCopy(FullDecoder* decoder, const Value& dst, const Value& dst_index,
                 const Value& src, const Value& src_index,
                 const ArrayIndexImmediate& src_imm, const Value& length) {}
  void ArrayFill(FullDecoder* decoder, const ArrayIndexImmediate& imm,
                 const Value& array, const Value& index, const Value& value,
                 const Value& length) {}
  void ArrayInitSegment(FullDecoder* decoder,
                        const ArrayIndexImmediate& array_imm,
                        const IndexImmediate& segment_imm, const Value& array,
                        const Value& array_index, const Value& segment_offset,
                        const Value& length) {}
  void I31GetS(FullDecoder* decoder, const Value& input, Value* result) {}
  void I31GetU(FullDecoder* decoder, const Value& input, Value* result) {}
  void RefGetDesc(FullDecoder* decoder, const Value& ref, Value* desc) {}
  void RefTest(FullDecoder* decoder, HeapType target_type, const Value& obj,
               Value* result, bool null_succeeds) {}
  void RefTestAbstract(FullDecoder* decoder, const Value& obj, HeapType type,
                       Value* result, bool null_succeeds) {}
  void RefCast(FullDecoder* decoder, const Value& obj, Value* result) {}
  void RefCastDesc(FullDecoder* decoder, const Value& obj, const Value& desc,
                   Value* result) {}
  void RefCastAbstract(FullDecoder* decoder, const Value& obj, HeapType type,
                       Value* result, bool null_succeeds) {}
  void AssertNullTypecheck(FullDecoder* decoder, const Value& obj,
                           Value* result) {}
  void AssertNotNullTypecheck(FullDecoder* decoder, const Value& obj,
                              Value* result) {}
  void BrOnCast(FullDecoder* decoder, HeapType target_type, const Value& obj,
                Value* result_on_branch, uint32_t depth, bool null_succeeds) {}
  void BrOnCastFail(FullDecoder* decoder, HeapType target_type,
                    const Value& obj, Value* result_on_fallthrough,
                    uint32_t depth, bool null_succeeds) {}
  void BrOnCastDesc(FullDecoder* decoder, HeapType target_type,
                    const Value& obj, const Value& desc,
                    Value* result_on_branch, uint32_t depth,
                    bool null_succeeds) {}
  void BrOnCastDescFail(FullDecoder* decoder, HeapType target_type,
                        const Value& obj, const Value& desc,
                        Value* result_on_fallthrough, uint32_t depth,
                        bool null_succeeds) {}
  void BrOnCastAbstract(FullDecoder* decoder, const Value& obj, HeapType type,
                        Value* result_on_branch, uint32_t depth,
                        bool null_succeeds) {}
  void BrOnCastFailAbstract(FullDecoder* decoder, const Value& obj,
                            HeapType type, Value* result_on_fallthrough,
                            uint32_t depth, bool null_succeeds) {}

  void StringNewWtf8(FullDecoder* decoder, const MemoryIndexImmediate& memory,
                     const unibrow::Utf8Variant variant, const Value& offset,
                     const Value& size, Value* result) {}
  void StringNewWtf8Array(FullDecoder* decoder,
                          const unibrow::Utf8Variant variant,
                          const Value& array, const Value& start,
                          const Value& end, Value* result) {}
  void StringNewWtf16(FullDecoder* decoder, const MemoryIndexImmediate& memory,
                      const Value& offset, const Value& size, Value* result) {}
  void StringNewWtf16Array(FullDecoder* decoder, const Value& array,
                           const Value& start, const Value& end,
                           Value* result) {}
  void StringMeasureWtf8(FullDecoder* decoder,
                         const unibrow::Utf8Variant variant, const Value& str,
                         Value* result) {}
  void StringMeasureWtf16(FullDecoder* decoder, const Value& str,
                          Value* result) {}
  void StringEncodeWtf8(FullDecoder* decoder,
                        const MemoryIndexImmediate& memory,
                        const unibrow::Utf8Variant variant, const Value& str,
                        const Value& address, Value* result) {}
  void StringEncodeWtf8Array(FullDecoder* decoder,
                             const unibrow::Utf8Variant variant,
                             const Value& str, const Value& array,
                             const Value& start, Value* result) {}
  void StringEncodeWtf16(FullDecoder* decoder,
                         const MemoryIndexImmediate& memory, const Value& str,
                         const Value& address, Value* result) {}
  void StringEncodeWtf16Array(FullDecoder* decoder, const Value& str,
                              const Value& array, const Value& start,
                              Value* result) {}
  void StringConcat(FullDecoder* decodert, const Value& head, const Value& tail,
                    Value* result) {}
  void StringEq(FullDecoder* decoder, const Value& a, const Value& b,
                Value* result) {}
  void StringIsUSVSequence(FullDecoder* decoder, const Value& str,
                           Value* result) {}
  void StringAsWtf8(FullDecoder* decoder, const Value& str, Value* result) {}
  void StringViewWtf8Advance(FullDecoder* decoder, const Value& view,
                             const Value& pos, const Value& bytes,
                             Value* result) {}
  void StringViewWtf8Encode(FullDecoder* decoder,
                            const MemoryIndexImmediate& memory,
                            const unibrow::Utf8Variant variant,
                            const Value& view, const Value& addr,
                            const Value& pos, const Value& bytes,
                            Value* next_pos, Value* bytes_written) {}
  void StringViewWtf8Slice(FullDecoder* decoder, const Value& view,
                           const Value& start, const Value& end,
                           Value* result) {}
  void StringAsWtf16(FullDecoder* decoder, const Value& str, Value* result) {}
  void StringViewWtf16GetCodeUnit(FullDecoder* decoder, const Value& view,
                                  const Value& pos, Value* result) {}
  void StringViewWtf16Encode(FullDecoder* decoder,
                             const MemoryIndexImmediate& memory,
                             const Value& view, const Value& addr,
                             const Value& pos, const Value& codeunits,
                             Value* result) {}
  void StringViewWtf16Slice(FullDecoder* decoder, const Value& view,
                            const Value& start, const Value& end,
                            Value* result) {}
  void StringAsIter(FullDecoder* decoder, const Value& str, Value* result) {}
  void StringViewIterNext(FullDecoder* decoder, const Value& view,
                          Value* result) {}
  void StringViewIterAdvance(FullDecoder* decoder, const Value& view,
                             const Value& codepoints, Value* result) {}
  void StringViewIterRewind(FullDecoder* decoder, const Value& view,
                            const Value& codepoints, Value* result) {}
  void StringViewIterSlice(FullDecoder* decoder, const Value& view,
                           const Value& codepoints, Value* result) {}
  void StringCompare(FullDecoder* decoder, const Value& lhs, const Value& rhs,
                     Value* result) {}
  void StringFromCodePoint(FullDecoder* decoder, const Value& code_point,
                           Value* result) {}
  void StringHash(FullDecoder* decoder, const Value& string, Value* result) {}

 private:
  void StartNewBlock(FullDecoder* decoder);
  void EndCurrentBlock(FullDecoder* decoder);

  int current_basic_block_ = -1;
  int current_basic_block_start_pos_;
  bool at_block_end_ = false;
  std::vector<WasmCodeRange> basic_block_ranges_;
};

}  // namespace v8::internal::wasm

#endif  // V8_WASM_BASIC_BLOCK_CALCULATOR_H_
