// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/gc-info.h"
#include "include/v8config.h"
#include "src/heap/cppgc/gc-info-table.h"

namespace cppgc {
namespace internal {

RegisteredGCInfoIndex::RegisteredGCInfoIndex(
    FinalizationCallback finalization_callback, bool has_v_table, bool is_mixin)
    : index_(GlobalGCInfoTable::GetMutable().RegisterNewGCInfo(
          {finalization_callback, has_v_table, is_mixin})) {}

}  // namespace internal
}  // namespace cppgc
