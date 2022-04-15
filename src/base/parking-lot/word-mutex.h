// Copyright (C) 2015-2019 Apple Inc. All rights reserved.
//
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions
// are met:
// 1. Redistributions of source code must retain the above copyright
//    notice, this list of conditions and the following disclaimer.
// 2. Redistributions in binary form must reproduce the above copyright
//    notice, this list of conditions and the following disclaimer in the
//    documentation and/or other materials provided with the distribution.
//
// THIS SOFTWARE IS PROVIDED BY APPLE INC. ``AS IS'' AND ANY
// EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE
// IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
// PURPOSE ARE DISCLAIMED.  IN NO EVENT SHALL APPLE INC. OR
// CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
// EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
// PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
// PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY
// OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

// The original source code covered by the above license above has been
// modified by Google Inc.
// Copyright 2022 the V8 project authors. All rights reserved.

#ifndef V8_BASE_PARKING_LOT_WORD_MUTEX_H_
#define V8_BASE_PARKING_LOT_WORD_MUTEX_H_

#include <atomic>

#include "src/base/base-export.h"

namespace v8 {
namespace base {
namespace parking_lot {

class V8_BASE_EXPORT WordMutex final {
 public:
  constexpr WordMutex() = default;
  WordMutex(const WordMutex&) = delete;
  WordMutex& operator=(const WordMutex&) = delete;

  static WordMutex* FromExternalStorage(std::atomic<uintptr_t>* lock_word) {
    static_assert(sizeof(lock_word) == sizeof(WordMutex),
                  "WordMutex must be the same size as std::atomic<uintptr_t>");
    return reinterpret_cast<WordMutex*>(lock_word);
  }

  void Lock() {
    uintptr_t expected = 0;
    if (V8_LIKELY(word_.compare_exchange_weak(expected, kIsLockedBit,
                                              std::memory_order_acq_rel))) {
      // WordMutex acquired!
      return;
    }

    LockSlow();
  }

  bool TryLock() V8_WARN_UNUSED_RESULT {
    for (;;) {
      uintptr_t current_word_value = word_.load(std::memory_order_relaxed);
      if (current_word_value & kIsLockedBit) return false;
      if (word_.compare_exchange_weak(current_word_value, kIsLockedBit,
                                      std::memory_order_acq_rel)) {
        // WordMutex acquired!
        return true;
      }
    }
  }

  void Unlock() {
    uintptr_t expected = kIsLockedBit;
    if (V8_LIKELY(word_.compare_exchange_weak(expected, 0,
                                              std::memory_order_acq_rel))) {
      // WordMutex released, and nobody was waiting!
      return;
    }

    UnlockSlow();
  }

  bool IsHeld() const {
    return word_.load(std::memory_order_acquire) & kIsLockedBit;
  }

  static constexpr uintptr_t kWordInitialValue = 0;

 private:
  static constexpr uintptr_t kIsLockedBit = 1;
  static constexpr uintptr_t kIsQueueLockedBit = 2;
  static constexpr uintptr_t kQueueHeadMask = 3;

  void LockSlow();
  void UnlockSlow();

  std::atomic<uintptr_t> word_{kWordInitialValue};
};

}  // namespace parking_lot
}  // namespace base
}  // namespace v8

#endif  // V8_BASE_PARKING_LOT_WORD_MUTEX_H_
