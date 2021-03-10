// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/csa-load-elimination.h"

#include "src/compiler/graph-reducer.h"
#include "src/compiler/js-graph.h"
#include "src/compiler/node.h"
#include "src/compiler/simplified-operator.h"
#include "test/unittests/compiler/graph-reducer-unittest.h"
#include "test/unittests/compiler/graph-unittest.h"
#include "test/unittests/compiler/node-test-utils.h"
#include "testing/gmock-support.h"

using testing::_;
using testing::StrictMock;

namespace v8 {
namespace internal {
namespace compiler {

class CsaLoadEliminationTest : public GraphTest {
 public:
  CsaLoadEliminationTest()
      : GraphTest(3),
        simplified_(zone()),
        machine_(zone()),
        jsgraph_(isolate(), graph(), common(), nullptr, simplified(),
                 machine()),
        reducer_(zone(), graph(), tick_counter(), broker()),
        csa_(reducer(), jsgraph(), zone()) {
    reducer()->AddReducer(csa());
  }

  ~CsaLoadEliminationTest() override = default;

 protected:
  JSGraph* jsgraph() { return &jsgraph_; }
  SimplifiedOperatorBuilder* simplified() { return &simplified_; }
  MachineOperatorBuilder* machine() { return &machine_; }
  CsaLoadElimination* csa() { return &csa_; }
  GraphReducer* reducer() { return &reducer_; }

 private:
  SimplifiedOperatorBuilder simplified_;
  MachineOperatorBuilder machine_;
  JSGraph jsgraph_;
  GraphReducer reducer_;
  CsaLoadElimination csa_;
};

#define SETUP_SIMPLE_TEST(store_type, load_type)                             \
  Node* object = graph()->NewNode(common()->Parameter(0), graph()->start()); \
  Node* offset = graph()->NewNode(common()->Int32Constant(5));               \
  Node* value = graph()->NewNode(common()->Parameter(1), graph()->start());  \
  Node* control = graph()->start();                                          \
                                                                             \
  ObjectAccess store_access(MachineType::store_type(), kNoWriteBarrier);     \
  ObjectAccess load_access(MachineType::load_type(), kNoWriteBarrier);       \
                                                                             \
  Node* store =                                                              \
      graph()->NewNode(simplified()->StoreToObject(store_access), object,    \
                       offset, value, graph()->start(), control);            \
                                                                             \
  Node* load = graph()->NewNode(simplified()->LoadFromObject(load_access),   \
                                object, offset, store, control);             \
                                                                             \
  Node* ret = graph()->NewNode(common()->Return(0), load, load, control);    \
                                                                             \
  graph()->end()->InsertInput(zone(), 0, ret);                               \
                                                                             \
  reducer()->ReduceGraph();

TEST_F(CsaLoadEliminationTest, Simple_Int32) {
  SETUP_SIMPLE_TEST(Int32, Int32)

  EXPECT_EQ(ret->InputAt(0)->opcode(), IrOpcode::kParameter);
}

TEST_F(CsaLoadEliminationTest, Simple_Int64) {
  SETUP_SIMPLE_TEST(Int64, Int64)

  EXPECT_EQ(ret->InputAt(0)->opcode(), IrOpcode::kParameter);
}

TEST_F(CsaLoadEliminationTest, Simple_Int64_to_Int32) {
  SETUP_SIMPLE_TEST(Int64, Int32)

  EXPECT_EQ(ret->InputAt(0)->opcode(), IrOpcode::kTruncateInt64ToInt32);
}

TEST_F(CsaLoadEliminationTest, Simple_Int16_to_Int16) {
  SETUP_SIMPLE_TEST(Int16, Int16)

  EXPECT_EQ(ret->InputAt(0)->opcode(), IrOpcode::kWord32Sar);
}

TEST_F(CsaLoadEliminationTest, Simple_Int16_to_Uint8) {
  SETUP_SIMPLE_TEST(Int16, Uint8)

  EXPECT_EQ(ret->InputAt(0)->opcode(), IrOpcode::kWord32And);
}

TEST_F(CsaLoadEliminationTest, Simple_Int8_to_Uint16) {
  SETUP_SIMPLE_TEST(Int8, Uint16)

  EXPECT_EQ(ret->InputAt(0)->opcode(), IrOpcode::kLoadFromObject);
}

TEST_F(CsaLoadEliminationTest, Simple_Int8_to_Uint64) {
  SETUP_SIMPLE_TEST(Int8, Uint64)

  EXPECT_EQ(ret->InputAt(0)->opcode(), IrOpcode::kLoadFromObject);
}

TEST_F(CsaLoadEliminationTest, Simple_Int32_to_Int64) {
  SETUP_SIMPLE_TEST(Int32, Int64)

  EXPECT_EQ(ret->InputAt(0)->opcode(), IrOpcode::kLoadFromObject);
}

#undef SETUP_SIMPLE_TEST

}  // namespace compiler
}  // namespace internal
}  // namespace v8
