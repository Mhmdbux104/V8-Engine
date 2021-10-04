// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_STRING_ITERATOR_H_
#define V8_OBJECTS_STRING_ITERATOR_H_

#include "src/common/globals.h"
#include "src/objects/string.h"

namespace v8 {
namespace internal {

// Iterates a string of arbitrary shape without flattening it. Iteration
// goes through a sequence of flat, linear string segments, where each segment
// may be either one- or two-byte.
class StringIterator {
 private:
  class State {
   public:
    State() : is_one_byte_(true), length_(0), buffer8_(nullptr) {}
    State(const State&) = delete;
    State& operator=(const State&) = delete;

    void Init(String string,
              const SharedStringAccessGuardIfNeeded& access_guard);

    inline void VisitOneByteString(const uint8_t* chars, int length) {
      is_one_byte_ = true;
      buffer8_ = chars;
      length_ = length;
    }

    inline void VisitTwoByteString(const uint16_t* chars, int length) {
      is_one_byte_ = false;
      buffer16_ = chars;
      length_ = length;
    }

    void Advance(int consumed,
                 const SharedStringAccessGuardIfNeeded& access_guard);

    ConsStringIterator iter_;
    bool is_one_byte_;
    int length_;
    union {
      const uint8_t* buffer8_;
      const uint16_t* buffer16_;
    };
  };

 public:
  StringIterator(String string,
                 const SharedStringAccessGuardIfNeeded& access_guard) {
    state_.Init(string, access_guard);
  }
  StringIterator(const StringIterator&) = delete;
  StringIterator& operator=(const StringIterator&) = delete;

  struct Segment {
    bool is_one_byte;
    union {
      const void* buffer;
      const uint8_t* buffer8;
      const uint16_t* buffer16;
    };
    int length;
  };

  Segment NextSegment() const {
    return {state_.is_one_byte_, {state_.buffer8_}, state_.length_};
  }

  StringIterator& Advance(int by,
                          const SharedStringAccessGuardIfNeeded& access_guard) {
    state_.Advance(by, access_guard);
    return *this;
  }

 private:
  State state_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_OBJECTS_STRING_ITERATOR_H_
