// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/memory-measurement.h"

#include "include/v8.h"
#include "src/api/api-inl.h"
#include "src/api/api.h"
#include "src/execution/isolate-inl.h"
#include "src/execution/isolate.h"
#include "src/heap/factory-inl.h"
#include "src/heap/factory.h"
#include "src/objects/js-promise-inl.h"
#include "src/objects/js-promise.h"

namespace v8 {
namespace internal {

MemoryMeasurement::MemoryMeasurement(Isolate* isolate) : isolate_(isolate) {}

namespace {

class MemoryMeasurementResultBuilder {
 public:
  MemoryMeasurementResultBuilder(Isolate* isolate, Factory* factory)
      : isolate_(isolate), factory_(factory), include_other_(false) {
    result_ = NewJSObject();
  }

  Handle<JSObject> NewResult(size_t estimate, size_t lower_bound,
                             size_t upper_bound) {
    Handle<JSObject> result = NewJSObject();
    Handle<Object> estimate_obj = NewNumber(estimate);
    AddProperty(result, factory_->jsMemoryEstimate_string(), estimate_obj);
    Handle<Object> range = NewRange(lower_bound, upper_bound);
    AddProperty(result, factory_->jsMemoryRange_string(), range);
    return result;
  }

  void AddTotal(size_t estimate, size_t lower_bound, size_t upper_bound) {
    AddProperty(result_, factory_->total_string(),
                NewResult(estimate, lower_bound, upper_bound));
  }

  void AddCurrent(size_t estimate, size_t lower_bound, size_t upper_bound) {
    AddProperty(result_, factory_->current_string(),
                NewResult(estimate, lower_bound, upper_bound));
    include_other_ = true;
  }

  void AddOther(size_t estimate, size_t lower_bound, size_t upper_bound) {
    DCHECK(include_other_);
    other_.push_back(NewResult(estimate, lower_bound, upper_bound));
  }

  Handle<JSObject> Build() {
    if (include_other_) {
      Handle<FixedArray> elements =
          factory_->NewFixedArray(static_cast<int>(other_.size()));
      for (int i = 0; i < static_cast<int>(other_.size()); ++i) {
        elements->set(i, *other_[i]);
      }
      Handle<JSArray> other = factory_->NewJSArrayWithElements(elements);
      AddProperty(result_, factory_->other_string(), other);
    }
    return result_;
  }

 private:
  Handle<Object> NewNumber(size_t value) {
    return factory_->NewNumberFromSize(value);
  }

  Handle<JSObject> NewJSObject() {
    return factory_->NewJSObject(isolate_->object_function());
  }

  Handle<JSArray> NewRange(size_t lower_bound, size_t upper_bound) {
    Handle<Object> lower = NewNumber(lower_bound);
    Handle<Object> upper = NewNumber(upper_bound);
    Handle<FixedArray> elements = factory_->NewFixedArray(2);
    elements->set(0, *lower);
    elements->set(1, *upper);
    return factory_->NewJSArrayWithElements(elements);
  }

  void AddProperty(Handle<JSObject> object, Handle<String> name,
                   Handle<Object> value) {
    JSObject::AddProperty(isolate_, object, name, value, NONE);
  }

  Isolate* isolate_;
  Factory* factory_;
  Handle<JSObject> result_;
  std::vector<Handle<JSObject>> other_;
  bool include_other_;
};

}  // anonymous namespace

Handle<JSPromise> MemoryMeasurement::EnqueueRequest(
    std::vector<Handle<NativeContext>> contexts, v8::MeasureMemoryMode mode) {
  Handle<JSPromise> promise = isolate_->factory()->NewJSPromise();
  int length = static_cast<int>(contexts.size());
  Handle<WeakFixedArray> weak_contexts =
      isolate_->factory()->NewWeakFixedArray(length);
  for (int i = 0; i < length; ++i) {
    weak_contexts->Set(i, HeapObjectReference::Weak(*contexts[i]));
  }
  Handle<JSPromise> global_promise =
      isolate_->global_handles()->Create(*promise);
  Handle<WeakFixedArray> global_weak_contexts =
      isolate_->global_handles()->Create(*weak_contexts);
  Request request = {global_promise, global_weak_contexts,
                     std::vector<size_t>(length), 0u, mode};
  received_.push_back(request);
  return promise;
}

std::vector<Address> MemoryMeasurement::StartProcessing() {
  std::unordered_set<Address> unique_contexts;
  DCHECK(processing_.empty());
  processing_ = std::move(received_);
  for (const auto& request : processing_) {
    Handle<WeakFixedArray> contexts = request.contexts;
    for (int i = 0; i < contexts->length(); i++) {
      HeapObject context;
      if (contexts->Get(i).GetHeapObject(&context)) {
        unique_contexts.insert(context.ptr());
      }
    }
  }
  return std::vector<Address>(unique_contexts.begin(), unique_contexts.end());
}

void MemoryMeasurement::FinishProcessing(const NativeContextStats& stats) {
  while (!processing_.empty()) {
    Request request = processing_.front();
    processing_.pop_front();
    for (int i = 0; i < static_cast<int>(request.sizes.size()); i++) {
      HeapObject context;
      if (!request.contexts->Get(i).GetHeapObject(&context)) {
        continue;
      }
      request.sizes[i] = stats.Get(context.ptr());
    }
    done_.push_back(request);
  }
}

void MemoryMeasurement::ReportResults() {
  while (!done_.empty()) {
    Request request = done_.front();
    done_.pop_front();
    HandleScope handle_scope(isolate_);
    HeapObject raw_context;
    if (!request.contexts->Get(0).GetHeapObject(&raw_context)) {
      continue;
    }
    v8::Local<v8::Context> context(
        Utils::Convert<HeapObject, v8::Context>(handle(raw_context, isolate_)));
    v8::Context::Scope context_scope(context);
    size_t total = 0;
    for (size_t size : request.sizes) {
      total += size;
    }
    MemoryMeasurementResultBuilder result_builder(isolate_,
                                                  isolate_->factory());
    result_builder.AddTotal(total, total, total + request.shared);
    if (request.mode == v8::MeasureMemoryMode::kDetailed) {
      result_builder.AddCurrent(request.sizes[0], request.sizes[0],
                                request.sizes[0] + request.shared);
      for (size_t i = 1; i < request.sizes.size(); i++) {
        if (request.sizes[i] > 0) {
          result_builder.AddOther(request.sizes[i], request.sizes[i],
                                  request.sizes[i] + request.shared);
        }
      }
    }
    Handle<JSObject> result = result_builder.Build();
    JSPromise::Resolve(request.promise, result).ToHandleChecked();
  }
}

bool NativeContextInferrer::InferForJSFunction(Map map, JSFunction function,
                                               Address* native_context) {
  if (function.has_context()) {
    *native_context = function.context().native_context().ptr();
    return true;
  }
  return false;
}

bool NativeContextInferrer::InferForJSObject(Map map, JSObject object,
                                             Address* native_context) {
  if (map.instance_type() == JS_GLOBAL_OBJECT_TYPE) {
    Object maybe_context =
        JSGlobalObject::cast(object).native_context_unchecked();
    if (maybe_context.IsNativeContext()) {
      *native_context = maybe_context.ptr();
      return true;
    }
  }
  return false;
}

void NativeContextStats::Clear() { size_by_context_.clear(); }

void NativeContextStats::Merge(const NativeContextStats& other) {
  for (const auto& it : other.size_by_context_) {
    size_by_context_[it.first] += it.second;
  }
}

void NativeContextStats::Print() {
  std::vector<std::pair<size_t, Address>> size_context_list;
  std::sort(size_context_list.rbegin(), size_context_list.rend());
  for (const auto& it : size_context_list) {
    NativeContext context = NativeContext::cast(Object(it.second));
    PrintF("NativeContext %zx [", context.ptr());
    context.security_token().Print();
    PrintF("]: %zuKB\n", it.first / KB);
  }
}

}  // namespace internal
}  // namespace v8
