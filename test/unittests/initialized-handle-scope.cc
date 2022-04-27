// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "test/unittests/initialized-handle-scope.h"

#include "src/handles/handles-inl.h"

InitializedHandleScope::InitializedHandleScope()
    : main_isolate_(reinterpret_cast<i::Isolate*>(v8::Isolate::GetCurrent())),
      handle_scope_(main_isolate_) {
  DCHECK_NOT_NULL(v8::Isolate::GetCurrent());
}

InitializedHandleScope::~InitializedHandleScope() = default;

HandleAndZoneScope::HandleAndZoneScope(bool support_zone_compression)
    : main_zone_(
          new i::Zone(&allocator_, ZONE_NAME, support_zone_compression)) {}

HandleAndZoneScope::~HandleAndZoneScope() = default;
