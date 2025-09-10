// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-zoneinfo64.h"

#include <iostream>

#include "temporal_rs/Provider.hpp"
#include "temporal_rs/TimeZone.hpp"
#include "udatamem.h"

namespace v8::internal {

ZoneInfo64Provider::ZoneInfo64Provider() {
  UErrorCode status = U_ZERO_ERROR;
  memory = udata_open(0, "res", "zoneinfo64", &status);
  if (U_FAILURE(status)) {
    provider = temporal_rs::Provider::empty();
  }
  // NOT udata_getLength: this ignores the header,
  // and we're parsing resb files with the header
  auto length = memory->length;
  const void* data = udata_getRawMemory(memory);

  const uint32_t* data_32 = static_cast<const uint32_t*>(data);
  std::span<const uint32_t> data_span(data_32, length / 4);
  auto result = temporal_rs::Provider::new_zoneinfo64(data_span);
  if (result.is_ok()) {
    provider = std::move(result).ok().value();
  } else {
    provider = temporal_rs::Provider::empty();
  }
}

temporal_rs::Provider& ZoneInfo64Provider::SingletonProvider() {
  static ZoneInfo64Provider SINGLETON = ZoneInfo64Provider();
  return *SINGLETON.provider;
}

ZoneInfo64Provider::~ZoneInfo64Provider() {
  // Release provider first since it
  // may reference memory
  provider = nullptr;

  // Then clean up memory
  // This ideally is a no-op when using static data
  if (memory) {
    udata_close(memory);
  }
}

}  // namespace v8::internal
