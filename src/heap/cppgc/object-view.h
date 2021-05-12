// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_CPPGC_OBJECT_VIEW_H_
#define V8_HEAP_CPPGC_OBJECT_VIEW_H_

#include "include/v8config.h"
#include "src/heap/cppgc/heap-object-header.h"
#include "src/heap/cppgc/heap-page.h"

namespace cppgc {
namespace internal {

class ObjectView final {
 public:
  V8_INLINE explicit ObjectView(const HeapObjectHeader& header);

  V8_INLINE Address Start() const;
  V8_INLINE Address End() const;
  V8_INLINE size_t Size() const;

 private:
  const HeapObjectHeader& header_;
};

ObjectView::ObjectView(const HeapObjectHeader& header) : header_(header) {
  DCHECK_EQ(Start() + Size(), End());
}

Address ObjectView::Start() const { return header_.ObjectStart(); }

Address ObjectView::End() const {
  return header_.IsLargeObject()
             ? LargePage::From(BasePage::FromPayload(
                                   const_cast<HeapObjectHeader*>(&header_)))
                   ->PayloadEnd()
             : header_.ObjectEnd();
}

size_t ObjectView::Size() const {
  return header_.IsLargeObject()
             ? LargePage::From(BasePage::FromPayload(&header_))->ObjectSize()
             : header_.ObjectSize();
}

}  // namespace internal
}  // namespace cppgc

#endif  // V8_HEAP_CPPGC_OBJECT_VIEW_H_
