// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/well-known-imports.h"

#include "src/wasm/wasm-code-manager.h"

namespace v8::internal::wasm {

void WellKnownImportsList::Update(const std::vector<WellKnownImport>& entries,
                                  NativeModule* native_module) {
  DCHECK_EQ(entries.size(), static_cast<size_t>(size_));
  bool clear_code = false;
  {
    base::MutexGuard lock(&mutex_);
    for (size_t i = 0; i < entries.size(); i++) {
      WellKnownImport entry = entries[i];
      DCHECK(entry != WellKnownImport::kUninstantiated);
      WellKnownImport old = statuses_[i];
      if (old == WellKnownImport::kGeneric) continue;
      if (old == entry) continue;
      if (old == WellKnownImport::kUninstantiated) {
        statuses_[i] = entry;
      } else {
        statuses_[i] = WellKnownImport::kGeneric;
        clear_code = true;
      }
    }
  }
  if (clear_code) {
    native_module->RemoveCompiledCode(
        NativeModule::RemoveFilter::kRemoveTurbofanCode);
  }
}

void WellKnownImportsList::Initialize(
    const std::vector<WellKnownImport>& entries) {
  DCHECK_EQ(entries.size(), static_cast<size_t>(size_));
  for (size_t i = 0; i < entries.size(); i++) {
    DCHECK_EQ(WellKnownImport::kUninstantiated, statuses_[i]);
    statuses_[i] = entries[i];
  }
}

}  // namespace v8::internal::wasm
