// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_JS_TEMPORAL_ZONEINFO64_H_
#define V8_OBJECTS_JS_TEMPORAL_ZONEINFO64_H_

#include "temporal_rs/Provider.d.hpp"
#include "unicode/udata.h"

namespace v8::internal {

// This class wraps timezone data, either loaded from ICU4C or a file,
// to be used with timezone-using temporal_rs APIs
//
// Users should typically access this via
// ZoneInfo64Provider::SingletonProvider()
class ZoneInfo64Provider {
 public:
  static temporal_rs::Provider& SingletonProvider();

  // Don't make copies of this
  // (Also it may be self-referential)
  ZoneInfo64Provider(const ZoneInfo64Provider&) = delete;
  ZoneInfo64Provider operator=(const ZoneInfo64Provider&) = delete;
  ZoneInfo64Provider(ZoneInfo64Provider&&) = delete;
  ZoneInfo64Provider operator=(ZoneInfo64Provider&&) = delete;

 private:
  // People should be using the singleton
  ZoneInfo64Provider();
  ~ZoneInfo64Provider();
  std::unique_ptr<temporal_rs::Provider> provider;
  UDataMemory* memory;
};

}  // namespace v8::internal

#endif  // V8_OBJECTS_JS_TEMPORAL_ZONEINFO64_H_
