// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_GRAPH_VERIFIER_H_
#define V8_COMPILER_TURBOSHAFT_GRAPH_VERIFIER_H_

#include "src/base/logging.h"
#include "src/codegen/interface-descriptors.h"
#include "src/codegen/machine-type.h"
#include "src/compiler/linkage.h"
#include "src/compiler/turboshaft/graph.h"
// #include "src/compiler/graph-visualizer.h"
#include <functional>
#include <iomanip>

#include "src/compiler/turboshaft/deopt-data.h"
#include "src/compiler/turboshaft/graph-visualizer.h"
#include "src/compiler/turboshaft/operations.h"
#include "src/compiler/turboshaft/optimization-phase.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/turboshaft/sidetable.h"
#include "src/compiler/turboshaft/types.h"
#include "src/objects/objects.h"

namespace v8::internal::compiler::turboshaft {

#if 0
template<typename T>
void PrintTurboshaftCustomDataPerNode(OptimizedCompilationInfo* info,
    const char* data_name, const Graph& graph, const GrowingSidetable<T>& data,
    std::function<bool(const T&)> predicate = {}) {
    TurboJsonFile json_of(info, std::ios_base::app);
    json_of << "{\"name\":\"" << data_name <<
        "\", \"type\":\"turboshaft_custom_data\", \"data_target\":\"nodes\", \"data\":[";
        bool first = true;
        for(uint32_t i = 0; i < graph.block_count(); ++i) {
            auto op_range = graph.OperationIndices(graph.Get(BlockIndex(i)));
            for(auto it = op_range.begin(); it != op_range.end(); ++it) {
                OpIndex index = *it;
                if(predicate && predicate(data[index])) {
                    json_of << (first ? "\n" : ",\n")
                    << "{\"key\":" << index.id() << ", \"value\":\""
                    << data[index] << "\"}";
                    first = false;
                }
            }
        }
    json_of << "]},\n";
}
#endif

using Type = turboshaft::Type;

struct TypeData {
  Type type;
  MachineRepresentation rep = MachineRepresentation::kNone;
};

Type TypeOfRegisterRepresentation(RegisterRepresentation rep,
                                  Zone* graph_zone) {
  switch (rep) {
    case RegisterRepresentation::Word32():
      return Type::Word32();
    case RegisterRepresentation::Word64():
      return Type::Word64();
    case RegisterRepresentation::Tagged():
      return Type::Tagged(graph_zone);
      //    case RegisterRepresentation::TaggedPointer(): return
      //    Type::TaggedPointer(); case RegisterRepresentation::TaggedSigned():
      //    return Type::TaggedSigned();
    case RegisterRepresentation::Float64():
      return Type::Float64();

#if 0
    // TODO(nicohartmann@): Reconsider this.
    case RegisterRepresentation::Word16():
        return Type::Word32(0, std::numeric_limits<uint16_t>::max());
    case RegisterRepresentation::Word8():
        return Type::Word32(0, std::numeric_limits<uint8_t>::max());
#endif
    // TODO(nicohartmann@):
    default:
      UNIMPLEMENTED();
  }
}

Type TypeOfMemoryRepresentation(MemoryRepresentation rep, Zone* graph_zone) {
  switch (rep) {
    case MemoryRepresentation::Int8():
      UNIMPLEMENTED();
    default:
      UNIMPLEMENTED();
  }
}

struct GraphAnalyzer /* : AnalyzerBase */ {
  OptimizedCompilationInfo* info = nullptr;
  const Graph& graph;
  Zone* phase_zone;
  GrowingSidetable<Type> types;

  GraphAnalyzer(const Graph& graph, Zone* phase_zone)
      : graph(graph),
        phase_zone(phase_zone),
        types(phase_zone, Type::Invalid()) {}

  Zone* graph_zone() { return graph.graph_zone(); }

  bool ProcessNode(OpIndex index, const Operation& op) {
    switch (op.opcode) {
      case Opcode::kWordBinop: {
        const WordBinopOp& binop = op.Cast<WordBinopOp>();
        Type left_type = types[binop.left()];
        Type right_type = types[binop.right()];
        // Check if this is a tag check.
        if (binop.kind == WordBinopOp::Kind::kBitwiseAnd &&
            binop.rep == WordRepresentation::Word32() &&
            left_type.Is(Type::Tagged(graph_zone()))) {
          CHECK(right_type.Is(Type::Word32(kSmiTagMask)));
          Type type = Type::Invalid();
          if (left_type.Is(Type::TaggedPointer())) {
            type = Type::Bit(kHeapObjectTag);
          } else if (left_type.Is(Type::TaggedSigned())) {
            type = Type::Bit(kSmiTag);
          } else {
            type = Type::Bit();
          }
          return Update(index, type);
        }
        switch (binop.rep.value()) {
          case WordRepresentation::Word32(): {
            // TODO(nicohartmann@): Might add handling for tagged here.
            CHECK(left_type.Is(Type::Word32()));
            CHECK(right_type.Is(Type::Word32()));
            ConstWordRangeType<32> left_range(left_type.payload());
            ConstWordRangeType<32> right_range(right_type.payload());
            Type result_type = Type::Word32();
            WordRangeType<32> result_range(result_type.mutable_payload());
            switch (binop.kind) {
              case WordBinopOp::Kind::kAdd: {
                WordRangeType<32>::Add(result_range, left_range, right_range);
                break;
              }
              case WordBinopOp::Kind::kMul: {
                WordRangeType<32>::Multiply(result_range, left_range,
                                            right_range);
                break;
              }
              case WordBinopOp::Kind::kSignedMulOverflownBits: {
                UNIMPLEMENTED();
              }
              case WordBinopOp::Kind::kUnsignedMulOverflownBits: {
                UNIMPLEMENTED();
              }
              case WordBinopOp::Kind::kBitwiseAnd: {
                WordRangeType<32>::BitwiseAnd(result_range, left_range,
                                              right_range);
                break;
              }
              case WordBinopOp::Kind::kBitwiseOr: {
                WordRangeType<32>::BitwiseOr(result_range, left_range,
                                             right_range);
                break;
              }
              case WordBinopOp::Kind::kBitwiseXor: {
                WordRangeType<32>::BitwiseXor(result_range, left_range,
                                              right_range);
                break;
              }
              default:
                // TODO(nicohartmann@): Add remaining cases here.
                UNIMPLEMENTED();
            }
            return Update(index, result_type);
          }
          default:
            // TODO(nicohartmann@): Add remaining cases here.
            UNIMPLEMENTED();
        }
        UNREACHABLE();
      }
      case Opcode::kBranch: {
        const BranchOp& branch = op.Cast<BranchOp>();
        Type condition_type = types[branch.condition()];
        //            CHECK(condition_type.Is(Type::Bit()));
        CHECK(condition_type.Is(Type::Word32()));
        return false;
      }
      case Opcode::kCall: {
        const CallOp& call = op.Cast<CallOp>();
        const CallDescriptor* descriptor = call.descriptor;
        Type callee_type = types[call.callee()];
        // TODO(nicohartmann@): Verify callee.
        // CallDescriptor includes the callee.
        CHECK(descriptor->GetInputType(0).representation() ==
              MachineRepresentation::kTagged);
        CHECK(callee_type.Is(Type::TaggedPointer()));
        USE(callee_type);

        Type return_type = Type::None();
        if (descriptor->ReturnCount() == 1) {
          MachineType mt = descriptor->GetReturnType(0);
          return_type = TypeOfRegisterRepresentation(
              RegisterRepresentation::FromMachineRepresentation(
                  mt.representation()),
              graph_zone());
        } else {
          DCHECK_EQ(descriptor->ReturnCount(), 0);
        }

        size_t arg_count = call.arguments().size();
        CHECK_EQ(arg_count, descriptor->ParameterCount());
        for (size_t i = 0; i < call.arguments().size(); ++i) {
          // CallDescriptor includes the callee.
          MachineType mt = descriptor->GetInputType(i + 1);
          OpIndex arg_index = call.arguments()[i];
          Type arg_type = types[arg_index];
          Type parameter_type = TypeOfRegisterRepresentation(
              RegisterRepresentation::FromMachineRepresentation(
                  mt.representation()),
              graph_zone());
          CHECK(arg_type.Is(parameter_type));
        }
        return Update(index, return_type);
      }
      case Opcode::kChange: {
        const ChangeOp& change = op.Cast<ChangeOp>();
        // This doesn't work well currently, due to some implicit conversions.
        Type input_type = types[change.input()];
        Type result_type = Type::Invalid();
        switch (change.kind) {
#if 0
                case ChangeOp::Kind::kIntegerTruncate: {
                    if(change.from == MachineRepresentation::kWord64 && change.to == MachineRepresentation::kWord32) {
                        result_type = Type::Word32();
                        // TODO(nicohartmann@): Remove this special case for implicit conversion from kTaggedSigned to kWord64.
                        if(input_type.Is(Type::TaggedSigned())) {
                            result_type = Type::TaggedSigned();
                        } else {
                            CHECK(input_type.Is(Type::Word64()));
                        }
                        ConstWordRangeType<64> from_range(input_type.payload());
                        WordRangeType<32> to_range(result_type.mutable_payload());
                        TruncateWordRangeType64To32(from_range, to_range);
                    } else {
                        UNIMPLEMENTED();
                    }
                    break;
                }
#endif
          case ChangeOp::Kind::kBitcast: {
            if (change.from == RegisterRepresentation::Word32() &&
                change.to == RegisterRepresentation::Word64()) {
              result_type = Type::Word64();
              ConstWordRangeType<32> from_range(input_type.payload());
              WordRangeType<64> to_range(result_type.mutable_payload());
              BitcastWordRangeType32To64(from_range, to_range);
              break;
            } else {
              UNIMPLEMENTED();
            }
          }
          default:
            UNIMPLEMENTED();
        }
        return Update(index, result_type);
      }
      case Opcode::kCheckLazyDeopt: {
        // TODO(nicohartmann@): Might add some checks here when we have a
        // type for FrameStates.
        return false;
      }
      case Opcode::kComparison: {
        const ComparisonOp& comparison = op.Cast<ComparisonOp>();
        Type left_type = types[comparison.left()];
        Type right_type = types[comparison.right()];
        CompareResult result = CompareResult::kUnknown;
        switch (comparison.rep.value()) {
          case WordRepresentation::Word32(): {
            CHECK(left_type.Is(Type::Word32()));
            CHECK(right_type.Is(Type::Word32()));
            ConstWordRangeType<32> left_range(left_type.payload());
            ConstWordRangeType<32> right_range(right_type.payload());
            switch (comparison.kind) {
              case ComparisonOp::Kind::kSignedLessThan:
              case ComparisonOp::Kind::kUnsignedLessThan:
                result = left_range.LessThan(right_range);
                break;
              case ComparisonOp::Kind::kSignedLessThanOrEqual:
              case ComparisonOp::Kind::kUnsignedLessThanOrEqual:
                result = left_range.LessThanOrEqual(right_range);
                break;
            }
            break;
          }
          case WordRepresentation::Float64(): {
            CHECK(left_type.Is(Type::Float64()));
            CHECK(right_type.Is(Type::Float64()));
            switch (comparison.kind) {
              case ComparisonOp::Kind::kSignedLessThan: {
                if (left_type.float64_max() < right_type.float64_min()) {
                  result = CompareResult::kTrue;
                } else if (left_type.float64_min() >=
                           right_type.float64_max()) {
                  result = CompareResult::kFalse;
                }
                break;
              }
              case ComparisonOp::Kind::kSignedLessThanOrEqual: {
                if (left_type.float64_max() <= right_type.float64_min()) {
                  result = CompareResult::kTrue;
                } else if (left_type.float64_min() > right_type.float64_max()) {
                  result = CompareResult::kFalse;
                }
                break;
              }
              case ComparisonOp::Kind::kUnsignedLessThan:
              case ComparisonOp::Kind::kUnsignedLessThanOrEqual:
                UNREACHABLE();
            }
            break;
          }
          default:
            // TODO(nicohartmann@): Add remaining cases.
            UNIMPLEMENTED();
        }
        Type result_type = Type::Invalid();
        switch (result) {
          case CompareResult::kTrue:
            result_type = Type::Bit(1);
            break;
          case CompareResult::kFalse:
            result_type = Type::Bit(0);
            break;
          case CompareResult::kUnknown:
            result_type = Type::Bit();
            break;
        }
        return Update(index, result_type);
      }
      case Opcode::kConstant: {
        const ConstantOp& constant = op.Cast<ConstantOp>();
        switch (constant.kind) {
          case ConstantOp::Kind::kWord32:
            return Update(index, Type::Word32(constant.word32()));
          case ConstantOp::Kind::kWord64:
            return Update(index, Type::Word64(constant.word64()));
          case ConstantOp::Kind::kFloat32:
            UNIMPLEMENTED();
          case ConstantOp::Kind::kFloat64:
            return Update(index, Type::Float64(constant.float64()));
          case ConstantOp::Kind::kNumber:
            return Update(index, Type::Number(graph_zone()));
          case ConstantOp::Kind::kTaggedIndex:
            UNIMPLEMENTED();
          case ConstantOp::Kind::kExternal:
            // TODO(nicohartmann@): Pointer size?
            return Update(index, Type::Word64());
          case ConstantOp::Kind::kHeapObject: {
            // TODO(nicohartmann@): Needs correct super type.
            InstanceType instance_type =
                constant.storage.handle->map().instance_type();
            return Update(
                index, Type::HeapObject(instance_type, nullptr, graph_zone()));
          }
          case ConstantOp::Kind::kCompressedHeapObject:
          case ConstantOp::Kind::kRelocatableWasmCall:
          case ConstantOp::Kind::kRelocatableWasmStubCall:
            UNIMPLEMENTED();
        }
      }
      case Opcode::kDeoptimizeIf: {
        const auto& deoptimize_if = op.Cast<DeoptimizeIfOp>();
        Type condition_type = types[deoptimize_if.condition()];
        CHECK(condition_type.Is(Type::Bit()));
        return false;
      }
      case Opcode::kEqual: {
        const EqualOp& equal = op.Cast<EqualOp>();
        Type left_type = types[equal.left()];
        Type right_type = types[equal.right()];
        if (equal.rep == WordRepresentation::Word32()) {
          // We allow word32 equal for tagged values.
          CHECK(left_type.Is(Type::Word32()) ||
                left_type.Is(Type::Tagged(graph_zone())));
          CHECK(right_type.Is(Type::Word32()) ||
                right_type.Is(Type::Tagged(graph_zone())));
          return Update(index, Type::Bit());
        } else {
          UNIMPLEMENTED();
        }
      }
      case Opcode::kFloatUnary: {
        const auto& unary = op.Cast<FloatUnaryOp>();
        Type input_type = types[unary.input()];
        if (unary.rep == FloatRepresentation::Float64()) {
          CHECK(input_type.Is(Type::Float64()));
          // TODO(nicohartmann@): This can be improved.
          return Update(index, Type::Float64());
        } else {
          DCHECK_EQ(unary.rep, FloatRepresentation::Float32());
          UNIMPLEMENTED();
        }
      }
      case Opcode::kFrameConstant:
        // TODO(nicohartmann@): Recheck that tagged is actually correct.
        return Update(index, Type::Tagged(graph_zone()));
      case Opcode::kFrameState: {
        const FrameStateOp& frame_state = op.Cast<FrameStateOp>();
        FrameStateData::Iterator it =
            frame_state.data->iterator(frame_state.state_values());
        while (it.has_more()) {
          if (it.current_instr() == FrameStateData::Instr::kInput) {
            MachineType mt;
            OpIndex input_index;
            it.ConsumeInput(&mt, &input_index);
            Type input_type = types[input_index];
            Type value_type = TypeOfRegisterRepresentation(
                RegisterRepresentation::FromMachineRepresentation(
                    mt.representation()),
                graph_zone());
            CHECK(input_type.Is(value_type));
          } else {
            it.Advance();
          }
        }
        return false;  // No value output.
      }
      case Opcode::kGoto:
        // Goto is handled in Run.
        UNREACHABLE();
      case Opcode::kLoad: {
        const LoadOp& load = op.Cast<LoadOp>();
        Type base_type = types[load.base()];
        if (load.kind == LoadOp::Kind::TaggedBase()) {
          CHECK(base_type.Is(Type::TaggedPointer()));
        } else if (load.kind == LoadOp::Kind::RawAligned()) {
          if (base_type.Is(Type::Tagged(graph_zone()))) {
            if (!base_type.Maybe(Type::TaggedSigned())) {
              // TODO(nicohartmann@): We cannot statically verify
              // this currently without flow-sensitive types.
              // We might also add a runtime check here.
            }
            // Load[tagged](<tagged_base>, offset) is often represented
            // as Load[raw](<tagged_base>, (offset-1)) instead to avoid pointer
            // untagging before. This case should try to accept and validate
            // this.
            // TODO(nicohartmann@): This doesn't hold because we don't know
            // base.
            //                        const int element_size =
            //                        ElementSizeInBytes(load.loaded_rep.representation());
            //                        CHECK_EQ((load.offset + kHeapObjectTag) %
            //                        element_size, 0);
          } else {
            CHECK(base_type.Is(Type::RawPointer()));
          }
        } else if (load.kind == LoadOp::Kind::RawUnaligned()) {
          CHECK(base_type.Is(Type::RawPointer()));
        } else if (load.kind == LoadOp::Kind::Protected()) {
          UNIMPLEMENTED();
        } else {
          UNREACHABLE();
        }
        Type loaded_type =
            TypeOfMemoryRepresentation(load.loaded_rep, graph_zone());
        return Update(index, loaded_type);
      }
      case Opcode::kOsrValue: {
        // TODO(nicohartmann@): Figure out what that actually is.
        // const OsrValueOp& osr_value = op.Cast<OsrValueOp>();
        // return Update(index, Type::TaggedSigned(osr_value.index));
        return Update(index, Type::None());
      }
      case Opcode::kOverflowCheckedBinop: {
        // TODO(nicohartmann@): Could compute stronger types here.
        const OverflowCheckedBinopOp& binop = op.Cast<OverflowCheckedBinopOp>();
        Type type = TypeOfRegisterRepresentation(binop.rep, graph_zone());
        Type left_type = types[binop.left()];
        Type right_type = types[binop.right()];
        CHECK(left_type.Is(type));
        CHECK(right_type.Is(type));
        return Update(index,
                      Type::Tuple(type, Type::Bit(), graph.graph_zone()));
      }
      case Opcode::kParameter:
        return Update(index, Type::Tagged(graph_zone()));
      case Opcode::kProjection: {
        const ProjectionOp& projection = op.Cast<ProjectionOp>();
        Type input_type = types[projection.input()];
        CHECK(input_type.IsTuple());
        const TupleType* tuple = input_type.AsTuple();
        CHECK_LT(projection.index, tuple->count());
        return Update(index, tuple->type(projection.index));
      }
      case Opcode::kReturn: {
        const ReturnOp& _return = op.Cast<ReturnOp>();
        Type pop_count_type = types[_return.pop_count()];
        CHECK(pop_count_type.Is(Type::Word32()));
        for (const auto& index : _return.return_values()) {
          Type input_type = types[index];
          CHECK(input_type.Is(Type::Tagged(graph_zone())));
        }
        return false;
      }
      case Opcode::kShift: {
        const ShiftOp& shift = op.Cast<ShiftOp>();
        Type left_type = types[shift.left()];
        Type right_type = types[shift.right()];
        switch (shift.rep.value()) {
          case WordRepresentation::Word32(): {
            CHECK(left_type.Is(Type::Word32()));
            CHECK(right_type.Is(Type::Word32(1, 32)));
            Type result_type = left_type;
            ConstWordRangeType<32> right_range(right_type.payload());
            switch (shift.kind) {
              case ShiftOp::Kind::kShiftRightArithmeticShiftOutZeros: {
                // We should only use zero-out right shift on Smis.
                CHECK(left_type.Is(Type::TaggedSigned()));
                CHECK(right_type.Is(Type::Word32(1)));
                result_type = Type::Word32();
                WordRangeType<32> result_range(result_type.mutable_payload());
                result_range.ShiftRightArithmetic(1);
                break;
              }
              default:
                // TODO(nicohartmann@): Add remaining cases.
                UNIMPLEMENTED();
            }
            return Update(index, result_type);
          }
          default:
            // TODO(nicohartmann@): Add remaining cases.
            UNIMPLEMENTED();
        }
      }
      case Opcode::kStackPointerGreaterThan: {
        const StackPointerGreaterThanOp& stack_pointer_check =
            op.Cast<StackPointerGreaterThanOp>();
        Type limit_type = types[stack_pointer_check.stack_limit()];
        CHECK(limit_type.Is(Type::Word64()));
        return Update(index, Type::Bit());
      }
      default:
        break;
    }
    return false;
  }

  bool Update(OpIndex index, const Type& type) {
    DCHECK(!type.IsInvalid());

    auto& t = types[index];
    if (!t.IsInvalid() && t.Equals(type)) return false;
    DCHECK_IMPLIES(!t.IsInvalid(), type.Is(t));
    t = type;
    return true;
  }

  void Run() {
    auto Update = [&](OpIndex index, const Type& type) {
      if (types[index].Equals(type)) return false;
      DCHECK(types[index].Is(type));
      types[index] = type;
      return true;
    };
    USE(Update);

    std::cout << "===== Code =====" << std::endl;
    for (uint32_t i = 0; i < graph.block_count(); ++i) {
      const Block& block = graph.Get(BlockIndex(i));
      std::cout << BlockIndex(i);
      switch (block.kind()) {
        case Block::Kind::kBranchTarget:
          std::cout << "[kBranchTarget]:\n";
          break;
        case Block::Kind::kLoopHeader:
          std::cout << "[kLoopHeader]:\n";
          break;
        case Block::Kind::kMerge:
          std::cout << "[kMerge]:\n";
          break;
        default:
          std::cout << ":\n";
      }
      auto op_range = graph.operations(block);
      for (auto it = op_range.begin(); it != op_range.end(); ++it) {
        const Operation& op = *it;
        OpIndex index = graph.Index(op);
        std::cout << " [" << std::setw(2) << index.id() << "] " << op;
        if (types[index].IsInvalid()) {
          std::cout << "\n";
        } else {
          std::cout << " <" << types[index] << ">\n";
        }
      }
    }

    std::cout << "===== Typing =====" << std::endl;
    uint32_t last_modified_block = 0;
    for (uint32_t i = 0; i < graph.block_count();) {
      std::cout << "Processing block" << i << std::endl;
      BlockIndex block_index(i);
      ++i;
      const Block& block = graph.Get(block_index);

      auto op_range = graph.operations(block);
      bool block_changed = false;
      for (auto it = op_range.begin(); it != op_range.end(); ++it) {
        //                bool changed = false;
        const Operation& op = *it;
        OpIndex index = graph.Index(op);
        USE(index);

        if (op.opcode == Opcode::kGoto) {
          const GotoOp& gto = op.Cast<GotoOp>();
          uint32_t dst = gto.destination->index().id();
          if (dst < i) {
            // This is a back edge, so we might have to revisit some
            // blocks.
            if (dst < last_modified_block) {
              i = dst;
              // Mark the block in front of the loop header as
              // modified, to make sure outer loops get revisited.
              DCHECK_GT(dst, 0);
              last_modified_block = dst - 1;
            }
          }
          continue;
        }
        block_changed = ProcessNode(index, op) || block_changed;
#if 0
                continue;
                switch(op.opcode) {
#if 0
                case Opcode::kPhi: {
                    const PhiOp& phi = op.Cast<PhiOp>();
                    DCHECK_LT(0, phi.input_count);
                    Type type = types[phi.input(0)];
                    for(uint16_t i = 1; i < phi.input_count; ++i) {
                        type = Type::LeastUpperBound(type, types[phi.input(i)], graph.graph_zone());
                    }
                    CHECK(type.Is(TypeOfRegisterRepresentation(phi.rep, graph_zone())));
                    changed = Update(index, type);
                    break;
                }
               case Opcode::kStore: {
                    const StoreOp& store = op.Cast<StoreOp>();
                    Type base_type = types[store.base()];
                    Type value_type = types[store.value()];
                    Type stored_type = TypeOfRegisterRepresentation(store.stored_rep, graph_zone());
                    CHECK(value_type.Is(stored_type));
                    // TODO(nicohartmann@): Should improve this.
                    CHECK(base_type.Is(Type::Any()));
                    break;
                }
                case Opcode::kTaggedBitcast: {
                    const TaggedBitcastOp& bitcast = op.Cast<TaggedBitcastOp>();
                    Type input_type = types[bitcast.input()];
                    CHECK(input_type.Is(TypeOfRegisterRepresentation(bitcast.from, graph_zone())));
                    changed = Update(index, TypeOfRegisterRepresentation(bitcast.to, graph_zone()));
                    break;
                }
#endif
                default:
                    UNIMPLEMENTED();
            //        changed = Update(index, Type::Any());
                    break;
                }
                block_changed = block_changed || changed;
#endif
      }
      if (block_changed) last_modified_block = std::max(i, last_modified_block);
    }

    std::cout << "===== Types =====" << std::endl;
    for (uint32_t i = 0; i < graph.block_count(); ++i) {
      const Block& block = graph.Get(BlockIndex(i));
      std::cout << BlockIndex(i);
      switch (block.kind()) {
        case Block::Kind::kBranchTarget:
          std::cout << "[kBranchTarget]:\n";
          break;
        case Block::Kind::kLoopHeader:
          std::cout << "[kLoopHeader]:\n";
          break;
        case Block::Kind::kMerge:
          std::cout << "[kMerge]:\n";
          break;
        default:
          std::cout << ":\n";
      }
      auto op_range = graph.operations(block);
      for (auto it = op_range.begin(); it != op_range.end(); ++it) {
        const Operation& op = *it;
        OpIndex index = graph.Index(op);
        std::cout << " [" << std::setw(2) << index.id() << "] " << op;
        //                DCHECK(!types[index].IsInvalid());
        if (types[index].IsInvalid() || types[index].IsNone()) {
          std::cout << "\n";
        } else {
          std::cout << "    <" << types[index] /* << "|" << data.rep*/ << ">\n";
          //                    type_data.add(index.id(),
          //                    types[index].ToString());
        }
      }
    }

    PrintTurboshaftCustomDataPerOperation<Type>(
        info, "types", graph, types,
        [](const Graph& g, OpIndex index, const Type& type) -> bool {
          return !type.IsInvalid() && !type.IsNone();
        });
  }
  bool OpIsUsed(OpIndex i) const { return true; }
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_GRAPH_VERIFIER_H_