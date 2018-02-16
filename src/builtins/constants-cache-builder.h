// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BUILTINS_CONSTANTS_CACHE_BUILDER_H_
#define V8_BUILTINS_CONSTANTS_CACHE_BUILDER_H_

#include <unordered_map>
#include <vector>

#include "src/base/macros.h"
#include "src/handles.h"

namespace v8 {
namespace internal {

class Code;
class FixedArray;
class Isolate;

// Utility class to build the builtins constants cache and store it on the root
// list. The constants cache contains constants used by builtins, and is there
// to avoid directly embedding them into code objects, which would not be
// possible for off-heap (and thus immutable) code objects.
class BuiltinsConstantsCacheBuilder final {
 public:
  explicit BuiltinsConstantsCacheBuilder(Isolate* isolate);

  // Should be called after all affected code (e.g. builtins and bytecode
  // handlers) have been generated.
  void Finalize();

  // Returns the index within the cached code target list for the given code
  // object, possibly adding the object to the cache.
  uint32_t MaybeAddAndGetIndex(Handle<Code> code);

 private:
  typedef uint64_t key_t;
  typedef uint32_t index_t;

  static key_t GetKey(Handle<Code> code);

 private:
  Isolate* isolate_;

  // Quick access to already-cached targets.
  std::unordered_map<key_t, index_t> map_;

  DISALLOW_COPY_AND_ASSIGN(BuiltinsConstantsCacheBuilder)
};

}  // namespace internal
}  // namespace v8

#endif  // V8_BUILTINS_CONSTANTS_CACHE_BUILDER_H_
