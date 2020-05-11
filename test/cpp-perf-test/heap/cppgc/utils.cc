// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/cpp-perf-test/heap/cppgc/utils.h"

namespace cppgc {
namespace internal {

ResultsReporter::ResultsReporter(const std::string& metric_prefix,
                                 const std::string& story_name)
    : metric_prefix_(metric_prefix), story_name_(story_name) {}

void ResultsReporter::Report(const Metric& metric, double value) {
  printf("*RESULT %s.%s: %s= %f %s\n", metric_prefix_.c_str(),
         metric.metric.c_str(), story_name_.c_str(), value,
         metric.unit.c_str());
}

}  // namespace internal
}  // namespace cppgc
