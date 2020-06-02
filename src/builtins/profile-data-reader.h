// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_PROFILE_DATA_READER_H_
#define V8_BUILTINS_PROFILE_DATA_READER_H_

#include <cstdint>
#include <vector>

namespace v8 {
namespace internal {

// Load basic block profiling data for the builtin with the given name, if such
// data exists. The returned vector is indexed by block ID, and its values are
// the number of times each block was executed while profiling.
const std::vector<uint32_t>* TryReadProfileData(const char* name);

}  // namespace internal
}  // namespace v8

#endif  // V8_BUILTINS_PROFILE_DATA_READER_H_
