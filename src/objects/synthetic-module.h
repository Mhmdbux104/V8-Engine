// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_SYNTHETIC_MODULE_H_
#define V8_OBJECTS_SYNTHETIC_MODULE_H_

#include "src/objects/module.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

// The runtime representation of a Synthetic Module, a module through which
// embedders can define their own module types.
// https://heycam.github.io/webidl/#synthetic-module-records
class SyntheticModule : public Module {
  friend class Module;

 public:
  NEVER_READ_ONLY_SPACE
  DECL_CAST(SyntheticModule)
  DECL_VERIFIER(SyntheticModule)
  DECL_PRINTER(SyntheticModule)

  // The list of all names exported by this module
  DECL_ACCESSORS(export_names, FixedArray)

  static void SetExport(Isolate* isolate, Handle<SyntheticModule> module,
                        Handle<String> export_name,
                        Handle<Object> export_value);

  // Layout description.
#define SYNTHETIC_MODULE_FIELDS(V)   \
  V(kExportNamesOffset, kTaggedSize) \
  /* Total size. */                  \
  V(kSize, 0)

  DEFINE_FIELD_OFFSET_CONSTANTS(Module::kSize, SYNTHETIC_MODULE_FIELDS)
#undef SCRIPT_MODULE_FIELDS

  using BodyDescriptor = SubclassBodyDescriptor<
      Module::BodyDescriptor,
      FixedBodyDescriptor<kExportNamesOffset, kSize, kSize>>;

 private:
  static V8_WARN_UNUSED_RESULT MaybeHandle<Cell> ResolveExport(
      Isolate* isolate, Handle<SyntheticModule> module,
      Handle<String> module_specifier, Handle<String> export_name,
      MessageLocation loc, bool must_resolve, ResolveSet* resolve_set);

  static V8_WARN_UNUSED_RESULT bool PrepareInstantiate(
      Isolate* isolate, Handle<SyntheticModule> module,
      v8::Local<v8::Context> context, v8::Module::ResolveCallback callback);
  static V8_WARN_UNUSED_RESULT bool FinishInstantiate(
      Isolate* isolate, Handle<SyntheticModule> module);

  static V8_WARN_UNUSED_RESULT MaybeHandle<Object> Evaluate(
      Isolate* isolate, Handle<SyntheticModule> module);

  static void Reset(Isolate* isolate, Handle<SyntheticModule> module);

  OBJECT_CONSTRUCTORS(SyntheticModule, Module);
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_SYNTHETIC_MODULE_H_
