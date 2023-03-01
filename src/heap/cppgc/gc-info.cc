// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "include/cppgc/internal/gc-info.h"

#include "include/cppgc/internal/name-trait.h"
#include "include/v8config.h"
#include "src/heap/cppgc/gc-info-table.h"

namespace cppgc {
namespace internal {

namespace {

HeapObjectName GetHiddenName(const void*, HeapObjectNameForUnnamedObject) {
  return {NameProvider::kHiddenName, true};
}

}  // namespace

// static
void EnsureGCInfoIndexTrait::EnsureGCInfoIndexPolymorphic(
    std::atomic<GCInfoIndex>& registered_index, TraceCallback trace_callback,
    FinalizationCallback finalization_callback, NameCallback name_callback,
    TryFinalizeCallback try_finalize_callback) {
  GlobalGCInfoTable::GetMutable().RegisterNewGCInfo(
      registered_index, {finalization_callback, trace_callback, name_callback,
                         try_finalize_callback, true});
}

// static
void EnsureGCInfoIndexTrait::EnsureGCInfoIndexPolymorphic(
    std::atomic<GCInfoIndex>& registered_index, TraceCallback trace_callback,
    FinalizationCallback finalization_callback,
    TryFinalizeCallback try_finalize_callback) {
  GlobalGCInfoTable::GetMutable().RegisterNewGCInfo(
      registered_index, {finalization_callback, trace_callback, GetHiddenName,
                         try_finalize_callback, true});
}

// static
void EnsureGCInfoIndexTrait::EnsureGCInfoIndexPolymorphic(
    std::atomic<GCInfoIndex>& registered_index, TraceCallback trace_callback,
    NameCallback name_callback, TryFinalizeCallback try_finalize_callback) {
  GlobalGCInfoTable::GetMutable().RegisterNewGCInfo(
      registered_index,
      {nullptr, trace_callback, name_callback, try_finalize_callback, true});
}

// static
void EnsureGCInfoIndexTrait::EnsureGCInfoIndexPolymorphic(
    std::atomic<GCInfoIndex>& registered_index, TraceCallback trace_callback,
    TryFinalizeCallback try_finalize_callback) {
  GlobalGCInfoTable::GetMutable().RegisterNewGCInfo(
      registered_index,
      {nullptr, trace_callback, GetHiddenName, try_finalize_callback, true});
}

// static
void EnsureGCInfoIndexTrait::EnsureGCInfoIndexNonPolymorphic(
    std::atomic<GCInfoIndex>& registered_index, TraceCallback trace_callback,
    FinalizationCallback finalization_callback, NameCallback name_callback,
    TryFinalizeCallback try_finalize_callback) {
  GlobalGCInfoTable::GetMutable().RegisterNewGCInfo(
      registered_index,
      {nullptr, trace_callback, GetHiddenName, try_finalize_callback, true});
}

// static
void EnsureGCInfoIndexTrait::EnsureGCInfoIndexNonPolymorphic(
    std::atomic<GCInfoIndex>& registered_index, TraceCallback trace_callback,
    FinalizationCallback finalization_callback,
    TryFinalizeCallback try_finalize_callback) {
  GlobalGCInfoTable::GetMutable().RegisterNewGCInfo(
      registered_index,
      {nullptr, trace_callback, GetHiddenName, try_finalize_callback, true});
}

// static
void EnsureGCInfoIndexTrait::EnsureGCInfoIndexNonPolymorphic(
    std::atomic<GCInfoIndex>& registered_index, TraceCallback trace_callback,
    NameCallback name_callback, TryFinalizeCallback try_finalize_callback) {
  GlobalGCInfoTable::GetMutable().RegisterNewGCInfo(
      registered_index,
      {nullptr, trace_callback, name_callback, try_finalize_callback, true});
}

// static
void EnsureGCInfoIndexTrait::EnsureGCInfoIndexNonPolymorphic(
    std::atomic<GCInfoIndex>& registered_index, TraceCallback trace_callback,
    TryFinalizeCallback try_finalize_callback) {
  GlobalGCInfoTable::GetMutable().RegisterNewGCInfo(
      registered_index,
      {nullptr, trace_callback, GetHiddenName, try_finalize_callback, true});
}

}  // namespace internal
}  // namespace cppgc
