// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/builtin-compiler.h"

#include "src/builtins/profile-data-reader.h"
#include "src/codegen/optimized-compilation-info.h"
#include "src/compiler/pipeline.h"
#include "src/compiler/turboshaft/phase.h"
#include "src/compiler/turboshaft/pipelines.h"
#include "src/compiler/turboshaft/zone-with-name.h"
#include "src/compiler/zone-stats.h"
#include "src/execution/isolate.h"

namespace v8::internal::compiler::turboshaft {

#if 0
inline constexpr char kBuiltinCompilationZoneName[] =
    "builtin-compilation-zone";

Tagged<Code> BuildWithTurboshaftAssemblerImpl(
    Isolate* isolate, Builtin builtin, TurboshaftAssemblerGenerator generator,
    std::function<compiler::CallDescriptor*(Zone*)> call_descriptor_builder,
    const char* name) {
  HandleScope scope(isolate);
  using namespace compiler::turboshaft;  // NOLINT(build/namespaces)

  compiler::ZoneStats zone_stats(isolate->allocator());
  ZoneWithName<kBuiltinCompilationZoneName> zone(&zone_stats,
                                                 kBuiltinCompilationZoneName);
  OptimizedCompilationInfo info(base::CStrVector(name), zone, CodeKind::BUILTIN,
                                builtin);
  compiler::CallDescriptor* call_descriptor = call_descriptor_builder(zone);

  PipelineData data(&zone_stats, TurboshaftPipelineKind::kTSABuiltin, isolate,
                    &info, BuiltinAssemblerOptions(isolate, builtin));
  data.InitializeBuiltinComponent(call_descriptor);
  data.InitializeGraphComponent(nullptr);
  ZoneWithName<kTempZoneName> temp_zone(&zone_stats, kTempZoneName);
  generator(&data, isolate, data.graph(), temp_zone);

  Handle<Code> code = compiler::Pipeline::GenerateCodeForTurboshaftBuiltin(
                          &data, call_descriptor, builtin, name,
                          ProfileDataFromFile::TryRead(name))
                          .ToHandleChecked();
  return *code;
}
#endif

inline constexpr char kBuiltinCompilationZoneName[] =
    "builtin-compilation-zone";


Handle<Code> BuildWithTurboshaftAssemblerImpl(
    Isolate* isolate, Builtin builtin, TurboshaftAssemblerGenerator generator,
    std::function<compiler::CallDescriptor*(Zone*)> call_descriptor_builder,
    const char* name, const AssemblerOptions& options, CodeKind code_kind,
    std::unique_ptr<turboshaft::CustomPipelineDataComponent> custom_component) {
  using namespace compiler::turboshaft;  // NOLINT(build/namespaces)

  compiler::ZoneStats zone_stats(isolate->allocator());
  ZoneWithName<kBuiltinCompilationZoneName> zone(&zone_stats,
                                                 kBuiltinCompilationZoneName);
  OptimizedCompilationInfo info(base::CStrVector(name), zone, code_kind,
                                builtin);
  compiler::CallDescriptor* call_descriptor = call_descriptor_builder(zone);

  PipelineData data(&zone_stats, TurboshaftPipelineKind::kTSABuiltin, isolate,
                    &info, kNoSourcePosition, options);
  data.InitializeBuiltinComponent(call_descriptor);
  data.InitializeGraphComponent(nullptr);
  if (custom_component) {
    data.InitializeCustomComponent(std::move(custom_component));
  }
  ZoneWithName<kTempZoneName> temp_zone(&zone_stats, kTempZoneName);
  generator(&data, isolate, data.graph(), temp_zone);


  Handle<Code> code = compiler::Pipeline::GenerateCodeForTurboshaftBuiltin(
                          &data, call_descriptor, builtin, name,
                          ProfileDataFromFile::TryRead(name))
                          .ToHandleChecked();
  return code;
}

}  // namespace v8::internal::compiler::turboshaft
