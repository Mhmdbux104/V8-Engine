// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stddef.h>
#include <stdint.h>

#include "src/compilation-info.h"
#include "src/compiler/graph.h"
#include "src/compiler/instruction-selector.h"
#include "src/compiler/linkage.h"
#include "src/compiler/node.h"
#include "src/compiler/operator.h"
#include "src/compiler/pipeline.h"
#include "src/compiler/raw-machine-assembler.h"
#include "src/machine-type.h"
#include "src/objects-inl.h"
#include "src/objects.h"
#include "src/simulator.h"
#include "src/zone/accounting-allocator.h"
#include "src/zone/zone.h"
#include "test/fuzzer/fuzzer-support.h"

namespace v8 {
namespace internal {
namespace compiler {
namespace fuzzer {

static constexpr int kNumTypes = 4;

class InputProvider {
 public:
  InputProvider(const uint8_t* data, size_t size)
      : data_(data), size_(size), offset_(0) {}

  int numNonZeroBytes(int limit) {
    size_t index;
    for (index = offset_; index < size_; ++index) {
      if (data_[index] % limit == 0) break;
    }
    return static_cast<int>(index - offset_);
  }

  int nextInt8(int limit) {
    DCHECK_LE(limit, std::numeric_limits<uint8_t>::max());
    if (offset_ == size_) return 0;
    return static_cast<int>(data_[offset_++]) % limit;
  }

  int nextInt32(int limit) {
    DCHECK_LE(limit, std::numeric_limits<uint32_t>::max());
    if (offset_ + sizeof(uint32_t) > size_) return 0;
    int result = ReadLittleEndianValue<int>(&data_[offset_]);
    offset_ += sizeof(uint32_t);
    return result % limit;
  }

 private:
  const uint8_t* data_;
  size_t size_;
  size_t offset_;
};

MachineType RandomType(InputProvider* input) {
  switch (input->nextInt8(kNumTypes)) {
    case 0:
#if (!V8_TARGET_ARCH_32_BIT)
      return MachineType::Int64();
// Else fall through.
#endif
    case 1:
      return MachineType::Int32();
    case 2:
      return MachineType::Float32();
    case 3:
      return MachineType::Float64();
    default:
      UNREACHABLE();
  }
}

bool is_float(MachineType type) {
  MachineRepresentation rep = type.representation();
  return rep == MachineRepresentation::kFloat32 ||
         rep == MachineRepresentation::kFloat64;
}

int num_registers(MachineType type) {
  const RegisterConfiguration* config = RegisterConfiguration::Default();
  switch (type.representation()) {
    case MachineRepresentation::kWord32:
    case MachineRepresentation::kWord64:
      return config->num_allocatable_general_registers();
    case MachineRepresentation::kFloat32:
      return config->num_allocatable_float_registers();
    case MachineRepresentation::kFloat64:
      return config->num_allocatable_double_registers();
    default:
      UNREACHABLE();
  }
}

int size(MachineType type) {
  return 1 << ElementSizeLog2Of(type.representation());
}

int index(MachineType type) { return static_cast<int>(type.representation()); }

const int* codes(MachineType type) {
  const RegisterConfiguration* config = RegisterConfiguration::Default();
  switch (type.representation()) {
    case MachineRepresentation::kWord32:
    case MachineRepresentation::kWord64:
      return config->allocatable_general_codes();
    case MachineRepresentation::kFloat32:
      return config->allocatable_float_codes();
    case MachineRepresentation::kFloat64:
      return config->allocatable_double_codes();
    default:
      UNREACHABLE();
  }
}

LinkageLocation alloc(MachineType type, int* int_count, int* float_count,
                      int* stack_slots) {
  int* count = is_float(type) ? float_count : int_count;
  int reg_code = *count;
#if V8_TARGET_ARCH_ARM
  // Allocate floats using a double register, but modify the code to
  // reflect how ARM FP registers alias.
  if (type == MachineType::Float32()) {
    reg_code *= 2;
  }
#endif
  LinkageLocation location = LinkageLocation::ForAnyRegister();  // Dummy.
  if (reg_code < num_registers(type)) {
    location = LinkageLocation::ForRegister(codes(type)[reg_code], type);
  } else {
    location = LinkageLocation::ForCallerFrameSlot(-*stack_slots - 1, type);
    *stack_slots += std::max(1, size(type) / kPointerSize);
  }
  ++*count;
  return location;
}

Node* Constant(RawMachineAssembler& m, MachineType type, int value) {
  switch (type.representation()) {
    case MachineRepresentation::kWord32:
      return m.Int32Constant(static_cast<int32_t>(value));
    case MachineRepresentation::kWord64:
      return m.Int64Constant(static_cast<int64_t>(value));
    case MachineRepresentation::kFloat32:
      return m.Float32Constant(static_cast<float>(value));
    case MachineRepresentation::kFloat64:
      return m.Float64Constant(static_cast<double>(value));
    default:
      UNREACHABLE();
  }
}

Node* ToInt32(RawMachineAssembler& m, MachineType type, Node* a) {
  switch (type.representation()) {
    case MachineRepresentation::kWord32:
      return a;
    case MachineRepresentation::kWord64:
      return m.TruncateInt64ToInt32(a);
    case MachineRepresentation::kFloat32:
      return m.TruncateFloat32ToInt32(a);
    case MachineRepresentation::kFloat64:
      return m.RoundFloat64ToInt32(a);
    default:
      UNREACHABLE();
  }
}

CallDescriptor* CreateRandomCallDescriptor(Zone* zone, int return_count,
                                           int param_count,
                                           InputProvider* input) {
  LocationSignature::Builder locations(zone, return_count, param_count);

  int stack_slots = 0;
  int int_params = 0;
  int float_params = 0;
  for (int i = 0; i < param_count; i++) {
    MachineType type = RandomType(input);
    LinkageLocation location =
        alloc(type, &int_params, &float_params, &stack_slots);
    locations.AddParam(location);
  }
  // Read the end byte of the parameters.
  input->nextInt8(1);

  int stack_params = stack_slots;
  int int_returns = 0;
  int float_returns = 0;
  for (int i = 0; i < return_count; i++) {
    MachineType type = RandomType(input);
    LinkageLocation location =
        alloc(type, &int_returns, &float_returns, &stack_slots);
    locations.AddReturn(location);
  }
  int stack_returns = stack_slots - stack_params;

  MachineType target_type = MachineType::AnyTagged();
  LinkageLocation target_loc = LinkageLocation::ForAnyRegister(target_type);
  return new (zone) CallDescriptor(       // --
      CallDescriptor::kCallCodeObject,    // kind
      target_type,                        // target MachineType
      target_loc,                         // target location
      locations.Build(),                  // location_sig
      stack_params,                       // on-stack parameter count
      compiler::Operator::kNoProperties,  // properties
      0,                                  // callee-saved registers
      0,                                  // callee-saved fp regs
      CallDescriptor::kNoFlags,           // flags
      "c-call",                           // debug name
      0,                                  // allocatable registers
      stack_returns);                     // on-stack return count
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  v8_fuzzer::FuzzerSupport* support = v8_fuzzer::FuzzerSupport::Get();
  v8::Isolate* isolate = support->GetIsolate();
  i::Isolate* i_isolate = reinterpret_cast<Isolate*>(isolate);
  v8::Isolate::Scope isolate_scope(isolate);
  v8::HandleScope handle_scope(isolate);
  v8::Context::Scope context_scope(support->GetContext());
  v8::TryCatch try_catch(isolate);
  v8::internal::AccountingAllocator allocator;
  Zone zone(&allocator, ZONE_NAME);

  InputProvider input(data, size);
  // Create randomized descriptor.
  int param_count = input.numNonZeroBytes(kNumTypes);
  int return_count = input.numNonZeroBytes(kNumTypes);
  CallDescriptor* desc =
      CreateRandomCallDescriptor(&zone, return_count, param_count, &input);

  if (FLAG_wasm_fuzzer_gen_test) {
    printf("[");
    for (size_t j = 0; j < desc->ParameterCount(); ++j) {
      printf(" %s",
             MachineReprToString(desc->GetParameterType(j).representation()));
    }
    printf(" ] -> [");
    for (size_t j = 0; j < desc->ReturnCount(); ++j) {
      printf(" %s",
             MachineReprToString(desc->GetReturnType(j).representation()));
    }
    printf(" ]\n\n");
  }

  // Count parameters of each type.
  const size_t num_types =
      static_cast<size_t>(MachineRepresentation::kLastRepresentation) + 1;
  std::unique_ptr<int[]> counts(new int[num_types]);
  for (size_t i = 0; i < num_types; ++i) {
    counts[i] = 0;
  }
  for (size_t i = 0; i < desc->ParameterCount(); ++i) {
    ++counts[index(desc->GetParameterType(i))];
  }

  // Generate random inputs.
  std::unique_ptr<int[]> inputs(new int[desc->ParameterCount()]);
  std::unique_ptr<int[]> outputs(new int[desc->ReturnCount()]);
  for (size_t i = 0; i < desc->ParameterCount(); ++i) {
    inputs[i] = input.nextInt32(10000);
  }

  RawMachineAssembler m(i_isolate, new (&zone) Graph(&zone), desc,
                        MachineType::PointerRepresentation(),
                        InstructionSelector::SupportedMachineOperatorFlags());

  // Generate Callee, returning random picks of its parameters.
  typedef Node* Node_ptr;
  std::unique_ptr<Node_ptr[]> params(new Node_ptr[desc->ParameterCount() + 1]);
  std::unique_ptr<Node_ptr[]> returns(new Node_ptr[desc->ReturnCount()]);
  for (size_t i = 0; i < desc->ParameterCount(); ++i) {
    params[i] = m.Parameter(i);
  }
  for (size_t i = 0; i < desc->ReturnCount(); ++i) {
    MachineType type = desc->GetReturnType(i);
    // Find a random same-type parameter to return. Use a constant if none.
    if (counts[index(type)] == 0) {
      returns[i] = Constant(m, type, 42);
      outputs[i] = 42;
    } else {
      int n = input.nextInt8(counts[index(type)]);
      int k;
      for (k = 0;; ++k) {
        if (desc->GetParameterType(k) == desc->GetReturnType(i) && --n < 0) {
          break;
        }
      }
      returns[i] = params[k];
      outputs[i] = inputs[k];
    }
  }
  m.Return(static_cast<int>(desc->ReturnCount()), returns.get());

  CompilationInfo info(ArrayVector("testing"), &zone, Code::STUB);
  Handle<Code> code = Pipeline::GenerateCodeForTesting(&info, i_isolate, desc,
                                                       m.graph(), m.Export());

  // Generate wrapper.
  int expect = 0;

  MachineSignature::Builder sig_builder(&zone, 1, 0);
  sig_builder.AddReturn(MachineType::Int32());

  CallDescriptor* wrapper_desc =
      Linkage::GetSimplifiedCDescriptor(&zone, sig_builder.Build());
  RawMachineAssembler mt(i_isolate, new (&zone) Graph(&zone), wrapper_desc,
                         MachineType::PointerRepresentation(),
                         InstructionSelector::SupportedMachineOperatorFlags());

  params[0] = mt.HeapConstant(code);
  for (size_t i = 0; i < desc->ParameterCount(); ++i) {
    params[i + 1] = Constant(mt, desc->GetParameterType(i), inputs[i]);
  }
  Node* ret_multi =
      mt.AddNode(mt.common()->Call(desc),
                 static_cast<int>(desc->ParameterCount() + 1), params.get());
  Node* ret = Constant(mt, MachineType::Int32(), 0);
  for (size_t i = 0; i < desc->ReturnCount(); ++i) {
    if (input.nextInt8(3) == 0) continue;  // Skip random outputs.
    Node* x = (desc->ReturnCount() == 1)
                  ? ret_multi
                  : mt.AddNode(mt.common()->Projection(i), ret_multi);
    ret = mt.Int32Add(ret, ToInt32(mt, desc->GetReturnType(i), x));
    expect += outputs[i];
  }
  mt.Return(ret);

  // Call the wrapper.
  CompilationInfo wrapper_info(ArrayVector("wrapper"), &zone, Code::STUB);
  Handle<Code> wrapper_code = Pipeline::GenerateCodeForTesting(
      &wrapper_info, i_isolate, wrapper_desc, mt.graph(), mt.Export());
  auto fn =
      GeneratedCode<int32_t>::FromAddress(i_isolate, wrapper_code->entry());
  int result = fn.Call();

  CHECK_EQ(expect, result);
  return 0;
}

}  // namespace fuzzer
}  // namespace compiler
}  // namespace internal
}  // namespace v8
