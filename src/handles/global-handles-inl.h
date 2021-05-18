// Copyright 2006-2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HANDLES_GLOBAL_HANDLES_INL_H_
#define V8_HANDLES_GLOBAL_HANDLES_INL_H_

#include "src/execution/isolate.h"
#include "src/handles/global-handles.h"

namespace v8 {
namespace internal {

template <typename T>
WeakHandle<T>::WeakHandle(Handle<T> handle, Isolate* isolate) {
  auto global_handle = isolate->global_handles()->Create(*handle);
  location_ = std::make_unique<Address*>(global_handle.location());
  GlobalHandles::MakeWeak(location_.get());
}

template <typename T>
WeakHandle<T>::~WeakHandle() {
  if (location_.get()) {
    i::GlobalHandles::Destroy(*location_);
    location_.reset(nullptr);
  }
}

template <typename T>
MaybeHandle<T> WeakHandle<T>::handle() const {
  if (location_.get()) {
    return MaybeHandle<T>(Handle<T>(*location_));
  } else {
    return MaybeHandle<T>(kNullMaybeHandle);
  }
}

}  // namespace internal
}  // namespace v8

#endif  // V8_HANDLES_GLOBAL_HANDLES_INL_H_
