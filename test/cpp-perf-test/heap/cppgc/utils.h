// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stddef.h>

#include "src/base/platform/time.h"

namespace cppgc {
namespace internal {

constexpr size_t KB = 1024;
constexpr size_t MB = KB * 1024;

template <typename Callback>
v8::base::TimeDelta TimedRun(Callback callback) {
  const v8::base::TimeTicks start = v8::base::TimeTicks::Now();
  callback();
  return v8::base::TimeTicks::Now() - start;
}

struct Metric final {
  Metric(const std::string& metric, const std::string& unit)
      : metric(metric), unit(unit) {}

  std::string metric;
  std::string unit;
};

// Creates reports printed to stdout in the following format:
// *RESULT <metric_prefix>.<metric> <story_name>= <value> <unit>
class ResultsReporter final {
 public:
  ResultsReporter(const std::string& metric_prefix,
                  const std::string& story_name);

  void Report(const Metric& metric, double value);

 private:
  std::string metric_prefix_;
  std::string story_name_;
};

}  // namespace internal
}  // namespace cppgc
