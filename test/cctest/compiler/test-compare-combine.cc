// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/objects-inl.h"
#include "test/cctest/cctest.h"
#include "test/cctest/compiler/codegen-tester.h"
#include "test/common/value-helper.h"

namespace v8::internal::compiler {

namespace {

constexpr IrOpcode::Value kLogicOpcodes[] = {IrOpcode::kWord32And,
                                             IrOpcode::kWord32Or};
const Operator* GetLogicOperator(IrOpcode::Value opcode,
                                 RawMachineAssemblerTester<uint32_t>& m) {
  switch (opcode) {
    default:
      UNREACHABLE();
    case IrOpcode::kWord32And:
      return m.machine()->Word32And();
    case IrOpcode::kWord32Or:
      return m.machine()->Word32Or();
  }
}

constexpr std::array kInt32CmpOpcodes = {
    IrOpcode::kWord32Equal, IrOpcode::kInt32LessThan,
    IrOpcode::kInt32LessThanOrEqual, IrOpcode::kUint32LessThan,
    IrOpcode::kUint32LessThanOrEqual};
#if V8_TARGET_ARCH_64_BIT
constexpr std::array kInt64CmpOpcodes = {
    IrOpcode::kWord64Equal, IrOpcode::kInt64LessThan,
    IrOpcode::kInt64LessThanOrEqual, IrOpcode::kUint64LessThan,
    IrOpcode::kUint64LessThanOrEqual};
#endif
const Operator* GetCompareOperator(IrOpcode::Value opcode,
                                   RawMachineAssemblerTester<uint32_t>& m) {
  switch (opcode) {
    default:
      UNREACHABLE();
    case IrOpcode::kWord32Equal:
      return m.machine()->Word32Equal();
    case IrOpcode::kInt32LessThan:
      return m.machine()->Int32LessThan();
    case IrOpcode::kInt32LessThanOrEqual:
      return m.machine()->Int32LessThanOrEqual();
    case IrOpcode::kUint32LessThan:
      return m.machine()->Uint32LessThan();
    case IrOpcode::kUint32LessThanOrEqual:
      return m.machine()->Uint32LessThanOrEqual();
    case IrOpcode::kWord64Equal:
      return m.machine()->Word64Equal();
    case IrOpcode::kInt64LessThan:
      return m.machine()->Int64LessThan();
    case IrOpcode::kInt64LessThanOrEqual:
      return m.machine()->Int64LessThanOrEqual();
    case IrOpcode::kUint64LessThan:
      return m.machine()->Uint64LessThan();
    case IrOpcode::kUint64LessThanOrEqual:
      return m.machine()->Uint64LessThanOrEqual();
  }
}

Node* BuildNot(RawMachineAssemblerTester<uint32_t>& m, Node* node) {
  return m.AddNode(m.machine()->Word32Equal(), node, m.Int32Constant(0));
}

enum GraphShape { kBalanced, kUnbalanced };
enum InvertPattern { kNoInvert, kInvertCompare, kInvertLogic };
enum BranchPattern { kNone, kDirect, kEqualZero, kNotEqualZero };

constexpr GraphShape kGraphShapes[] = {kBalanced, kUnbalanced};
constexpr InvertPattern kInvertPatterns[] = {kNoInvert, kInvertCompare,
                                             kInvertLogic};
constexpr BranchPattern kBranchPatterns[] = {kNone, kDirect, kEqualZero,
                                             kNotEqualZero};

// kBalanced - kNoInvert
// a       b    c       d    a        b   c       d
// |       |    |       |    |        |   |       |
// |       |    |       |    |        |   |       |
// -> cmp <-    -> cmp <-    -> cmp <-    -> cmp <-
//     |            |            |            |
//     --> logic <--             --> logic <--
//           |                         |
//           ---------> logic <--------
//

// kBalanced - kInvertCompare
// a       b    c       d    a        b   c       d
// |       |    |       |    |        |   |       |
// |       |    |       |    |        |   |       |
// -> cmp <-    -> cmp <-    -> cmp <-    -> cmp <-
//     |            |            |            |
//    not           |           not           |
//     |            |            |            |
//     --> logic <--             --> logic <--
//           |                         |
//           |                         |
//           ---------> logic <--------

// kBalanced - kInvertLogic
// a       b    c       d    a        b   c       d
// |       |    |       |    |        |   |       |
// |       |    |       |    |        |   |       |
// -> cmp <-    -> cmp <-    -> cmp <-    -> cmp <-
//     |            |            |            |
//     --> logic <--             --> logic <--
//           |                         |
//          not                        |
//           ---------> logic <--------

// kUnbalanced - kNoInvert
// a       b    c       d    a        b   c       d
// |       |    |       |    |        |   |       |
// |       |    |       |    |        |   |       |
// -> cmp <-    -> cmp <-    -> cmp <-    -> cmp <-
//     |            |            |            |
//     --> logic <--             |            |
//           |                   |            |
//            --------> logic <--             |
//                        |                   |
//                         -----> logic <-----

// kUnbalanced - kInvertCompare
// a       b    c       d    a        b   c       d
// |       |    |       |    |        |   |       |
// |       |    |       |    |        |   |       |
// -> cmp <-    -> cmp <-    -> cmp <-    -> cmp <-
//     |            |            |            |
//    not           |           not           |
//     |            |            |            |
//     --> logic <--             |            |
//           |                   |            |
//            --------> logic <--             |
//                        |                   |
//                         -----> logic <-----

// kUnbalanced - kInvertLogic
// a       b    c       d    a        b   c       d
// |       |    |       |    |        |   |       |
// |       |    |       |    |        |   |       |
// -> cmp <-    -> cmp <-    -> cmp <-    -> cmp <-
//     |            |            |            |
//     --> logic <--             |            |
//           |                   |            |
//          not                  |            |
//            --------> logic <--             |
//                        |                   |
//                       not                  |
//                        |                   |
//                         -----> logic <-----

template <uint32_t NumLogic, typename CompareType>
class CombineCompares {
  static constexpr uint32_t NumCompares = NumLogic + 1;
  static constexpr uint32_t NumInputs = 4;
  static_assert(NumLogic > 0);

  // a       b    c       d    a        b       NumInputs == 4
  // |       |    |       |    |        |
  // |       |    |       |    |        |
  // -> cmp <-    -> cmp <-    -> cmp <-        NumCompares == 3
  //     |            |            |
  //     --> logic <--             |            ---------
  //           |                   |            NumLogic == 2
  //           ------> logic <-----             ---------

 public:
  CombineCompares(RawMachineAssemblerTester<uint32_t>& m, GraphShape shape,
                  InvertPattern invert_pattern, BranchPattern branch_pattern,
                  std::array<IrOpcode::Value, NumLogic> logic_ops,
                  std::array<IrOpcode::Value, NumCompares> compare_ops)
      : m_(m),
        graph_shape_(shape),
        invert_pattern_(invert_pattern),
        branch_pattern_(branch_pattern),
        logic_ops_(logic_ops),
        compare_ops_(compare_ops) {}

  void GenerateReturn(Node* combine) {
    if (branch_pattern() == kNone) {
      m().Return(combine);
    } else {
      if (branch_pattern() == kDirect) {
        m().Branch(combine, blocka(), blockb());
      } else if (branch_pattern() == kEqualZero) {
        m().Branch(m().Word32Equal(combine, m().Int32Constant(0)), blocka(),
                   blockb());
      } else {
        m().Branch(m().Word32NotEqual(combine, m().Int32Constant(0)), blocka(),
                   blockb());
      }
      m().Bind(blocka());
      m().Return(m().Int32Constant(1));
      m().Bind(blockb());
      m().Return(m().Int32Constant(0));
    }
  }

  void BuildGraph(std::array<Node*, NumInputs>& inputs) {
    std::array<Node*, NumCompares> compares;

    for (unsigned i = 0; i < NumCompares; ++i) {
      Node* a = inputs.at((2 * i) % NumInputs);
      Node* b = inputs.at((2 * i + 1) % NumInputs);
      const Operator* op = GetCompareOperator(CompareOpcode(i), m());
      // When invert_pattern == kInvertCompare, invert every other compare,
      // starting with the first.
      if (invert_pattern() == kInvertCompare && (i % 1)) {
        compares[i] = BuildNot(m(), m().AddNode(op, a, b));
      } else {
        compares[i] = m().AddNode(op, a, b);
      }
    }

    Node* first_combine = m().AddNode(GetLogicOperator(LogicOpcode(0), m()),
                                      compares[0], compares[1]);
    if (NumLogic == 1) {
      return GenerateReturn(first_combine);
    }

    if (graph_shape() == kUnbalanced) {
      Node* combine = first_combine;
      for (unsigned i = 1; i < NumLogic; ++i) {
        // When invert_pattern == kInvertLogic, invert every other logic
        // operation, beginning with the first.
        if (invert_pattern() == kInvertLogic && (i % 1)) {
          combine = BuildNot(m(), combine);
        }
        combine = m().AddNode(GetLogicOperator(LogicOpcode(i), m()),
                              compares.at(i + 1), combine);
      }
      return GenerateReturn(combine);
    } else {
      constexpr uint32_t NumFirstLayerLogic = NumCompares / 2;
      std::array<Node*, NumFirstLayerLogic> first_layer_logic{first_combine};
      for (unsigned i = 1; i < NumFirstLayerLogic; ++i) {
        first_layer_logic[i] =
            m().AddNode(GetLogicOperator(LogicOpcode(i), m()),
                        compares.at(2 * i), compares.at(2 * i + 1));
      }
      Node* combine = first_combine;
      for (unsigned i = 0; i < NumLogic - NumFirstLayerLogic; ++i) {
        uint32_t logic_idx = NumFirstLayerLogic + i;
        Node* logic_node = first_layer_logic.at(i);
        // When invert_pattern == kInvertLogic, invert every other first layer
        // logic operation, beginning with the first.
        if (invert_pattern() == kInvertLogic && (i % 1)) {
          logic_node = BuildNot(m(), logic_node);
        }
        combine = m().AddNode(GetLogicOperator(LogicOpcode(logic_idx), m()),
                              logic_node, combine);
      }
      GenerateReturn(combine);
    }
  }

  uint32_t ExpectedReturn(uint32_t combine) const {
    if (branch_pattern() == kNone) {
      return combine;
    } else if (branch_pattern() == kDirect) {
      return combine == 0 ? 0 : 1;
    } else if (branch_pattern() == kEqualZero) {
      return combine == 0 ? 1 : 0;
    } else {
      return combine != 0 ? 1 : 0;
    }
  }

  uint32_t Expected(std::array<CompareType, NumInputs>& inputs) {
    std::array<uint32_t, NumCompares> compare_results;
    for (unsigned i = 0; i < NumCompares; ++i) {
      CompareType cmp_lhs = inputs.at((2 * i) % NumInputs);
      CompareType cmp_rhs = inputs.at((2 * i + 1) % NumInputs);
      CompareWrapper cmpw = CompareWrapper(CompareOpcode(i));
      uint32_t cmp_res = EvalCompare(cmpw, cmp_lhs, cmp_rhs);
      // When invert_pattern == kInvertCompare, invert every other compare,
      // starting with the first.
      if (invert_pattern() == kInvertCompare && (i % 1)) {
        compare_results[i] = !cmp_res;
      } else {
        compare_results[i] = cmp_res;
      }
    }

    auto logicw = IntBinopWrapper<uint32_t>(LogicOpcode(0));
    uint32_t first_combine =
        logicw.eval(compare_results[0], compare_results[1]);
    if (NumLogic == 1) {
      return ExpectedReturn(first_combine);
    }

    if (graph_shape() == kUnbalanced) {
      uint32_t combine = first_combine;
      for (unsigned i = 1; i < NumLogic; ++i) {
        // When invert_pattern == kInvertLogic, invert every other logic
        // operation, beginning with the first.
        if (invert_pattern() == kInvertLogic && (i % 1)) {
          combine = !combine;
        }
        logicw = IntBinopWrapper<uint32_t>(LogicOpcode(i));
        combine = logicw.eval(compare_results.at(i + 1), combine);
      }
      return ExpectedReturn(combine);
    } else {
      constexpr uint32_t NumFirstLayerLogic = NumCompares / 2;
      std::array<uint32_t, NumFirstLayerLogic> first_layer_logic{first_combine};
      for (unsigned i = 1; i < NumFirstLayerLogic; ++i) {
        logicw = IntBinopWrapper<uint32_t>(LogicOpcode(i));
        first_layer_logic[i] = logicw.eval(compare_results.at(2 * i),
                                           compare_results.at(2 * i + 1));
      }
      uint32_t combine = first_combine;
      for (unsigned i = 0; i < NumLogic - NumFirstLayerLogic; ++i) {
        uint32_t logic_idx = NumFirstLayerLogic + i;
        uint32_t logic_res = first_layer_logic.at(i);
        // When invert_pattern == kInvertLogic, invert every other first layer
        // logic operation, beginning with the first.
        if (invert_pattern() == kInvertLogic && (i % 1)) {
          logic_res = !logic_res;
        }
        logicw = IntBinopWrapper<uint32_t>(LogicOpcode(logic_idx));
        combine = logicw.eval(logic_res, combine);
      }
      return ExpectedReturn(combine);
    }
  }

  virtual uint32_t EvalCompare(CompareWrapper& cmpw, CompareType lhs,
                               CompareType rhs) const = 0;
  virtual Node* Zero() const = 0;
  virtual Node* One() const = 0;
  virtual Node* ThirtyTwo() const = 0;

  RawMachineAssemblerTester<uint32_t>& m() const { return m_; }
  GraphShape graph_shape() const { return graph_shape_; }
  InvertPattern invert_pattern() const { return invert_pattern_; }
  BranchPattern branch_pattern() const { return branch_pattern_; }
  IrOpcode::Value LogicOpcode(uint32_t i) const { return logic_ops_.at(i); }
  IrOpcode::Value CompareOpcode(uint32_t i) const { return compare_ops_.at(i); }
  RawMachineLabel* blocka() { return &blocka_; }
  RawMachineLabel* blockb() { return &blockb_; }

 private:
  RawMachineAssemblerTester<uint32_t>& m_;
  GraphShape graph_shape_;
  InvertPattern invert_pattern_;
  BranchPattern branch_pattern_;
  RawMachineLabel blocka_;
  RawMachineLabel blockb_;
  std::array<IrOpcode::Value, NumLogic> logic_ops_;
  std::array<IrOpcode::Value, NumCompares> compare_ops_;
};

template <uint32_t NumLogic>
class CombineCompareWord32 : public CombineCompares<NumLogic, uint32_t> {
 public:
  using CombineCompares<NumLogic, uint32_t>::CombineCompares;
  uint32_t EvalCompare(CompareWrapper& cmpw, uint32_t lhs,
                       uint32_t rhs) const override {
    return cmpw.Int32Compare(lhs, rhs);
  }
  Node* Zero() const override { return this->m().Int32Constant(0); }
  Node* One() const override { return this->m().Int32Constant(1); }
  Node* ThirtyTwo() const override { return this->m().Int32Constant(32); }
};

template <uint32_t NumLogic>
class CombineCompareWord64 : public CombineCompares<NumLogic, uint64_t> {
 public:
  using CombineCompares<NumLogic, uint64_t>::CombineCompares;
  uint32_t EvalCompare(CompareWrapper& cmpw, uint64_t lhs,
                       uint64_t rhs) const override {
    return cmpw.Int64Compare(lhs, rhs);
  }
  Node* Zero() const override { return this->m().Int64Constant(0); }
  Node* One() const override { return this->m().Int64Constant(1); }
  Node* ThirtyTwo() const override { return this->m().Int64Constant(32); }
};

template <typename Combiner, typename InputType>
void CombineCompareLogic1(const std::array<IrOpcode::Value, 5>& cmp_opcodes,
                          MachineType (*input_type)(void),
                          const base::Vector<const InputType>& input_vector) {
  for (auto cmp0 : cmp_opcodes) {
    for (auto cmp1 : cmp_opcodes) {
      for (auto logic : kLogicOpcodes) {
        for (auto shape : kGraphShapes) {
          for (auto invert_pattern : kInvertPatterns) {
            for (auto branch_pattern : kBranchPatterns) {
              RawMachineAssemblerTester<uint32_t> m(input_type(), input_type(),
                                                    input_type(), input_type());
              std::array logic_ops = {logic};
              std::array compare_ops = {cmp0, cmp1};
              Combiner gen(m, shape, invert_pattern, branch_pattern, logic_ops,
                           compare_ops);
              std::array inputs = {
                  m.Parameter(0),
                  m.Parameter(1),
                  m.Parameter(2),
                  m.Parameter(3),
              };
              gen.BuildGraph(inputs);

              for (auto a : input_vector) {
                for (auto b : input_vector) {
                  std::array<InputType, 4> inputs{a, b, b, a};
                  uint32_t expected = gen.Expected(inputs);
                  uint32_t actual = m.Call(a, b, b, a);
                  CHECK_EQ(expected, actual);
                }
              }
            }
          }
        }
      }
    }
  }
}
TEST(CombineCompareWord32Logic1) {
  CombineCompareLogic1<CombineCompareWord32<1>, uint32_t>(
      kInt32CmpOpcodes, MachineType::Uint32, ValueHelper::uint32_vector());
}
#if V8_TARGET_ARCH_64_BIT
TEST(CombineCompareWord64Logic1) {
  CombineCompareLogic1<CombineCompareWord64<1>, uint64_t>(
      kInt64CmpOpcodes, MachineType::Uint64, ValueHelper::uint64_vector());
}
#endif

template <typename Combiner, typename InputType>
void CombineCompareLogic2(const std::array<IrOpcode::Value, 5>& cmp_opcodes,
                          MachineType (*input_type)(void),
                          const base::Vector<const InputType>& input_vector) {
  constexpr GraphShape shape = kUnbalanced;
  constexpr BranchPattern branch_pattern = kNone;
  auto cmp0 = cmp_opcodes[3];
  auto cmp1 = cmp_opcodes[2];
  auto cmp2 = cmp_opcodes[1];
  std::array compare_ops = {cmp0, cmp1, cmp2};
  for (auto logic0 : kLogicOpcodes) {
    for (auto logic1 : kLogicOpcodes) {
      for (auto invert_pattern : kInvertPatterns) {
        RawMachineAssemblerTester<uint32_t> m(input_type(), input_type(),
                                              input_type(), input_type());
        std::array logic_ops = {logic0, logic1};
        Combiner gen(m, shape, invert_pattern, branch_pattern, logic_ops,
                     compare_ops);
        std::array inputs = {
            m.Parameter(0),
            m.Parameter(1),
            m.Parameter(2),
            m.Parameter(3),
        };
        gen.BuildGraph(inputs);

        for (auto a : input_vector) {
          for (auto b : input_vector) {
            std::array<InputType, 4> inputs{a, b, b, a};
            uint32_t expected = gen.Expected(inputs);
            uint32_t actual = m.Call(a, b, b, a);
            CHECK_EQ(expected, actual);
          }
        }
      }
    }
  }
}
TEST(CombineCompareWord32Logic2) {
  CombineCompareLogic2<CombineCompareWord32<2>, uint32_t>(
      kInt32CmpOpcodes, MachineType::Uint32, ValueHelper::uint32_vector());
}
#if V8_TARGET_ARCH_64_BIT
TEST(CombineCompareWord64Logic2) {
  CombineCompareLogic2<CombineCompareWord64<2>, uint64_t>(
      kInt64CmpOpcodes, MachineType::Uint64, ValueHelper::uint64_vector());
}
#endif

template <typename Combiner, typename InputType>
void CombineCompareLogic3Zero(
    const std::array<IrOpcode::Value, 5>& cmp_opcodes,
    MachineType (*input_type)(void),
    const base::Vector<const InputType>& input_vector) {
  constexpr BranchPattern branch_pattern = kNone;
  auto cmp0 = cmp_opcodes[0];
  auto cmp1 = cmp_opcodes[1];
  auto cmp2 = cmp_opcodes[2];
  auto cmp3 = cmp_opcodes[3];
  std::array compare_ops = {cmp0, cmp1, cmp2, cmp3};
  for (auto logic0 : kLogicOpcodes) {
    for (auto logic1 : kLogicOpcodes) {
      for (auto logic2 : kLogicOpcodes) {
        for (auto shape : kGraphShapes) {
          for (auto invert_pattern : kInvertPatterns) {
            RawMachineAssemblerTester<uint32_t> m(input_type(), input_type(),
                                                  input_type(), input_type());
            std::array logic_ops = {logic0, logic1, logic2};
            Combiner gen(m, shape, invert_pattern, branch_pattern, logic_ops,
                         compare_ops);
            std::array inputs = {
                m.Parameter(0),
                m.Parameter(1),
                gen.Zero(),
                m.Parameter(3),
            };
            gen.BuildGraph(inputs);

            for (auto a : input_vector) {
              for (auto b : input_vector) {
                std::array<InputType, 4> inputs{a, b, 0, a};
                uint32_t expected = gen.Expected(inputs);
                uint32_t actual = m.Call(a, b, b, a);
                CHECK_EQ(expected, actual);
              }
            }
          }
        }
      }
    }
  }
}
TEST(CombineCompareWord32Logic3Zero) {
  CombineCompareLogic3Zero<CombineCompareWord32<3>, uint32_t>(
      kInt32CmpOpcodes, MachineType::Uint32, ValueHelper::uint32_vector());
}
#if V8_TARGET_ARCH_64_BIT
TEST(CombineCompareWord64Logic3Zero) {
  CombineCompareLogic3Zero<CombineCompareWord64<3>, uint64_t>(
      kInt64CmpOpcodes, MachineType::Uint64, ValueHelper::uint64_vector());
}
#endif

template <typename Combiner, typename InputType>
void CombineCompareLogic3One(
    const std::array<IrOpcode::Value, 5>& cmp_opcodes,
    MachineType (*input_type)(void),
    const base::Vector<const InputType>& input_vector) {
  constexpr BranchPattern branch_pattern = kNone;
  auto cmp0 = cmp_opcodes[4];
  auto cmp1 = cmp_opcodes[1];
  auto cmp2 = cmp_opcodes[2];
  auto cmp3 = cmp_opcodes[0];
  std::array compare_ops = {cmp0, cmp1, cmp2, cmp3};
  for (auto logic0 : kLogicOpcodes) {
    for (auto logic1 : kLogicOpcodes) {
      for (auto logic2 : kLogicOpcodes) {
        for (auto shape : kGraphShapes) {
          for (auto invert_pattern : kInvertPatterns) {
            RawMachineAssemblerTester<uint32_t> m(input_type(), input_type(),
                                                  input_type(), input_type());
            std::array logic_ops = {logic0, logic1, logic2};
            Combiner gen(m, shape, invert_pattern, branch_pattern, logic_ops,
                         compare_ops);
            std::array inputs = {
                gen.One(),
                m.Parameter(1),
                m.Parameter(2),
                m.Parameter(3),
            };
            gen.BuildGraph(inputs);

            for (auto a : input_vector) {
              for (auto b : input_vector) {
                std::array<InputType, 4> inputs{1, b, b, a};
                uint32_t expected = gen.Expected(inputs);
                uint32_t actual = m.Call(a, b, b, a);
                CHECK_EQ(expected, actual);
              }
            }
          }
        }
      }
    }
  }
}
TEST(CombineCompareWord32Logic3One) {
  CombineCompareLogic3One<CombineCompareWord32<3>, uint32_t>(
      kInt32CmpOpcodes, MachineType::Uint32, ValueHelper::uint32_vector());
}
#if V8_TARGET_ARCH_64_BIT
TEST(CombineCompareWord64Logic3One) {
  CombineCompareLogic3One<CombineCompareWord64<3>, uint64_t>(
      kInt64CmpOpcodes, MachineType::Uint64, ValueHelper::uint64_vector());
}
#endif

template <typename Combiner, typename InputType>
void CombineCompareLogic3ThirtyTwo(
    const std::array<IrOpcode::Value, 5>& cmp_opcodes,
    MachineType (*input_type)(void),
    const base::Vector<const InputType>& input_vector) {
  constexpr BranchPattern branch_pattern = kNone;
  auto cmp0 = cmp_opcodes[0];
  auto cmp1 = cmp_opcodes[3];
  auto cmp2 = cmp_opcodes[2];
  auto cmp3 = cmp_opcodes[4];
  std::array compare_ops = {cmp0, cmp1, cmp2, cmp3};
  for (auto logic0 : kLogicOpcodes) {
    for (auto logic1 : kLogicOpcodes) {
      for (auto logic2 : kLogicOpcodes) {
        for (auto shape : kGraphShapes) {
          for (auto invert_pattern : kInvertPatterns) {
            RawMachineAssemblerTester<uint32_t> m(input_type(), input_type(),
                                                  input_type(), input_type());
            std::array logic_ops = {logic0, logic1, logic2};
            Combiner gen(m, shape, invert_pattern, branch_pattern, logic_ops,
                         compare_ops);
            std::array inputs = {
                m.Parameter(0),
                gen.ThirtyTwo(),
                m.Parameter(2),
                m.Parameter(3),
            };
            gen.BuildGraph(inputs);

            for (auto a : input_vector) {
              for (auto b : input_vector) {
                std::array<InputType, 4> inputs{a, 32, b, a};
                uint32_t expected = gen.Expected(inputs);
                uint32_t actual = m.Call(a, b, b, a);
                CHECK_EQ(expected, actual);
              }
            }
          }
        }
      }
    }
  }
}
TEST(CombineCompareWord32Logic3ThirtyTwo) {
  CombineCompareLogic3ThirtyTwo<CombineCompareWord32<3>, uint32_t>(
      kInt32CmpOpcodes, MachineType::Uint32, ValueHelper::uint32_vector());
}
#if V8_TARGET_ARCH_64_BIT
TEST(CombineCompareWord64Logic3ThirtyTwo) {
  CombineCompareLogic3ThirtyTwo<CombineCompareWord64<3>, uint64_t>(
      kInt64CmpOpcodes, MachineType::Uint64, ValueHelper::uint64_vector());
}
#endif

constexpr uint32_t kMaxDepth = 4;
// a       b    b       a    a        b   b       a   a       b
// |       |    |       |    |        |   |       |   |       |
// |       |    |       |    |        |   |       |   |       |
// -> cmp <-    -> cmp <-    -> cmp <-    -> cmp <-   -> cmp <-
//     |            |            |            |           |
//     ---> and <---             |            |           |
//           |                   |            |           |
//            ---------> or <----             |           |
//                        |                   |           |
//                         ------> and <------            |
//                                  |                     |
//                                  --------> or <--------
TEST(CombineCompareMaxDepth) {
  constexpr GraphShape shape = kUnbalanced;
  constexpr BranchPattern branch_pattern = kNone;
  std::array logic_ops = {IrOpcode::kWord32And, IrOpcode::kWord32Or,
                          IrOpcode::kWord32And, IrOpcode::kWord32Or};
  std::array compare_ops = {IrOpcode::kWord32Equal, IrOpcode::kInt32LessThan,
                            IrOpcode::kInt32LessThanOrEqual,
                            IrOpcode::kUint32LessThan,
                            IrOpcode::kUint32LessThanOrEqual};
  for (auto invert_pattern : kInvertPatterns) {
    RawMachineAssemblerTester<uint32_t> m(
        MachineType::Uint32(), MachineType::Uint32(), MachineType::Uint32(),
        MachineType::Uint32());
    CombineCompareWord32<kMaxDepth> gen(m, shape, invert_pattern,
                                        branch_pattern, logic_ops, compare_ops);
    std::array inputs = {
        m.Parameter(0),
        m.Parameter(1),
        m.Parameter(2),
        m.Parameter(3),
    };
    gen.BuildGraph(inputs);

    FOR_UINT32_INPUTS(a) {
      FOR_UINT32_INPUTS(b) {
        std::array inputs{a, b, b, a};
        uint32_t expected = gen.Expected(inputs);
        uint32_t actual = m.Call(a, b, b, a);
        CHECK_EQ(expected, actual);
      }
    }
  }
}

TEST(CombineCompareBranchesMaxDepth) {
  constexpr GraphShape shape = kUnbalanced;
  std::array logic_ops = {IrOpcode::kWord32And, IrOpcode::kWord32Or,
                          IrOpcode::kWord32And, IrOpcode::kWord32Or};
  std::array compare_ops = {IrOpcode::kWord32Equal, IrOpcode::kInt32LessThan,
                            IrOpcode::kInt32LessThanOrEqual,
                            IrOpcode::kUint32LessThan,
                            IrOpcode::kUint32LessThanOrEqual};
  for (auto branch_pattern : kBranchPatterns) {
    for (auto invert_pattern : kInvertPatterns) {
      RawMachineAssemblerTester<uint32_t> m(
          MachineType::Uint32(), MachineType::Uint32(), MachineType::Uint32(),
          MachineType::Uint32());
      CombineCompareWord32<kMaxDepth> gen(
          m, shape, invert_pattern, branch_pattern, logic_ops, compare_ops);
      std::array inputs = {
          m.Parameter(0),
          m.Parameter(1),
          m.Parameter(2),
          m.Parameter(3),
      };
      gen.BuildGraph(inputs);

      FOR_UINT32_INPUTS(a) {
        FOR_UINT32_INPUTS(b) {
          std::array inputs{a, b, b, a};
          uint32_t expected = gen.Expected(inputs);
          uint32_t actual = m.Call(a, b, b, a);
          CHECK_EQ(expected, actual);
        }
      }
    }
  }
}

TEST(CombineCompareMaxDepthPlusOne) {
  std::array logic_ops = {IrOpcode::kWord32And, IrOpcode::kWord32Or,
                          IrOpcode::kWord32And, IrOpcode::kWord32Or,
                          IrOpcode::kWord32And};
  std::array compare_ops = {
      IrOpcode::kWord32Equal,           IrOpcode::kInt32LessThan,
      IrOpcode::kInt32LessThanOrEqual,  IrOpcode::kUint32LessThan,
      IrOpcode::kUint32LessThanOrEqual, IrOpcode::kWord32Equal,
  };
  constexpr BranchPattern branch_pattern = kNone;
  for (auto shape : kGraphShapes) {
    for (auto invert_pattern : kInvertPatterns) {
      RawMachineAssemblerTester<uint32_t> m(
          MachineType::Uint32(), MachineType::Uint32(), MachineType::Uint32(),
          MachineType::Uint32());
      CombineCompareWord32<kMaxDepth + 1> gen(
          m, shape, invert_pattern, branch_pattern, logic_ops, compare_ops);
      std::array inputs = {
          m.Parameter(0),
          m.Parameter(1),
          m.Parameter(2),
          m.Parameter(3),
      };
      gen.BuildGraph(inputs);

      FOR_UINT32_INPUTS(a) {
        FOR_UINT32_INPUTS(b) {
          std::array inputs{a, b, b, a};
          uint32_t expected = gen.Expected(inputs);
          uint32_t actual = m.Call(a, b, b, a);
          CHECK_EQ(expected, actual);
        }
      }
    }
  }
}

}  // end namespace

}  // namespace v8::internal::compiler
