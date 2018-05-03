// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASE_SANITIZER_INTERFACE_H_
#define V8_BASE_SANITIZER_INTERFACE_H_

#include "src/base/macros.h"

#if V8_USE_ADDRESS_SANITIZER

#include <sanitizer/asan_interface.h>

#else

#define ASAN_POISON_MEMORY_REGION(start, size) \
  USE(implicit_cast<void*>(start), implicit_cast<size_t>(size))
#define ASAN_UNPOISON_MEMORY_REGION(start, size) \
  USE(implicit_cast<void*>(start), implicit_cast<size_t>(size))

#endif

#if V8_USE_MEMORYS_SANITIZER

#include <sanitizer/msan_interface.h>

#define MSAN_SET_UNINITIALIZED(start, size) __msan_poison(start, size)
#define MSAN_SET_FULLY_INITIALIZED(start, size) __msan_unpoison(start, size)

#else

#define MSAN_SET_UNINITIALIZED(start, size) \
  USE(implicit_cast<void*>(start), implicit_cast<size_t>(size))
#define MSAN_SET_FULLY_INITIALIZED(start, size) \
  USE(implicit_cast<void*>(start), implicit_cast<size_t>(size))

#endif

#endif  // V8_BASE_SANITIZER_INTERFACE_H_
