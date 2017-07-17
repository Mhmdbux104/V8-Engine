// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/utils/random-number-generator.h"
#include "src/codegen.h"
#include "src/compilation-info.h"
#include "src/compiler/code-generator.h"
#include "src/compiler/instruction.h"
#include "src/compiler/linkage.h"
#include "src/isolate.h"

#include "test/cctest/cctest.h"
#include "test/cctest/compiler/function-tester.h"

namespace v8 {
namespace internal {
namespace compiler {

namespace {

int GetByteWidth(MachineRepresentation rep) {
  switch (rep) {
    case MachineRepresentation::kTagged:
    case MachineRepresentation::kFloat32:
      return kPointerSize;
    case MachineRepresentation::kFloat64:
      return kDoubleSize;
    case MachineRepresentation::kSimd128:
      return kSimd128Size;
    default:
      break;
  }
  UNREACHABLE();
}

MachineRepresentation ConstantTypeToMachineRepr(Constant::Type type) {
  switch (type) {
    case Constant::kInt32:
    case Constant::kInt64:
      // It's OK to truncate constants in moves.
      return MachineRepresentation::kTagged;
    case Constant::kFloat32:
      return MachineRepresentation::kFloat32;
    case Constant::kFloat64:
      return MachineRepresentation::kFloat64;
    default:
      break;
  }
  UNREACHABLE();
}

}  // namespace

// Wrapper around the CodeGenerator with the ability to randomly generate moves
// and swaps which can then be executed. The `slots_layout` map represents how
// many slots should be allocated per representation. Parallel moves will then
// be generating by randomly picking slots from the layout. Constants can be
// provided so that parallel moves may use them.
class CodeGeneratorTester : public InitializedHandleScope {
 public:
  CodeGeneratorTester(std::map<MachineRepresentation, int> slots_layout = {},
                      std::initializer_list<Constant> constants = {})
      : zone_(main_isolate()->allocator(), ZONE_NAME),
        info_(ArrayVector("test"), main_isolate(), &zone_,
              Code::ComputeFlags(Code::STUB)),
        descriptor_(Linkage::GetStubCallDescriptor(
            main_isolate(), &zone_, VoidDescriptor(main_isolate()), 0,
            CallDescriptor::kNoFlags, Operator::kNoProperties,
            MachineType::AnyTagged(), 0)),
        linkage_(descriptor_),
        blocks_(&zone_),
        sequence_(main_isolate(), &zone_, &blocks_),
        rng_(CcTest::random_number_generator()),
        frame_(descriptor_->CalculateFixedFrameSize()),
        generator_(&zone_, &frame_, &linkage_, &sequence_, &info_,
                   base::Optional<OsrHelper>(), kNoSourcePosition) {
    info_.set_prologue_offset(generator_.tasm()->pc_offset());
    // Allocate slots according to the given layout.
    for (const auto& layout : slots_layout) {
      MachineRepresentation rep = layout.first;
      int n_slots = layout.second;
      std::vector<int> slots;
      for (int i = 0; i < n_slots; i++) {
        slots.push_back(frame_.AllocateSpillSlot(GetByteWidth(rep)));
      }
      // Keep a map of (MachineRepresentation . std::vector<int>) with allocated
      // slots to pick from for each representation.
      allocated_slots_.emplace(rep, slots);
      // Also keep a list of supported representations to generate random
      // representations.
      supported_reps_.push_back(rep);
    }
    for (auto constant : constants) {
      int virtual_register = sequence_.NextVirtualRegister();
      sequence_.AddConstant(virtual_register, constant);
      // Keep a map of (MachineRepresentation . std::vector<int>) with allocated
      // constants. The compatibility between a constant and a representations
      // is described in `ConstantTypeToMachineRepr`.
      MachineRepresentation rep = ConstantTypeToMachineRepr(constant.type());
      auto entry = constants_.find(rep);
      if (entry == constants_.end()) {
        std::vector<int> vregs = {virtual_register};
        constants_.emplace(rep, vregs);
      } else {
        entry->second.push_back(virtual_register);
      }
    }
    // Force a frame to be created.
    generator_.frame_access_state()->MarkHasFrame(true);
    generator_.AssembleConstructFrame();
  }

  enum PushTypeFlag {
    kRegisterPush = CodeGenerator::kRegisterPush,
    kStackSlotPush = CodeGenerator::kStackSlotPush,
    kScalarPush = CodeGenerator::kScalarPush
  };

  ParallelMove* GenerateRandomMoves(int size) {
    ParallelMove* parallel_move = new (&zone_) ParallelMove(&zone_);

    for (int i = 0; i < size; ++i) {
      MachineRepresentation rep = CreateRandomMachineRepresentation();
      MoveOperands mo(CreateRandomOperand(true, rep),
                      CreateRandomOperand(false, rep));
      // It isn't valid to call `AssembleMove` and `AssembleSwap` with redundant
      // moves.
      if (mo.IsRedundant()) continue;
      parallel_move->AddMove(mo.source(), mo.destination());
    }

    return parallel_move;
  }

  ParallelMove* GenerateRandomSwaps(int size) {
    ParallelMove* parallel_move = new (&zone_) ParallelMove(&zone_);

    for (int i = 0; i < size; ++i) {
      MachineRepresentation rep = CreateRandomMachineRepresentation();
      InstructionOperand lhs = CreateRandomOperand(false, rep);
      InstructionOperand rhs = CreateRandomOperand(false, rep);
      MoveOperands mo(lhs, rhs);
      // It isn't valid to call `AssembleMove` and `AssembleSwap` with redundant
      // moves.
      if (mo.IsRedundant()) continue;
      // Canonicalize the move: the register operand has to be the left hand
      // side.
      if (lhs.IsStackSlot() || lhs.IsFPStackSlot()) {
        std::swap(lhs, rhs);
      }
      parallel_move->AddMove(lhs, rhs);
    }

    return parallel_move;
  }

  MachineRepresentation CreateRandomMachineRepresentation() {
    int index = rng_->NextInt(static_cast<int>(supported_reps_.size()));
    return supported_reps_[index];
  }

  InstructionOperand CreateRandomOperand(bool is_source,
                                         MachineRepresentation rep) {
    // Only generate a Constant if the operand is a source and we have a
    // constant with a compatible representation in stock.
    bool generate_constant =
        is_source && (constants_.find(rep) != constants_.end());
    switch (rng_->NextInt(generate_constant ? 3 : 2)) {
      case 0:
        return CreateRandomStackSlotOperand(rep);
      case 1:
        return CreateRandomRegisterOperand(rep);
      case 2:
        return CreateRandomConstant(rep);
    }
    UNREACHABLE();
  }

  InstructionOperand CreateRandomRegisterOperand(MachineRepresentation rep) {
    int code;
    const RegisterConfiguration* conf = RegisterConfiguration::Turbofan();
    switch (rep) {
      case MachineRepresentation::kFloat32: {
        int index = rng_->NextInt(conf->num_allocatable_float_registers());
        code = conf->RegisterConfiguration::GetAllocatableFloatCode(index);
        break;
      }
      case MachineRepresentation::kFloat64: {
        int index = rng_->NextInt(conf->num_allocatable_double_registers());
        code = conf->RegisterConfiguration::GetAllocatableDoubleCode(index);
        break;
      }
      case MachineRepresentation::kSimd128: {
        int index = rng_->NextInt(conf->num_allocatable_simd128_registers());
        code = conf->RegisterConfiguration::GetAllocatableSimd128Code(index);
        break;
      }
      case MachineRepresentation::kTagged: {
        // Pick an allocatable register at random, except for the context and
        // the function register. They have to remain valid objects.
        do {
          int index = rng_->NextInt(conf->num_allocatable_general_registers());
          code = conf->RegisterConfiguration::GetAllocatableGeneralCode(index);
        } while (code == kContextRegister.code() ||
                 code == kJSFunctionRegister.code());
        break;
      }
      default:
        UNREACHABLE();
        break;
    }
    return AllocatedOperand(LocationOperand::REGISTER, rep, code);
  }

  InstructionOperand CreateRandomStackSlotOperand(MachineRepresentation rep) {
    int index = rng_->NextInt(static_cast<int>(allocated_slots_[rep].size()));
    return AllocatedOperand(LocationOperand::STACK_SLOT, rep,
                            allocated_slots_[rep][index]);
  }

  InstructionOperand CreateRandomConstant(MachineRepresentation rep) {
    int index = rng_->NextInt(static_cast<int>(constants_[rep].size()));
    return ConstantOperand(constants_[rep][index]);
  }

  void CheckAssembleTailCallGaps(Instruction* instr,
                                 int first_unused_stack_slot,
                                 CodeGeneratorTester::PushTypeFlag push_type) {
    generator_.AssembleTailCallBeforeGap(instr, first_unused_stack_slot);
#if defined(V8_TARGET_ARCH_ARM)
    // Only folding register pushes is supported on ARM.
    bool supported = ((push_type & CodeGenerator::kRegisterPush) == push_type);
#elif defined(V8_TARGET_ARCH_X64) || defined(V8_TARGET_ARCH_IA32) || \
    defined(V8_TARGET_ARCH_X87) || defined(V8_TARGET_ARCH_S390X) ||  \
    defined(V8_TARGET_ARCH_PPC64)
    bool supported = ((push_type & CodeGenerator::kScalarPush) == push_type);
#else
    bool supported = false;
#endif
    if (supported) {
      // Architectures supporting folding adjacent pushes should now have
      // resolved all moves.
      for (const auto& move :
           *instr->parallel_moves()[Instruction::FIRST_GAP_POSITION]) {
        CHECK(move->IsEliminated());
      }
    }
    generator_.AssembleGaps(instr);
    generator_.AssembleTailCallAfterGap(instr, first_unused_stack_slot);
  }

  void CheckAssembleMove(InstructionOperand* source,
                         InstructionOperand* destination) {
    int start = generator_.tasm()->pc_offset();
    generator_.AssembleMove(source, destination);
    CHECK(generator_.tasm()->pc_offset() > start);
  }

  void CheckAssembleSwap(InstructionOperand* source,
                         InstructionOperand* destination) {
    int start = generator_.tasm()->pc_offset();
    generator_.AssembleSwap(source, destination);
    CHECK(generator_.tasm()->pc_offset() > start);
  }

  Handle<Code> Finalize() {
    InstructionOperand zero = ImmediateOperand(ImmediateOperand::INLINE, 0);
    generator_.AssembleReturn(&zero);

    generator_.FinishCode();
    generator_.safepoints()->Emit(generator_.tasm(),
                                  frame_.GetTotalFrameSlotCount());
    return generator_.FinalizeCode();
  }

  void Disassemble() {
    if (FLAG_print_code) {
      HandleScope scope(main_isolate());
      Handle<Code> code = Finalize();
      code->Print();
    }
  }

  void Run() {
    HandleScope scope(main_isolate());
    Handle<Code> code = Finalize();
    if (FLAG_print_code) {
      code->Print();
    }
    FunctionTester ft(code, 0);
    ft.Call();
  }

  Zone* zone() { return &zone_; }

 private:
  Zone zone_;
  CompilationInfo info_;
  CallDescriptor* descriptor_;
  Linkage linkage_;
  ZoneVector<InstructionBlock*> blocks_;
  InstructionSequence sequence_;
  std::vector<MachineRepresentation> supported_reps_;
  std::map<MachineRepresentation, std::vector<int>> allocated_slots_;
  std::map<MachineRepresentation, std::vector<int>> constants_;
  v8::base::RandomNumberGenerator* rng_;
  Frame frame_;
  CodeGenerator generator_;
};

// The following fuzz tests will assemble a lot of moves, wrap them in
// executable native code and run them. At this time, we only check that
// something is actually generated, and that it runs on hardware or the
// simulator.

// TODO(all): It would be great to record the data on the stack after all moves
// are executed so that we could test the functionality in an architecture
// independent way.

TEST(FuzzAssembleMove) {
  // Test small and potentially large ranges seperately.
  for (auto n : {42, 10000}) {
    CodeGeneratorTester c({{MachineRepresentation::kTagged, n}},
                          {Constant(0), Constant(1), Constant(2), Constant(3),
                           Constant(4), Constant(5), Constant(6), Constant(7)});
    ParallelMove* moves = c.GenerateRandomMoves(1000);
    for (const auto m : *moves) {
      c.CheckAssembleMove(&m->source(), &m->destination());
    }
    c.Run();
  }
}

TEST(FuzzAssembleMoveFloat) {
  // Test small and potentially large ranges seperately.
  for (auto n : {64, 10000}) {
    std::map<MachineRepresentation, int> layout = {
        {MachineRepresentation::kFloat32, n},
        {MachineRepresentation::kFloat64, n}};
    if (CpuFeatures::SupportsWasmSimd128()) {
      // Generate fewer 128-bit slots.
      layout.emplace(MachineRepresentation::kSimd128, n / 4);
    }
    CodeGeneratorTester c(
        layout,
        {Constant(static_cast<float>(0.1)), Constant(static_cast<float>(0.2)),
         Constant(static_cast<float>(0.3)), Constant(static_cast<float>(0.4)),
         Constant(static_cast<double>(0.5)), Constant(static_cast<double>(0.6)),
         Constant(static_cast<double>(0.7)),
         Constant(static_cast<double>(0.8))});
    ParallelMove* moves = c.GenerateRandomMoves(1000);
    for (const auto m : *moves) {
      c.CheckAssembleMove(&m->source(), &m->destination());
    }
    c.Run();
  }
}

TEST(FuzzAssembleSwap) {
  // Test small and potentially large ranges seperately.
  for (auto n : {64, 10000}) {
    std::map<MachineRepresentation, int> layout = {
        {MachineRepresentation::kTagged, n},
        {MachineRepresentation::kFloat32, n},
        {MachineRepresentation::kFloat64, n}};
// TODO(all): We get a segmentation fault on ia32 which seems to be related to
// the slots not being 16-bytes aligned on the stack.
#if !defined(V8_TARGET_ARCH_IA32)
    if (CpuFeatures::SupportsWasmSimd128()) {
      // Generate fewer 128-bit slots.
      layout.emplace(MachineRepresentation::kSimd128, n / 4);
    }
#endif
    CodeGeneratorTester c(layout);
    ParallelMove* moves = c.GenerateRandomSwaps(1000);
    for (const auto m : *moves) {
      c.CheckAssembleSwap(&m->source(), &m->destination());
    }
    c.Run();
  }
}

TEST(AssembleTailCallGap) {
  const RegisterConfiguration* conf = RegisterConfiguration::Turbofan();

  // This test assumes at least 4 registers are allocatable.
  CHECK(conf->num_allocatable_general_registers() >= 4);

  auto r0 = AllocatedOperand(LocationOperand::REGISTER,
                             MachineRepresentation::kTagged,
                             conf->GetAllocatableGeneralCode(0));
  auto r1 = AllocatedOperand(LocationOperand::REGISTER,
                             MachineRepresentation::kTagged,
                             conf->GetAllocatableGeneralCode(1));
  auto r2 = AllocatedOperand(LocationOperand::REGISTER,
                             MachineRepresentation::kTagged,
                             conf->GetAllocatableGeneralCode(2));
  auto r3 = AllocatedOperand(LocationOperand::REGISTER,
                             MachineRepresentation::kTagged,
                             conf->GetAllocatableGeneralCode(3));

  auto slot_minus_4 = AllocatedOperand(LocationOperand::STACK_SLOT,
                                       MachineRepresentation::kTagged, -4);
  auto slot_minus_3 = AllocatedOperand(LocationOperand::STACK_SLOT,
                                       MachineRepresentation::kTagged, -3);
  auto slot_minus_2 = AllocatedOperand(LocationOperand::STACK_SLOT,
                                       MachineRepresentation::kTagged, -2);
  auto slot_minus_1 = AllocatedOperand(LocationOperand::STACK_SLOT,
                                       MachineRepresentation::kTagged, -1);

  // Avoid slot 0 for architectures which use it store the return address.
  int first_slot = V8_TARGET_ARCH_STORES_RETURN_ADDRESS_ON_STACK ? 1 : 0;
  auto slot_0 = AllocatedOperand(LocationOperand::STACK_SLOT,
                                 MachineRepresentation::kTagged, first_slot);
  auto slot_1 =
      AllocatedOperand(LocationOperand::STACK_SLOT,
                       MachineRepresentation::kTagged, first_slot + 1);
  auto slot_2 =
      AllocatedOperand(LocationOperand::STACK_SLOT,
                       MachineRepresentation::kTagged, first_slot + 2);
  auto slot_3 =
      AllocatedOperand(LocationOperand::STACK_SLOT,
                       MachineRepresentation::kTagged, first_slot + 3);

  // These tests all generate series of moves that the code generator should
  // detect as adjacent pushes. Depending on the architecture, we make sure
  // these moves get eliminated.
  // Also, disassembling with `--print-code` is useful when debugging.

  {
    // Generate a series of register pushes only.
    CodeGeneratorTester c;
    Instruction* instr = Instruction::New(c.zone(), kArchNop);
    instr->GetOrCreateParallelMove(Instruction::FIRST_GAP_POSITION, c.zone())
        ->AddMove(r3, slot_0);
    instr->GetOrCreateParallelMove(Instruction::FIRST_GAP_POSITION, c.zone())
        ->AddMove(r2, slot_1);
    instr->GetOrCreateParallelMove(Instruction::FIRST_GAP_POSITION, c.zone())
        ->AddMove(r1, slot_2);
    instr->GetOrCreateParallelMove(Instruction::FIRST_GAP_POSITION, c.zone())
        ->AddMove(r0, slot_3);

    c.CheckAssembleTailCallGaps(instr, first_slot + 4,
                                CodeGeneratorTester::kRegisterPush);
    c.Disassemble();
  }

  {
    // Generate a series of stack pushes only.
    CodeGeneratorTester c;
    Instruction* instr = Instruction::New(c.zone(), kArchNop);
    instr->GetOrCreateParallelMove(Instruction::FIRST_GAP_POSITION, c.zone())
        ->AddMove(slot_minus_4, slot_0);
    instr->GetOrCreateParallelMove(Instruction::FIRST_GAP_POSITION, c.zone())
        ->AddMove(slot_minus_3, slot_1);
    instr->GetOrCreateParallelMove(Instruction::FIRST_GAP_POSITION, c.zone())
        ->AddMove(slot_minus_2, slot_2);
    instr->GetOrCreateParallelMove(Instruction::FIRST_GAP_POSITION, c.zone())
        ->AddMove(slot_minus_1, slot_3);

    c.CheckAssembleTailCallGaps(instr, first_slot + 4,
                                CodeGeneratorTester::kStackSlotPush);
    c.Disassemble();
  }

  {
    // Generate a mix of stack and register pushes.
    CodeGeneratorTester c;
    Instruction* instr = Instruction::New(c.zone(), kArchNop);
    instr->GetOrCreateParallelMove(Instruction::FIRST_GAP_POSITION, c.zone())
        ->AddMove(slot_minus_2, slot_0);
    instr->GetOrCreateParallelMove(Instruction::FIRST_GAP_POSITION, c.zone())
        ->AddMove(r1, slot_1);
    instr->GetOrCreateParallelMove(Instruction::FIRST_GAP_POSITION, c.zone())
        ->AddMove(slot_minus_1, slot_2);
    instr->GetOrCreateParallelMove(Instruction::FIRST_GAP_POSITION, c.zone())
        ->AddMove(r0, slot_3);

    c.CheckAssembleTailCallGaps(instr, first_slot + 4,
                                CodeGeneratorTester::kScalarPush);
    c.Disassemble();
  }
}

}  // namespace compiler
}  // namespace internal
}  // namespace v8
