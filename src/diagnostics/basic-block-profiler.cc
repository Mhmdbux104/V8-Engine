// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/diagnostics/basic-block-profiler.h"

#include <algorithm>
#include <numeric>
#include <sstream>

#include "src/base/lazy-instance.h"
#include "src/heap/heap-inl.h"
#include "torque-generated/class-definitions-tq-inl.h"

namespace v8 {
namespace internal {

DEFINE_LAZY_LEAKY_OBJECT_GETTER(BasicBlockProfiler, BasicBlockProfiler::Get)

BasicBlockProfiler::Data::Data(size_t n_blocks)
    : block_rpo_numbers_(n_blocks), counts_(n_blocks, 0) {}

void BasicBlockProfiler::Data::SetCode(std::ostringstream* os) {
  code_ = os->str();
}

void BasicBlockProfiler::Data::SetFunctionName(std::unique_ptr<char[]> name) {
  function_name_ = name.get();
}

void BasicBlockProfiler::Data::SetSchedule(std::ostringstream* os) {
  schedule_ = os->str();
}

void BasicBlockProfiler::Data::SetBlockRpoNumber(size_t offset,
                                                 int32_t block_rpo) {
  DCHECK(offset < n_blocks());
  block_rpo_numbers_[offset] = block_rpo;
}

void BasicBlockProfiler::Data::ResetCounts() {
  for (size_t i = 0; i < n_blocks(); ++i) {
    counts_[i] = 0;
  }
}

void BasicBlockProfiler::AddData(
    std::unique_ptr<BasicBlockProfiler::Data> data) {
  base::MutexGuard lock(&data_list_mutex_);
  data_list_.push_back(std::move(data));
}

namespace {
std::string MaybeCopyStringFromJSHeap(Handle<PrimitiveHeapObject> source) {
  std::string result;
  if (source->IsString()) {
    result = String::cast(*source).ToCString().get();
  }
  return result;
}

Handle<String> CopyStringToJSHeap(const std::string& source, Isolate* isolate) {
  return isolate->factory()->NewStringFromAsciiChecked(source.c_str(),
                                                       AllocationType::kOld);
}
}  // namespace

BasicBlockProfiler::Data::Data(Handle<BasicBlockProfilingData> js_heap_data,
                               Isolate* isolate) {
  function_name_ =
      MaybeCopyStringFromJSHeap(handle(js_heap_data->name(), isolate));
  schedule_ =
      MaybeCopyStringFromJSHeap(handle(js_heap_data->schedule(), isolate));
  code_ = MaybeCopyStringFromJSHeap(handle(js_heap_data->code(), isolate));
  Handle<HeapObject> counts_or_undefined(js_heap_data->counts(), isolate);
  if (counts_or_undefined->IsByteArray()) {
    Handle<ByteArray> counts = Handle<ByteArray>::cast(counts_or_undefined);
    for (int i = 0; i < counts->length() / kInt32Size; ++i) {
      counts_.push_back(counts->get_uint32(i));
    }
  }
  Handle<HeapObject> rpo_numbers_or_undefined(js_heap_data->block_rpo_numbers(),
                                              isolate);
  if (rpo_numbers_or_undefined->IsByteArray()) {
    Handle<ByteArray> rpo_numbers =
        Handle<ByteArray>::cast(rpo_numbers_or_undefined);
    for (int i = 0; i < rpo_numbers->length() / kInt32Size; ++i) {
      block_rpo_numbers_.push_back(rpo_numbers->get_int(i));
    }
  }
  CHECK_EQ(block_rpo_numbers_.size(), counts_.size());
}

void BasicBlockProfiler::Data::CopyToJSHeap(
    Isolate* isolate, Handle<BasicBlockProfilingData> js_heap_data) {
  int array_size_in_bytes = static_cast<int>(n_blocks() * kInt32Size);
  CHECK(array_size_in_bytes >= 0 &&
        static_cast<size_t>(array_size_in_bytes) / kInt32Size ==
            n_blocks());  // Overflow
  Handle<ByteArray> block_rpo_numbers = isolate->factory()->NewByteArray(
      array_size_in_bytes, AllocationType::kOld);
  js_heap_data->set_block_rpo_numbers(*block_rpo_numbers);
  for (int i = 0; i < static_cast<int>(n_blocks()); ++i) {
    block_rpo_numbers->set_int(i, block_rpo_numbers_[i]);
  }
  Handle<ByteArray> counts = isolate->factory()->NewByteArray(
      array_size_in_bytes, AllocationType::kOld);
  js_heap_data->set_counts(*counts);
  for (int i = 0; i < static_cast<int>(n_blocks()); ++i) {
    counts->set_uint32(i, counts_[i]);
  }
  js_heap_data->set_name(*CopyStringToJSHeap(function_name_, isolate));
  js_heap_data->set_schedule(*CopyStringToJSHeap(schedule_, isolate));
  js_heap_data->set_code(*CopyStringToJSHeap(code_, isolate));

  // Now that the on-heap data contains all of the relevant info, we can add it
  // to the global list.
  Handle<ArrayList> list(isolate->heap()->basic_block_profiling_data(),
                         isolate);
  Handle<ArrayList> new_list = ArrayList::Add(isolate, list, js_heap_data);
  isolate->heap()->SetBasicBlockProfilingData(new_list);
}

void BasicBlockProfiler::ResetCounts(Isolate* isolate) {
  for (const auto& data : data_list_) {
    data->ResetCounts();
  }
  Handle<ArrayList> list(isolate->heap()->basic_block_profiling_data(),
                         isolate);
  for (int i = 0; i < list->Length(); ++i) {
    Handle<HeapObject> counts_or_undefined(
        BasicBlockProfilingData::cast(list->Get(i)).counts(), isolate);
    if (counts_or_undefined->IsByteArray()) {
      Handle<ByteArray> counts = Handle<ByteArray>::cast(counts_or_undefined);
      for (int j = 0; j < counts->length() / kInt32Size; ++j) {
        counts->set_uint32(j, 0);
      }
    }
  }
}

void BasicBlockProfiler::Print(std::ostream& os, Isolate* isolate) {
  os << "---- Start Profiling Data ----" << std::endl;
  for (const auto& data : data_list_) {
    os << *data;
  }
  HandleScope scope(isolate);
  Handle<ArrayList> list(isolate->heap()->basic_block_profiling_data(),
                         isolate);
  for (int i = 0; i < list->Length(); ++i) {
    BasicBlockProfiler::Data data(
        handle(BasicBlockProfilingData::cast(list->Get(i)), isolate), isolate);
    os << data;
  }
  os << "---- End Profiling Data ----" << std::endl;
}

std::ostream& operator<<(std::ostream& os, const BasicBlockProfiler::Data& d) {
  int block_count_sum = std::accumulate(d.counts_.begin(), d.counts_.end(), 0);
  if (block_count_sum == 0) return os;
  const char* name = "unknown function";
  if (!d.function_name_.empty()) {
    name = d.function_name_.c_str();
  }
  if (!d.schedule_.empty()) {
    os << "schedule for " << name << " (B0 entered " << d.counts_[0]
       << " times)" << std::endl;
    os << d.schedule_.c_str() << std::endl;
  }
  os << "block counts for " << name << ":" << std::endl;
  std::vector<std::pair<int32_t, uint32_t>> pairs;
  pairs.reserve(d.n_blocks());
  for (size_t i = 0; i < d.n_blocks(); ++i) {
    pairs.push_back(std::make_pair(d.block_rpo_numbers_[i], d.counts_[i]));
  }
  std::sort(pairs.begin(), pairs.end(),
            [=](std::pair<int32_t, uint32_t> left,
                std::pair<int32_t, uint32_t> right) {
              if (right.second == left.second) return left.first < right.first;
              return right.second < left.second;
            });
  for (auto it : pairs) {
    if (it.second == 0) break;
    os << "block B" << it.first << " : " << it.second << std::endl;
  }
  os << std::endl;
  if (!d.code_.empty()) {
    os << d.code_.c_str() << std::endl;
  }
  return os;
}

}  // namespace internal
}  // namespace v8
