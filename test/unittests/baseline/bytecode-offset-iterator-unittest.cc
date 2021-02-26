// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/baseline/bytecode-offset-iterator.h"

#include "src/baseline/baseline-compiler.h"
#include "src/init/v8.h"
#include "src/interpreter/bytecode-array-builder.h"
#include "src/numbers/hash-seed-inl.h"
#include "src/objects/objects-inl.h"
#include "src/objects/smi.h"
#include "test/unittests/interpreter/bytecode-utils.h"
#include "test/unittests/test-helpers.h"
#include "test/unittests/test-utils.h"

namespace v8 {
namespace internal {
namespace baseline {

class BytecodeOffsetIteratorTest : public TestWithIsolateAndZone {
 public:
  BytecodeOffsetIteratorTest() = default;
  ~BytecodeOffsetIteratorTest() override = default;
};

TEST_F(BytecodeOffsetIteratorTest, IteratesBytecodeOffsets) {
  // Use a builder to create an array with containing multiple bytecodes
  // with 0, 1 and 2 operands.
  FeedbackVectorSpec feedback_spec(zone());
  interpreter::BytecodeArrayBuilder builder(zone(), 3, 17, &feedback_spec);
  AstValueFactory ast_factory(zone(), isolate()->ast_string_constants(),
                              HashSeed(isolate()));
  double heap_num_0 = 2.718;
  double heap_num_1 = 2.0 * Smi::kMaxValue;
  Smi zero = Smi::zero();
  Smi smi_0 = Smi::FromInt(64);
  Smi smi_1 = Smi::FromInt(-65536);
  interpreter::Register reg_0(0);
  interpreter::Register reg_16(16);  // Something not eligible for short Star.
  interpreter::RegisterList pair =
      interpreter::BytecodeUtils::NewRegisterList(0, 2);
  interpreter::RegisterList triple =
      interpreter::BytecodeUtils::NewRegisterList(0, 3);
  interpreter::Register param =
      interpreter::Register::FromParameterIndex(2, builder.parameter_count());
  const AstRawString* name = ast_factory.GetOneByteString("abc");
  // uint32_t name_index = 2;
  uint32_t load_feedback_slot = feedback_spec.AddLoadICSlot().ToInt();
  uint32_t forin_feedback_slot = feedback_spec.AddForInSlot().ToInt();
  uint32_t load_global_feedback_slot =
      feedback_spec.AddLoadGlobalICSlot(TypeofMode::NOT_INSIDE_TYPEOF).ToInt();

  builder.LoadLiteral(heap_num_0)
      .StoreAccumulatorInRegister(reg_0)
      .LoadLiteral(heap_num_1)
      .StoreAccumulatorInRegister(reg_0)
      .LoadLiteral(zero)
      .StoreAccumulatorInRegister(reg_0)
      .LoadLiteral(smi_0)
      .StoreAccumulatorInRegister(reg_0)
      .LoadLiteral(smi_1)
      .StoreAccumulatorInRegister(reg_16)
      .LoadAccumulatorWithRegister(reg_0)
      .BinaryOperation(Token::Value::ADD, reg_0, 2)
      .StoreAccumulatorInRegister(reg_16)
      .LoadNamedProperty(reg_16, name, load_feedback_slot)
      .BinaryOperation(Token::Value::ADD, reg_0, 3)
      .StoreAccumulatorInRegister(param)
      .CallRuntimeForPair(Runtime::kLoadLookupSlotForCall, param, pair)
      .ForInPrepare(triple, forin_feedback_slot)
      .CallRuntime(Runtime::kLoadIC_Miss, reg_0)
      .Debugger()
      .LoadGlobal(name, load_global_feedback_slot,
                  TypeofMode::NOT_INSIDE_TYPEOF)
      .Return();

  ast_factory.Internalize(isolate());
  Handle<BytecodeArray> bytecode = builder.ToBytecodeArray(isolate());

  // Assign dummy PCs to each bytecode
  BytecodeOffsetTableBuilder offset_builder;
  offset_builder.AddPosition(0x00);
  constexpr int DUMMY_CODE_LENGTH = 0x10;
  int i = 0;
  for (interpreter::BytecodeArrayIterator bytecode_iterator(bytecode);
       !bytecode_iterator.done(); bytecode_iterator.Advance(), ++i) {
    offset_builder.AddPosition((i + 1) * DUMMY_CODE_LENGTH);
  }

  Handle<ByteArray> bytecode_offsets =
      offset_builder.ToBytecodeOffsetTable(isolate());

  // Iterate over bytecodes, making sure we have offsets for each.
  BytecodeOffsetIterator iterator(bytecode_offsets, bytecode);

  Address pc_address = 0x00;
  i = 0;
  for (interpreter::BytecodeArrayIterator bytecode_iterator(bytecode);
       !bytecode_iterator.done(); bytecode_iterator.Advance()) {
    EXPECT_EQ(iterator.current_bytecode_offset(),
              bytecode_iterator.current_offset());
    EXPECT_EQ(iterator.current_pc_start(), pc_address);
    pc_address += DUMMY_CODE_LENGTH;
    EXPECT_EQ(iterator.current_pc_end(), pc_address);
    // Check that we map every address to this bytecode correctly.
    // The start address is exclusive and the end address inclusive.
    for (Address pc = iterator.current_pc_start() + 1;
         pc <= iterator.current_pc_end(); ++pc) {
      BytecodeOffsetIterator pc_lookup(bytecode_offsets, bytecode);
      pc_lookup.AdvanceToPC(pc);
      CHECK_EQ(pc_lookup.current_bytecode_offset(),
               bytecode_iterator.current_offset());
    }
    CHECK(!iterator.done());
    iterator.Advance();
  }
  CHECK(iterator.done());
}

}  // namespace baseline
}  // namespace internal
}  // namespace v8
