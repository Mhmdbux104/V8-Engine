// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/bigint/bigint-internal.h"
#include "src/bigint/vector-arithmetic.h"

namespace v8 {
namespace bigint {

// The classic algorithm: for every part, multiply the accumulator with
// the appropriate multiplier, and add the part. O(n²) overall.
void ProcessorImpl::FromStringClassic(RWDigits Z,
                                      FromStringAccumulator* accumulator) {
  Z[0] = (*accumulator->parts_)[0];
  RWDigits already_set(Z, 0, 1);
  for (int i = 1; i < Z.len(); i++) Z[i] = 0;
  for (int i = 1; i < accumulator->parts_size(); i++) {
    MultiplySingle(Z, already_set, (*accumulator->multipliers_)[i]);
    if (should_terminate()) return;
    Add(Z, (*accumulator->parts_)[i]);
    already_set.set_len(already_set.len() + 1);
  }
}

// The fast algorithm: combine parts in a balanced-binary-tree like order:
// Multiply-and-add neighboring pairs of parts, then loop, until only one
// part is left. The benefit is that the multiplications will have inputs of
// similar sizes, which makes them amenable to fast multiplication algorithms.
// We have to do more multiplications than the classic algorithm though,
// because we also have to multiply the multipliers.
// Optimizations:
// - We can skip the multiplier for the first part, because we never need it.
// - Most multipliers are the same; we can avoid repeated multiplications and
//   just copy the previous result. (In theory we could even de-dupe them, but
//   as the parts/multipliers grow, we'll need most of the memory anyway.)
//   Copied results are marked with a * below.
// - We can re-use memory using a system of three buffers whose usage rotates:
//   - one is considered empty, and is overwritten with the new parts,
//   - one holds the multipliers (and will be "empty" in the next round), and
//   - one initially holds the parts and is overwritten with the new multipliers
//   Parts and multipliers both grow in each iteration, and get fewer, so we
//   use the space of two adjacent old chunks for one new chunk.
//   Since the {parts_} and {multipliers_} vectors have the right size, and so
//   does the result {Z}, we can use that memory, and don't need to allocate
//   any scratch.
//   If the final result ends up in the wrong bucket, we have to copy it to
//   the correct one.
// - We don't have to keep track of the positions and sizes of the chunks,
//   because we can deduce their precise placement from the iteration index.
//
// Example, assuming digit_t is 4 bits, fitting one decimal digit:
// Initial state:
// parts_:        1  2  3  4  5  6  7  8  9  0  1  2  3  4  5
// multipliers_: 10 10 10 10 10 10 10 10 10 10 10 10 10 10 10
// After the first iteration of the outer loop:
// parts:         12    34    56    78    90    12    34    5
// multipliers:        100  *100  *100  *100  *100  *100   10
// After the second iteration:
// parts:         1234        5678        9012        345
// multipliers:              10000      *10000       1000
// After the third iteration:
// parts:         12345678                9012345
// multipliers:                          10000000
// And then there's an obvious last iteration.
void ProcessorImpl::FromStringLarge(RWDigits Z,
                                    FromStringAccumulator* accumulator) {
  int num_parts = accumulator->parts_size();
  DCHECK(num_parts >= 2);  // NOLINT(readability/check)
  DCHECK(Z.len() >= num_parts);
  RWDigits parts(accumulator->parts_->data(), num_parts);
  RWDigits multipliers(accumulator->multipliers_->data(), num_parts);
  RWDigits temp(Z, 0, num_parts);
  int part_len = 1;
  do {
    RWDigits new_parts = temp;
    RWDigits new_multipliers = parts;
    int new_part_len = part_len * 2;
    int i = 0;
    for (; i + 1 < num_parts; i += 2) {
      int start = i * part_len;
      Digits p_in(parts, start, part_len);
      Digits p_in2(parts, start + part_len, part_len);
      Digits m_in(multipliers, start, part_len);
      Digits m_in2(multipliers, start + part_len, part_len);
      RWDigits p_out(new_parts, start, new_part_len);
      RWDigits m_out(new_multipliers, start, new_part_len);
      // p[j] = p[i] * m[i+1] + p[i+1]
      Multiply(p_out, p_in, m_in2);
      digit_t overflow = AddAndReturnOverflow(p_out, p_in2);
      DCHECK(overflow == 0);  // NOLINT(readability/check)
      USE(overflow);
      // m[j] = m[i] * m[i+1]
      if (i > 0) {
        bool copied = false;
        if (i > 2) {
          int prev_start = (i - 2) * part_len;
          Digits m_in_prev(multipliers, prev_start, part_len);
          Digits m_in2_prev(multipliers, prev_start + part_len, part_len);
          if (Compare(m_in, m_in_prev) == 0 &&
              Compare(m_in2, m_in2_prev) == 0) {
            copied = true;
            Digits m_out_prev(new_multipliers, prev_start, new_part_len);
            for (int k = 0; k < new_part_len; k++) m_out[k] = m_out_prev[k];
          }
        }
        if (!copied) {
          Multiply(m_out, m_in, m_in2);
        }
      }
    }
    // Trailing last part (if {num_parts} was odd).
    if (i < num_parts) {
      Digits p_in(parts, i * part_len, part_len);
      Digits m_in(multipliers, i * part_len, part_len);
      RWDigits p_out(new_parts, i * part_len, new_part_len);
      RWDigits m_out(new_multipliers, i * part_len, new_part_len);
      int k = 0;
      for (; k < p_in.len(); k++) p_out[k] = p_in[k];
      for (; k < p_out.len(); k++) p_out[k] = 0;
      k = 0;
      for (; k < m_in.len(); k++) m_out[k] = m_in[k];
      for (; k < m_out.len(); k++) m_out[k] = 0;
      i += 2;
    }
    num_parts = i >> 1;
    part_len = new_part_len;
    RWDigits new_temp = multipliers;
    parts = new_parts;
    multipliers = new_multipliers;
    temp = new_temp;
  } while (num_parts > 1);
  // Copy the result to Z, if it doesn't happen to be there already.
  if (parts.digits() != Z.digits()) {
    int i = 0;
    for (; i < parts.len(); i++) Z[i] = parts[i];
    // Z might be bigger than we requested; be robust towards that.
    for (; i < Z.len(); i++) Z[i] = 0;
  }
}

void ProcessorImpl::FromStringBasePowerOfTwo(
    RWDigits Z, FromStringAccumulator* accumulator) {
  DCHECK(accumulator->parts_);
  const int num_parts = accumulator->parts_size();
  DCHECK(Z.len() >= num_parts);
  Digits parts(accumulator->parts_->data(), num_parts);
  // {parts} already is a list of correct bit sequences, we just have
  // to put them together in the right way:
  // - The parts are currently in reversed order. The highest-index parts[i]
  //   will go into Z[0].
  // - All parts, possibly except for the last, are maximally populated.
  // - A maximally populated part stores a whole number of characters, i.e.
  //   the largest fitting multiple of {char_bits} of it is populated.
  // - The populated bits in a part are at the high end.
  // - The number of unused bits in the last part is, somewhat surprisingly,
  //   stored in {accumulator->multiplier_}.
  //
  // Example: Given the following parts vector, where letters are used to
  // label bits, bit order is big endian (i.e. [00000101] encodes "5"),
  // 'x' means "unpopulated", kDigitBits == 8, radix == 8, and char_bits == 3:
  //
  //     parts[0] -> [ABCDEFxx][GHIJKLxx][MNOPQRxx][STUxxxxx] <- parts[3]
  //
  // We have to assemble the following result:
  //
  //         Z[0] -> [NOPQRSTU][FGHIJKLM][xxxABCDE] <- Z[2]

  const int char_bits = BitLength(static_cast<int>(accumulator->radix_) - 1);
  const int unused_last_part_bits = static_cast<int>(accumulator->multiplier_);
  const int unused_part_bits = kDigitBits % char_bits;
  const int max_part_bits = kDigitBits - unused_part_bits;
  int z_index = 0;
  int part_index = num_parts - 1;

  // If the last part is fully populated, then all parts must be, and we can
  // simply copy them (in reversed order).
  if (unused_last_part_bits == 0) {
    DCHECK(kDigitBits % char_bits == 0);  // NOLINT(readability/check)
    while (part_index >= 0) {
      Z[z_index++] = parts[part_index--];
    }
    for (; z_index < Z.len(); z_index++) Z[z_index] = 0;
    return;
  }

  // Otherwise we have to shift parts contents around as needed.
  // Holds the next Z digit that we want to store...
  digit_t digit = parts[part_index--] >> unused_last_part_bits;
  // ...and the number of bits (at the right end) we already know.
  int digit_bits = kDigitBits - unused_last_part_bits;
  // Holds the last part that we read from {parts}...
  digit_t part;
  // ...and the number of bits (at the right end) that we haven't used yet.
  int part_bits;
  while (part_index >= 0) {
    while (digit_bits < kDigitBits) {
      part = parts[part_index--] >> unused_part_bits;
      part_bits = max_part_bits;
      digit |= part << digit_bits;
      int part_shift = kDigitBits - digit_bits;
      if (part_shift > part_bits) {
        digit_bits += part_bits;
        part = 0;
        part_bits = 0;
        if (part_index < 0) break;
      } else {
        digit_bits = kDigitBits;
        part >>= part_shift;
        part_bits -= part_shift;
      }
    }
    Z[z_index++] = digit;
    digit = part;
    digit_bits = part_bits;
  }
  if (digit_bits > 0) {
    Z[z_index++] = digit;
  }
  for (; z_index < Z.len(); z_index++) Z[z_index] = 0;
}

void ProcessorImpl::FromString(RWDigits Z, FromStringAccumulator* accumulator) {
  if (!accumulator->parts_) {
    if (Z.len() > 0) Z[0] = accumulator->part_;
    for (int i = 1; i < Z.len(); i++) Z[i] = 0;
  } else if (IsPowerOfTwo(static_cast<int>(accumulator->radix_)) &&
             !accumulator->multipliers_) {
    // The {!accumulator->multipliers_} condition indicates that the
    // {FromStringAccumulatorBase2} implementation has been used, which stores
    // its {parts_} data in a different format.
    FromStringBasePowerOfTwo(Z, accumulator);
  } else if (accumulator->parts_size() < kFromStringLargeThreshold) {
    FromStringClassic(Z, accumulator);
  } else {
    FromStringLarge(Z, accumulator);
  }
}

Status Processor::FromString(RWDigits Z, FromStringAccumulator* accumulator) {
  ProcessorImpl* impl = static_cast<ProcessorImpl*>(this);
  impl->FromString(Z, accumulator);
  return impl->get_and_clear_status();
}

}  // namespace bigint
}  // namespace v8
