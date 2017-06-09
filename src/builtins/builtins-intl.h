// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_BUILTINS_INTL_H_
#define V8_BUILTINS_BUILTINS_INTL_H_

#include <stdint.h>
#include <vector>

namespace v8 {
namespace internal {

struct IdAndRegion {
  int32_t field_id;
  int32_t begin_pos;
  int32_t end_pos;
};
void test_hook_flatten_regions_to_parts(std::vector<IdAndRegion>* regions,
                                        std::vector<IdAndRegion>* out_parts);

}  // namespace internal
}  // namespace v8

#endif  // V8_BUILTINS_BUILTINS_H_
