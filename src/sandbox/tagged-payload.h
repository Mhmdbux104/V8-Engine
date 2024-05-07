// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_TAGGED_PAYLOAD_H_
#define V8_SANDBOX_TAGGED_PAYLOAD_H_

#include "src/common/globals.h"

namespace v8 {
namespace internal {

// Struct providing common utilities for pointer tagging.
template <typename Tag_type, uint64_t mark_bit>
struct TaggedPayload {
  TaggedPayload(Address pointer, Tag_type tag)
      : encoded_word_(Tag(pointer, tag)) {}

  Address Untag(Tag_type tag) const {
    return encoded_word_ & ~(tag | mark_bit);
  }

  static Address Tag(Address pointer, Tag_type tag) { return pointer | tag; }

  bool IsTaggedWith(Tag_type tag, uint64_t tag_mask_without_mark_bit) const {
    // We have to explicitly ignore the marking bit (which is part of the
    // tag) since an unmarked entry with tag kXyzTag is still considered to
    // be tagged with kXyzTag.
    uint64_t expected = tag & ~mark_bit;
    uint64_t actual = encoded_word_ & tag_mask_without_mark_bit;
    return expected == actual;
  }

  void SetMarkBit() { encoded_word_ |= mark_bit; }

  void ClearMarkBit() { encoded_word_ &= ~mark_bit; }

  bool HasMarkBitSet() const { return (encoded_word_ & mark_bit) != 0; }

  uint32_t ExtractFreelistLink() const {
    return static_cast<uint32_t>(encoded_word_);
  }

  Tag_type ExtractTag(uint64_t tag_mask) const {
    return static_cast<Tag_type>((encoded_word_ & tag_mask) | mark_bit);
  }

  bool operator==(TaggedPayload other) const {
    return encoded_word_ == other.encoded_word_;
  }

  bool operator!=(TaggedPayload other) const {
    return encoded_word_ != other.encoded_word_;
  }

 private:
  Address encoded_word_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SANDBOX_TAGGED_PAYLOAD_H_
