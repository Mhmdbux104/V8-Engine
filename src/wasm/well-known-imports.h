// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#ifndef V8_WASM_WELL_KNOWN_IMPORTS_H_
#define V8_WASM_WELL_KNOWN_IMPORTS_H_

#include "src/base/atomicops.h"
#include "src/base/platform/mutex.h"
#include "src/common/globals.h"
#include "src/compiler/wasm-compiler.h"

namespace v8::internal::wasm {

using compiler::well_known_import_t;
using compiler::WellKnownImport;
using atomic_well_known_import_t = base::Atomic8;
static_assert(sizeof(well_known_import_t) ==
              sizeof(atomic_well_known_import_t));

class NativeModule;

class WellKnownImportsList {
 public:
  explicit WellKnownImportsList(int size)
      :
#if DEBUG
        size_(size),
#endif
        statuses_(new WellKnownImport[size]) {
    std::fill_n(statuses_, size, WellKnownImport::kUninstantiated);
  }

  ~WellKnownImportsList() { delete[] statuses_; }

  WellKnownImport get(int index) {
    DCHECK_LT(index, size_);
    const atomic_well_known_import_t* address =
        reinterpret_cast<const atomic_well_known_import_t*>(&statuses_[index]);
    return static_cast<WellKnownImport>(v8::base::Relaxed_Load(address));
  }

  void Update(const std::vector<WellKnownImport>& entries,
              NativeModule* native_module);

  // Intended for deserialization. Does not check consistency with code.
  void Initialize(const std::vector<WellKnownImport>& entries);

  // If you need this mutex and the NativeModule's allocation_mutex_, always
  // get the latter first.
  base::Mutex* mutex() { return &mutex_; }

 private:
  base::Mutex mutex_;
#if DEBUG
  int size_;
#endif
  WellKnownImport* statuses_;
};

}  // namespace v8::internal::wasm

#endif  // V8_WASM_WELL_KNOWN_IMPORTS_H_
