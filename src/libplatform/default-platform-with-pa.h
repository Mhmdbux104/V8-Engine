// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LIBPLATFORM_DEFAULT_PLATFORM_WITH_PA_H_
#define V8_LIBPLATFORM_DEFAULT_PLATFORM_WITH_PA_H_

#include "include/libplatform/v8-tracing.h"
#include "src/libplatform/default-platform.h"

namespace v8 {
namespace platform {

#if V8_USE_PARTITION_ALLOC

class V8_PLATFORM_EXPORT DefaultPlatformWithPA : public DefaultPlatform {
 public:
  explicit DefaultPlatformWithPA(
      int thread_pool_size = 0,
      IdleTaskSupport idle_task_support = IdleTaskSupport::kDisabled,
      std::unique_ptr<v8::TracingController> tracing_controller = {})
      : DefaultPlatform(thread_pool_size, idle_task_support,
                        std::move(tracing_controller)) {}

  ~DefaultPlatformWithPA() override = default;

  DefaultPlatformWithPA(const DefaultPlatformWithPA&) = delete;
  DefaultPlatformWithPA& operator=(const DefaultPlatformWithPA&) = delete;

  ZoneBackingAllocator* GetZoneBackingAllocator() override;
};

#endif

}  // namespace platform
}  // namespace v8

#endif  // V8_LIBPLATFORM_DEFAULT_PLATFORM_WITH_PA_H_
