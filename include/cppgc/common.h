// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_COMMON_H_
#define INCLUDE_CPPGC_COMMON_H_

// TODO(chromium:1056170): Remove dependency on v8.
#include "v8config.h"  // NOLINT(build/include_directory)

namespace cppgc {

/**
 *  Indicator for the stack state of the embedder.
 */
enum class EmbedderStackState {
  /**
   * Stack may contain interesting heap pointers.
   */
  kMayContainHeapPointers,
  /**
   * Stack does not contain any interesting heap pointers.
   */
  kNoHeapPointers,
};

/**
 * Indicator of special garbage collection modes.
 */
enum GarbageCollectionFlags {
  /**
   * Normal garbage collection.
   */
  kNoFlags = 0,
  /**
   * Memory reducing garbage collection.
   */
  kReduceMemory = 1 << 0,
  /**
   * Forced garbage collection. Used for testing purposes.
   */
  kForced = 1 << 2,
};

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_COMMON_H_
