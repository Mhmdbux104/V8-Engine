// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_JS_CROSS_HEAP_REMEMBERED_SET_H_
#define V8_HEAP_CPPGC_JS_CROSS_HEAP_REMEMBERED_SET_H_

#include <vector>

#include "include/v8-local-handle.h"
#include "include/v8-persistent-handle.h"
#include "src/base/macros.h"

#if CPPGC_IS_STANDALONE
static_assert(
    false, "V8 targets can not be built with cppgc_is_standalone set to true.");
#endif

namespace cppgc::internal {
class HeapBase;
}

namespace v8::internal {

// The class is used to remember V8 to Oilpan references.
class V8_EXPORT_PRIVATE CrossHeapRememberedSet final {
 public:
  explicit CrossHeapRememberedSet(cppgc::internal::HeapBase& heap_base)
      : heap_base_(heap_base) {}

  CrossHeapRememberedSet(const CrossHeapRememberedSet&) = delete;
  CrossHeapRememberedSet(CrossHeapRememberedSet&&) = delete;

  void RememberIfYoung(Isolate& isolate, Local<v8::Object> v8_obj,
                       void* cppgc_object);
  void Reset();

  template <typename F>
  void Visit(Isolate&, F);

  bool IsEmpty() const { return remembered_v8_to_cppgc_references_.empty(); }

 private:
  cppgc::internal::HeapBase& heap_base_;
  std::vector<Global<v8::Object>> remembered_v8_to_cppgc_references_;
};

template <typename F>
void CrossHeapRememberedSet::Visit(Isolate& isolate, F f) {
  for (auto& obj : remembered_v8_to_cppgc_references_) {
    f(obj.Get(reinterpret_cast<v8::Isolate*>(&isolate)));
  }
}

}  // namespace v8::internal

#endif  //  V8_HEAP_CPPGC_JS_CROSS_HEAP_REMEMBERED_SET_H_
