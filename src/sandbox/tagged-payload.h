// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_TAGGED_PAYLOAD_H_
#define V8_SANDBOX_TAGGED_PAYLOAD_H_

#include "src/common/globals.h"
#include "src/sandbox/external-buffer-tag.h"
#include "src/sandbox/indirect-pointer-tag.h"

namespace v8 {
namespace internal {

// Struct providing common utilities for pointer tagging.
template <typename PayloadTaggingScheme>
struct TaggedPayload {
  static_assert(PayloadTaggingScheme::kMarkBit != 0,
                "Invalid kMarkBit specified in tagging scheme.");
  static_assert(std::is_same<typename PayloadTaggingScheme::TagType,
                             ExternalPointerTag>::value ||
                    std::is_same<typename PayloadTaggingScheme::TagType,
                                 ExternalBufferTag>::value ||
                    std::is_same<typename PayloadTaggingScheme::TagType,
                                 IndirectPointerTag>::value,
                "TagType must be either ExternalPointerTag, ExternalBufferTag "
                "or IndirectPointerTag.");

  TaggedPayload(Address pointer, PayloadTaggingScheme::TagType tag)
      : encoded_word_(Tag(pointer, tag)) {}

  Address Untag(PayloadTaggingScheme::TagType tag) const {
    return encoded_word_ & ~(tag | PayloadTaggingScheme::kMarkBit);
  }

  static Address Tag(Address pointer, PayloadTaggingScheme::TagType tag) {
    return pointer | tag;
  }

  bool IsTaggedWith(PayloadTaggingScheme::TagType tag) const {
    // We have to explicitly ignore the marking bit (which is part of the
    // tag) since an unmarked entry with tag kXyzTag is still considered to
    // be tagged with kXyzTag.
    uint64_t expected = tag & ~PayloadTaggingScheme::kMarkBit;
    uint64_t actual = (encoded_word_ & PayloadTaggingScheme::kTagMask) &
                      ~PayloadTaggingScheme::kMarkBit;
    return expected == actual;
  }

  void SetMarkBit() { encoded_word_ |= PayloadTaggingScheme::kMarkBit; }

  void ClearMarkBit() { encoded_word_ &= ~PayloadTaggingScheme::kMarkBit; }

  bool HasMarkBitSet() const {
    return (encoded_word_ & PayloadTaggingScheme::kMarkBit) != 0;
  }

  uint32_t ExtractFreelistLink() const {
    return static_cast<uint32_t>(encoded_word_);
  }

  PayloadTaggingScheme::TagType ExtractTag() const {
    return static_cast<PayloadTaggingScheme::TagType>(
        (encoded_word_ & PayloadTaggingScheme::kTagMask) |
        PayloadTaggingScheme::kMarkBit);
  }

  bool ContainsFreelistLink() const {
    return IsTaggedWith(PayloadTaggingScheme::kFreeEntryTag);
  }

  bool ContainsEvacuationEntry() const {
    return IsTaggedWith(PayloadTaggingScheme::kEvacuationEntryTag);
  }

  bool ContainsExternalPointer() const {
    return !ContainsFreelistLink() && !ContainsEvacuationEntry();
  }

  bool ContainsTrustedPointer() const { return !ContainsFreelistLink(); }

  Address ExtractEvacuationEntryHandleLocation() const {
    return Untag(PayloadTaggingScheme::kEvacuationEntryTag);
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
