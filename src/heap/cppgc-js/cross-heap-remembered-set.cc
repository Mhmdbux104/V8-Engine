// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc-js/cross-heap-remembered-set.h"

#include "src/heap/cppgc/heap-page.h"

namespace v8::internal {

void CrossHeapRememberedSet::RememberIfYoung(v8::internal::Isolate& isolate,
                                             v8::Local<v8::Object> v8_obj,
                                             void* cppgc_object) {
  // TODO: JSAPIObject.
  if (!cppgc_object) return;
  auto* page =
      cppgc::internal::BasePage::FromInnerAddress(&heap_base_, cppgc_object);
  // Fix.
  if (!page) return;
  auto& value_hoh = page->ObjectHeaderFromInnerAddress(cppgc_object);
  if (!value_hoh.IsYoung()) return;
  remembered_v8_to_cppgc_references_.push_back(
      v8::Global<v8::Object>(reinterpret_cast<v8::Isolate*>(&isolate), v8_obj));
}

void CrossHeapRememberedSet::Reset() {
  remembered_v8_to_cppgc_references_.clear();
  remembered_v8_to_cppgc_references_.shrink_to_fit();
}

}  // namespace v8::internal
