// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
#include "src/base/platform/platform.h"
#include "src/date.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace v8 {
namespace internal {

static const size_t kResetIteration = 987;
static const size_t kGetLocalOffsetFromOSIteration = 1987;

class ResetDateCacheThread final : public base::Thread {
 public:
  explicit ResetDateCacheThread(DateCache* date_cache)
      : base::Thread(Options("ResetDateCache")), date_cache_(date_cache) {}

  void Run() override {
    for (size_t n = 0; n < kResetIteration; ++n) {
      date_cache_->ResetDateCache(
          base::TimezoneCache::TimeZoneDetection::kRedetect);
    }
  }

 private:
  DateCache* date_cache_;
};

class GetLocalOffsetFromOSThread final : public base::Thread {
 public:
  explicit GetLocalOffsetFromOSThread(DateCache* date_cache)
      : base::Thread(Options("GetLocalOffsetFromOS")),
        date_cache_(date_cache) {}

  void Run() override {
    int64_t time = kGetLocalOffsetFromOSIteration;
    for (size_t n = 0; n < kGetLocalOffsetFromOSIteration; ++n) {
      time *= kGetLocalOffsetFromOSIteration + 7;
      date_cache_->GetLocalOffsetFromOS(time, false);
      date_cache_->LocalTimezone(time);
    }
  }

 private:
  DateCache* date_cache_;
};

TEST(DateCache, ResetDateCache) {
  DateCache date_cache;
  ResetDateCacheThread t1(&date_cache);
  GetLocalOffsetFromOSThread t2(&date_cache);

  t1.Start();
  t2.Start();

  t1.Join();
  t2.Join();
  printf("ResetDateCache Finished\n");
}

}  // namespace internal
}  // namespace v8
