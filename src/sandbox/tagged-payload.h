// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SANDBOX_TAGGED_PAYLOAD_H_
#define V8_SANDBOX_TAGGED_PAYLOAD_H_

#include "include/v8-sandbox.h"
#include "src/common/globals.h"
#include "src/sandbox/check.h"
#include "src/sandbox/indirect-pointer-tag.h"

namespace v8 {
namespace internal {

template <typename PayloadTaggingScheme>
struct TaggedPayload {
  using TagType = PayloadTaggingScheme::TagType;
  using TagRangeType = TagRange<TagType>;

  static constexpr uint64_t kTagShift = PayloadTaggingScheme::kTagShift;
  static constexpr uint64_t kPayloadShift = PayloadTaggingScheme::kPayloadShift;
  static constexpr uint64_t kMarkBit = PayloadTaggingScheme::kMarkBit;
  static constexpr TagType kFreeEntryTag = PayloadTaggingScheme::kFreeEntryTag;
  static constexpr TagType kEvacuationEntryTag =
      PayloadTaggingScheme::kEvacuationEntryTag;

  TaggedPayload(Address pointer, TagType tag)
      : encoded_word_(Tag(pointer, tag)) {}

  static Address Tag(Address pointer, TagType tag) {
    return (pointer << kPayloadShift) |
           (static_cast<uint16_t>(tag) << kTagShift);
  }

  static bool CheckTag(Address content, TagRangeType tag_range) {
    // TODO(saelo): use well-known null entries per type tag instead of a
    // generic null entry. Then this check can be removed.
    if (ExternalPointerCanBeEmpty(tag_range) && !content) {
      return true;
    }

    // Note: the cast to uint32_t is important here. Otherwise, the uint16_t's
    // would be promoted to int in the range check below, which would result
    // in undefined behavior (signed integer undeflow) if the actual value is
    // less than the lower bound. Then, the compiler would take advantage of
    // the undefined behavior and turn the range check into a simple
    // `actual_tag <= last_tag` comparison, which is incorrect.
    uint32_t actual_tag = static_cast<uint16_t>(content);
    // The actual_tag is shifted to the left by one and contains the marking
    // bit in the LSB. To ignore that during the type check, simply add one to
    // the (shifted) range.
    uint32_t first_tag = static_cast<uint32_t>(tag_range.first) << kTagShift;
    uint32_t last_tag =
        (static_cast<uint32_t>(tag_range.last) << kTagShift) + 1;
    return actual_tag >= first_tag && actual_tag <= last_tag;
  }

  Address Untag(TagRangeType tag_range) const {
    Address content = encoded_word_;
    SBXCHECK(CheckTag(content, tag_range));
    return content >> kPayloadShift;
  }

  Address Untag(TagType tag) const { return Untag(TagRangeType(tag, tag)); }

  bool IsTaggedWithTagIn(TagRangeType tag_range) const {
    return CheckTag(encoded_word_, tag_range);
  }

  bool IsTaggedWith(TagType tag) const {
    return IsTaggedWithTagIn(TagRangeType(tag));
  }

  void SetMarkBit() { encoded_word_ |= kMarkBit; }

  void ClearMarkBit() { encoded_word_ &= ~kMarkBit; }

  bool HasMarkBitSet() const { return encoded_word_ & kMarkBit; }

  uint32_t ExtractFreelistLink() const {
    return static_cast<uint32_t>(encoded_word_ >> kPayloadShift);
  }

  TagType ExtractTag() const {
    return static_cast<TagType>(static_cast<uint16_t>(encoded_word_) >>
                                kTagShift);
  }

  bool ContainsFreelistLink() const { return IsTaggedWith(kFreeEntryTag); }

  bool ContainsEvacuationEntry() const {
    return IsTaggedWith(kEvacuationEntryTag);
  }

  Address ExtractEvacuationEntryHandleLocation() const {
    return Untag(kEvacuationEntryTag);
  }

  bool ContainsPointer() const {
    return !ContainsFreelistLink() && !ContainsEvacuationEntry();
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

// TODO(saelo): migrate remaining users of this struct to the new one above.
template <typename PayloadTaggingScheme>
struct TaggedPayloadDeprecated {
  static_assert(PayloadTaggingScheme::kMarkBit != 0,
                "Invalid kMarkBit specified in tagging scheme.");

  TaggedPayloadDeprecated(Address pointer,
                          typename PayloadTaggingScheme::TagType tag)
      : encoded_word_(Tag(pointer, tag)) {}

  Address Untag(typename PayloadTaggingScheme::TagType tag) const {
    return encoded_word_ & ~(tag | PayloadTaggingScheme::kMarkBit);
  }

  static Address Tag(Address pointer,
                     typename PayloadTaggingScheme::TagType tag) {
    return pointer | tag;
  }

  bool IsTaggedWith(typename PayloadTaggingScheme::TagType tag) const {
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

  typename PayloadTaggingScheme::TagType ExtractTag() const {
    return static_cast<typename PayloadTaggingScheme::TagType>(
        (encoded_word_ & PayloadTaggingScheme::kTagMask) |
        PayloadTaggingScheme::kMarkBit);
  }

  bool ContainsFreelistLink() const {
      return IsTaggedWith(PayloadTaggingScheme::kFreeEntryTag);
  }

  bool ContainsEvacuationEntry() const {
    if constexpr (PayloadTaggingScheme::kSupportsEvacuation) {
      return IsTaggedWith(PayloadTaggingScheme::kEvacuationEntryTag);
    } else {
      return false;
    }
  }

  bool IsZapped() const {
    if constexpr (PayloadTaggingScheme::kSupportsZapping) {
      return IsTaggedWith(PayloadTaggingScheme::kZappedEntryTag);
    } else {
      return false;
    }
  }

  Address ExtractEvacuationEntryHandleLocation() const {
    if constexpr (PayloadTaggingScheme::kSupportsEvacuation) {
      return Untag(PayloadTaggingScheme::kEvacuationEntryTag);
    } else {
      UNREACHABLE();
    }
  }

  bool ContainsPointer() const {
    return !ContainsFreelistLink() && !ContainsEvacuationEntry() && !IsZapped();
  }

  bool operator==(TaggedPayloadDeprecated other) const {
    return encoded_word_ == other.encoded_word_;
  }

  bool operator!=(TaggedPayloadDeprecated other) const {
    return encoded_word_ != other.encoded_word_;
  }

 private:
  Address encoded_word_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SANDBOX_TAGGED_PAYLOAD_H_
