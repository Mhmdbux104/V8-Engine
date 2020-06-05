// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_PROFILE_DATA_READER_H_
#define V8_BUILTINS_PROFILE_DATA_READER_H_

#include <cstdint>
#include <vector>

namespace v8 {
namespace internal {

struct ProfileDataFromFile {
  // A hash of the function's Graph before scheduling. Allows us to avoid using
  // profiling data if the function has been changed.
  uint32_t hash;

  // How many times each block was executed, indexed by block ID. This vector
  // may be shorter than the total number of blocks; any omitted block should be
  // treated as a zero.
  std::vector<uint32_t> block_counts_by_id;
};

// Load basic block profiling data for the builtin with the given name, if such
// data exists. The returned vector is indexed by block ID, and its values are
// the number of times each block was executed while profiling.
const ProfileDataFromFile* TryReadProfileData(const char* name);

}  // namespace internal
}  // namespace v8

#endif  // V8_BUILTINS_PROFILE_DATA_READER_H_
