// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/execution/off-thread-isolate.h"

#include "src/execution/isolate.h"
#include "src/execution/thread-id.h"
#include "src/handles/handles-inl.h"
#include "src/logging/off-thread-logger.h"

namespace v8 {
namespace internal {

void OffThreadTransferHandleStorage::ConvertFromOffThreadHandleOnFinish() {
  CheckValid();
  DCHECK_EQ(state_, kOffThreadHandle);
  raw_obj_ptr_ = handle_location_ == nullptr ? kNullAddress : *handle_location_;
#ifdef DEBUG
  if (handle_location_ != nullptr) {
    Object obj = Object(*handle_location_);
    // The object has to be a heap object, so that we can represent the null
    // handle as a null HeapObject.
    DCHECK(obj.IsHeapObject());
    DCHECK(Heap::InOffThreadSpace(HeapObject::cast(obj)));
  }
#endif
  state_ = kRawObject;
  CheckValid();
}

void OffThreadTransferHandleStorage::ConvertToHandleOnPublish(
    Isolate* isolate) {
  CheckValid();
  DCHECK_EQ(state_, kRawObject);
  handle_location_ = raw_obj_ptr_ == kNullAddress
                         ? nullptr
                         : handle(Object(raw_obj_ptr_), isolate).location();
  state_ = kHandle;
  CheckValid();
}

#ifdef DEBUG
void OffThreadTransferHandleStorage::CheckValid() {
  Object obj;

  switch (state_) {
    case kHandle:
    case kOffThreadHandle:
      if (handle_location_ == nullptr) return;
      obj = Object(*handle_location_);
      break;
    case kRawObject:
      if (raw_obj_ptr_ == kNullAddress) return;
      obj = Object(raw_obj_ptr_);
      break;
  }

  // The object has to be a heap object, so that we can represent the null
  // handle as a null HeapObject.
  DCHECK(obj.IsHeapObject());

  // The object should be in off-thread space if-and-only-if it is not yet in a
  // main-thread handle.
  DCHECK_EQ(state_ != kHandle, Heap::InOffThreadSpace(HeapObject::cast(obj)));
}
#endif

OffThreadIsolate::OffThreadIsolate(Isolate* isolate, Zone* zone)
    : HiddenOffThreadFactory(isolate),
      heap_(isolate->heap()),
      isolate_(isolate),
      logger_(new OffThreadLogger()),
      handle_zone_(zone),
      off_thread_transfer_handles_head_(nullptr) {}

OffThreadIsolate::~OffThreadIsolate() = default;

void OffThreadIsolate::FinishOffThread() {
  heap()->FinishOffThread();

  OffThreadTransferHandleStorage* storage =
      off_thread_transfer_handles_head_.get();
  while (storage != nullptr) {
    storage->ConvertFromOffThreadHandleOnFinish();
    storage = storage->next();
  }

  handle_zone_ = nullptr;
}

void OffThreadIsolate::Publish(Isolate* isolate) {
  OffThreadTransferHandleStorage* storage =
      off_thread_transfer_handles_head_.get();
  while (storage != nullptr) {
    storage->ConvertToHandleOnPublish(isolate);
    storage = storage->next();
  }

  heap()->Publish(isolate->heap());
}

int OffThreadIsolate::GetNextScriptId() { return isolate_->GetNextScriptId(); }

#if V8_SFI_HAS_UNIQUE_ID
int OffThreadIsolate::GetNextUniqueSharedFunctionInfoId() {
  return isolate_->GetNextUniqueSharedFunctionInfoId();
}
#endif  // V8_SFI_HAS_UNIQUE_ID

bool OffThreadIsolate::NeedsSourcePositionsForProfiling() {
  // TODO(leszeks): Figure out if it makes sense to check this asynchronously.
  return isolate_->NeedsSourcePositionsForProfiling();
}

bool OffThreadIsolate::is_collecting_type_profile() {
  // TODO(leszeks): Figure out if it makes sense to check this asynchronously.
  return isolate_->is_collecting_type_profile();
}

void OffThreadIsolate::PinToCurrentThread() {
  DCHECK(!thread_id_.IsValid());
  thread_id_ = ThreadId::Current();
}

}  // namespace internal
}  // namespace v8
