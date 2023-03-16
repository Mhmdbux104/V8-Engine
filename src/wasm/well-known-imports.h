// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#if !V8_ENABLE_WEBASSEMBLY
#error This header should only be included if WebAssembly is enabled.
#endif  // !V8_ENABLE_WEBASSEMBLY

#ifndef V8_WASM_WELL_KNOWN_IMPORTS_H_
#define V8_WASM_WELL_KNOWN_IMPORTS_H_

#include <memory>

#include "src/base/atomicops.h"
#include "src/base/platform/mutex.h"
#include "src/common/globals.h"

namespace v8::internal::wasm {

using well_known_import_t = uint8_t;
using atomic_well_known_import_t = base::Atomic8;
static_assert(sizeof(well_known_import_t) ==
              sizeof(atomic_well_known_import_t));

enum class WellKnownImport : well_known_import_t {
  kUninstantiated,
  kGeneric,
  kStringToLowerCaseStringref,
};

class NativeModule;

class WellKnownImportsList {
 public:
  WellKnownImportsList() = default;

  // Regular initialization. Allocates size-dependent internal data.
  void Initialize(int size) {
#if DEBUG
    DCHECK_EQ(-1, size_);
    size_ = size;
#endif
    statuses_.reset(new WellKnownImport[size]);
    std::fill_n(statuses_.get(), size, WellKnownImport::kUninstantiated);
  }

  // Intended for deserialization. Does not check consistency with code.
  void Initialize(const std::vector<WellKnownImport>& entries);

  WellKnownImport get(int index) {
    DCHECK_LT(index, size_);
    const atomic_well_known_import_t* address =
        reinterpret_cast<const atomic_well_known_import_t*>(&statuses_[index]);
    return static_cast<WellKnownImport>(v8::base::Relaxed_Load(address));
  }

  void Update(const std::vector<WellKnownImport>& entries,
              NativeModule* native_module);

  // If you need this mutex and the NativeModule's allocation_mutex_, always
  // get the latter first.
  base::Mutex* mutex() { return &mutex_; }

 private:
  base::Mutex mutex_;
#if DEBUG
  int size_{-1};
#endif
  std::unique_ptr<WellKnownImport[]> statuses_;
};

}  // namespace v8::internal::wasm

#endif  // V8_WASM_WELL_KNOWN_IMPORTS_H_
