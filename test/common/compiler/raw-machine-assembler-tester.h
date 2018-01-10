// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef RAW_MACHINE_ASSEMBLER_TESTER_H
#define RAW_MACHINE_ASSEMBLER_TESTER_H

#include "src/compiler/raw-machine-assembler.h"
#include "src/machine-type.h"
#include "src/objects-inl.h"
#include "test/common/compiler/call-tester.h"

namespace v8 {
namespace internal {
namespace compiler {

template <typename ReturnType>
class RawMachineAssemblerTesterBase : public CallHelper<ReturnType>,
                                      public RawMachineAssembler {
 public:
  RawMachineAssemblerTesterBase(Isolate* isolate, Zone* zone,
                                MachineType p0 = MachineType::None(),
                                MachineType p1 = MachineType::None(),
                                MachineType p2 = MachineType::None(),
                                MachineType p3 = MachineType::None(),
                                MachineType p4 = MachineType::None())
      : CallHelper<ReturnType>(
            isolate, CSignature::New(zone, MachineTypeForC<ReturnType>(), p0,
                                     p1, p2, p3, p4)),
        RawMachineAssembler(
            isolate, new (zone) Graph(zone),
            Linkage::GetSimplifiedCDescriptor(
                zone,
                CSignature::New(zone, MachineTypeForC<ReturnType>(), p0, p1, p2,
                                p3, p4),
                true),
            MachineType::PointerRepresentation(),
            InstructionSelector::SupportedMachineOperatorFlags(),
            InstructionSelector::AlignmentRequirements()),
        isolate_(isolate),
        zone_(zone) {}

  virtual ~RawMachineAssemblerTesterBase() {}

  void CheckNumber(double expected, Object* number) {
    CHECK(this->isolate()->factory()->NewNumber(expected)->SameValue(number));
  }

  void CheckString(const char* expected, Object* string) {
    CHECK(
        this->isolate()->factory()->InternalizeUtf8String(expected)->SameValue(
            string));
  }

  void GenerateCode() { Generate(); }

  Handle<Code> GetCode() {
    Generate();
    return code_.ToHandleChecked();
  }

 protected:
  virtual byte* Generate() {
    if (code_.is_null()) {
      Schedule* schedule = this->Export();
      CallDescriptor* call_descriptor = this->call_descriptor();
      Graph* graph = this->graph();
      CompilationInfo info(ArrayVector("testing"), zone_, Code::STUB);
      code_ = Pipeline::GenerateCodeForTesting(&info, isolate_, call_descriptor,
                                               graph, schedule);
    }
    return this->code_.ToHandleChecked()->entry();
  }

 private:
  Isolate* isolate_;
  Zone* zone_;
  MaybeHandle<Code> code_;
};

}  // namespace compiler
}  // namespace internal
}  // namespace v8

#endif /* !RAW_MACHINE_ASSEMBLER_TESTER_H */
