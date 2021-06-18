// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/js-temporal-plain-time.h"

#include "src/execution/isolate.h"
#include "src/heap/factory.h"
#include "src/objects/js-temporal-plain-time-inl.h"
#include "src/objects/objects-inl.h"

namespace v8 {
namespace internal {

// #sec-temporal.now.plaintimeiso
MaybeHandle<JSTemporalPlainTime> JSTemporalPlainTime::NowISO(
    Isolate* isolate, Handle<Object> temporal_time_zone_like) {
  printf("TBW %s\n", __PRETTY_FUNCTION__);
  Handle<JSTemporalPlainTime> res;
  return res;
}

}  // namespace internal
}  // namespace v8
