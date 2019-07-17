// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/codegen/source-position-table.h"

#include "src/objects/objects-inl.h"
#include "src/objects/objects.h"

namespace v8 {
namespace internal {

// We'll use a simple encoding scheme to record the source positions.
// Conceptually, each position consists of:
// - code_offset: An integer index into the BytecodeArray or code.
// - source_position: An integer index into the source string.
// - position type: Each position is either a statement or an expression.
//
// The basic idea for the encoding is to use a variable-length integer coding,
// where each byte contains 7 bits of payload data, and 1 'more' bit that
// determines whether additional bytes follow. Additionally:
// - we record the difference from the previous position,
// - we just stuff one bit for the type into the code offset,
// - we write least-significant bits first,
// - we use zig-zag encoding to encode both positive and negative numbers.

namespace {

// Each byte is encoded as MoreBit | ValueBits.
class MoreBit : public BitField8<bool, 7, 1> {};
class ValueBits : public BitField8<unsigned, 0, 7> {};

// Helper: Add the offsets from 'other' to 'value'. Also set is_statement.
void AddAndSetEntry(PositionTableEntry& value,  // NOLINT(runtime/references)
                    const PositionTableEntry& other) {
  value.code_offset += other.code_offset;
  value.source_position += other.source_position;
  value.is_statement = other.is_statement;
}

// Helper: Subtract the offsets from 'other' from 'value'.
void SubtractFromEntry(PositionTableEntry& value,  // NOLINT(runtime/references)
                       const PositionTableEntry& other) {
  value.code_offset -= other.code_offset;
  value.source_position -= other.source_position;
}

// Helper: Encode an integer.
template <typename T>
void EncodeInt(std::vector<byte>& bytes,  // NOLINT(runtime/references)
               T value) {
  using unsigned_type = typename std::make_unsigned<T>::type;
  // Zig-zag encoding.
  static const int kShift = sizeof(T) * kBitsPerByte - 1;
  value = ((static_cast<unsigned_type>(value) << 1) ^ (value >> kShift));
  DCHECK_GE(value, 0);
  unsigned_type encoded = static_cast<unsigned_type>(value);
  bool more;
  do {
    more = encoded > ValueBits::kMax;
    byte current =
        MoreBit::encode(more) | ValueBits::encode(encoded & ValueBits::kMask);
    bytes.push_back(current);
    encoded >>= ValueBits::kSize;
  } while (more);
}

// Similar to EncodeInt, but writes {value} "as-is", without
// using variable-length integer encoding.
template <typename T>
void EncodeUncompressedInt(std::vector<byte>* bytes, T value) {
  static const int kIterations = sizeof(T);
  static const int kLsbMask = 0xff;
  for (int i = 0; i < kIterations; ++i) {
    bytes->push_back(value & kLsbMask);
    value >>= kBitsPerByte;
  }
}

// Encode a PositionTableEntry.
void EncodeEntry(std::vector<byte>& bytes,  // NOLINT(runtime/references)
                 const PositionTableEntry& entry) {
  // We only accept ascending code offsets.
  DCHECK_GE(entry.code_offset, 0);
  // Since code_offset is not negative, we use sign to encode is_statement.
  EncodeInt(bytes,
            entry.is_statement ? entry.code_offset : -entry.code_offset - 1);
  EncodeInt(bytes, entry.source_position);
}

void EncodeUncompressedEntry(std::vector<byte>* bytes,
                             const PositionTableEntry& entry) {
  DCHECK_GE(entry.code_offset, 0);

  // Since code_offset is not negative, we use sign to encode {is_statement}.
  const int code_offset =
      entry.is_statement ? entry.code_offset : -entry.code_offset - 1;
  EncodeUncompressedInt(bytes, code_offset);
  EncodeUncompressedInt(bytes, entry.source_position);
}

// Helper: Decode an integer.
template <typename T>
T DecodeInt(Vector<const byte> bytes, int* index) {
  byte current;
  int shift = 0;
  T decoded = 0;
  bool more;
  do {
    current = bytes[(*index)++];
    decoded |= static_cast<typename std::make_unsigned<T>::type>(
                   ValueBits::decode(current))
               << shift;
    more = MoreBit::decode(current);
    shift += ValueBits::kSize;
  } while (more);
  DCHECK_GE(decoded, 0);
  decoded = (decoded >> 1) ^ (-(decoded & 1));
  return decoded;
}

template <typename T>
T DecodeUncompressedInt(Vector<const byte> bytes, int* index) {
  static const int kIterations = sizeof(T);
  byte current;
  T value = 0;
  int shift = 0;

  for (int i = 0; i < kIterations; ++i) {
    current = bytes[(*index)++];
    value |= static_cast<T>(current) << shift;
    shift += kBitsPerByte;
  }
  return value;
}

void DecodeEntry(Vector<const byte> bytes, int* index,
                 PositionTableEntry* entry) {
  int tmp = DecodeInt<int>(bytes, index);
  if (tmp >= 0) {
    entry->is_statement = true;
    entry->code_offset = tmp;
  } else {
    entry->is_statement = false;
    entry->code_offset = -(tmp + 1);
  }
  entry->source_position = DecodeInt<int64_t>(bytes, index);
}

void DecodeUncompressedEntry(Vector<const byte> bytes, int* index,
                             PositionTableEntry* entry) {
  int raw_code_offset = DecodeUncompressedInt<int>(bytes, index);
  if (raw_code_offset >= 0) {
    entry->is_statement = true;
    entry->code_offset = raw_code_offset;
  } else {
    entry->is_statement = false;
    entry->code_offset = -(raw_code_offset + 1);
  }
  entry->source_position = DecodeUncompressedInt<int64_t>(bytes, index);
}

Vector<const byte> VectorFromByteArray(ByteArray byte_array) {
  return Vector<const byte>(byte_array.GetDataStartAddress(),
                            byte_array.length());
}

#ifdef ENABLE_SLOW_DCHECKS
void CheckTableEquals(
    std::vector<PositionTableEntry>& raw_entries,  // NOLINT(runtime/references)
    SourcePositionTableIterator& encoded) {        // NOLINT(runtime/references)
  // Brute force testing: Record all positions and decode
  // the entire table to verify they are identical.
  auto raw = raw_entries.begin();
  for (; !encoded.done(); encoded.Advance(), raw++) {
    DCHECK(raw != raw_entries.end());
    DCHECK_EQ(encoded.code_offset(), raw->code_offset);
    DCHECK_EQ(encoded.source_position().raw(), raw->source_position);
    DCHECK_EQ(encoded.is_statement(), raw->is_statement);
  }
  DCHECK(raw == raw_entries.end());
}
#endif

}  // namespace

SourcePositionTableBuilder::SourcePositionTableBuilder(
    SourcePositionTableBuilder::RecordingMode mode)
    : format_(FLAG_enable_uncompressed_source_position_table
                  ? SourcePositionTableFormat::kUncompressed
                  : SourcePositionTableFormat::kCompressed),
      mode_(mode),
      previous_() {
  // Write marker byte to signal the format used.
  bytes_.push_back(format_);
}

void SourcePositionTableBuilder::AddPosition(size_t code_offset,
                                             SourcePosition source_position,
                                             bool is_statement) {
  if (Omit()) return;
  DCHECK(source_position.IsKnown());

  int offset = static_cast<int>(code_offset);
  PositionTableEntry entry{offset, source_position.raw(), is_statement};

  if (format_ == SourcePositionTableFormat::kCompressed) {
    AddCompressedEntry(entry);
  } else {
    DCHECK_EQ(format_, SourcePositionTableFormat::kUncompressed);
    AddUncompressedEntry(entry);
  }
}

void SourcePositionTableBuilder::AddCompressedEntry(
    const PositionTableEntry& entry) {
  PositionTableEntry tmp(entry);
  SubtractFromEntry(tmp, previous_);
  EncodeEntry(bytes_, tmp);
  previous_ = entry;
#ifdef ENABLE_SLOW_DCHECKS
  raw_entries_.push_back(entry);
#endif
}

void SourcePositionTableBuilder::AddUncompressedEntry(
    const PositionTableEntry& entry) {
  EncodeUncompressedEntry(&bytes_, entry);
  previous_ = entry;
#ifdef ENABLE_SLOW_DCHECKS
  raw_entries_.push_back(entry);
#endif
}

Handle<ByteArray> SourcePositionTableBuilder::ToSourcePositionTable(
    Isolate* isolate) {
  if (bytes_.empty()) return isolate->factory()->empty_byte_array();
  DCHECK(!Omit());

  Handle<ByteArray> table = isolate->factory()->NewByteArray(
      static_cast<int>(bytes_.size()), AllocationType::kOld);
  MemCopy(table->GetDataStartAddress(), bytes_.data(), bytes_.size());

#ifdef ENABLE_SLOW_DCHECKS
  // Brute force testing: Record all positions and decode
  // the entire table to verify they are identical.
  SourcePositionTableIterator it(*table, SourcePositionTableIterator::kAll);
  CheckTableEquals(raw_entries_, it);
  // No additional source positions after creating the table.
  mode_ = OMIT_SOURCE_POSITIONS;
#endif
  return table;
}

OwnedVector<byte> SourcePositionTableBuilder::ToSourcePositionTableVector() {
  if (bytes_.empty()) return OwnedVector<byte>();
  DCHECK(!Omit());

  OwnedVector<byte> table = OwnedVector<byte>::Of(bytes_);

#ifdef ENABLE_SLOW_DCHECKS
  // Brute force testing: Record all positions and decode
  // the entire table to verify they are identical.
  SourcePositionTableIterator it(table.as_vector(),
                                 SourcePositionTableIterator::kAll);
  CheckTableEquals(raw_entries_, it);
  // No additional source positions after creating the table.
  mode_ = OMIT_SOURCE_POSITIONS;
#endif
  return table;
}

SourcePositionTableIterator::SourcePositionTableIterator(ByteArray byte_array,
                                                         IterationFilter filter)
    : raw_table_(VectorFromByteArray(byte_array)), filter_(filter) {
  if (byte_array.length() > 0) {
    index_ = 1;
    format_ = static_cast<SourcePositionTableFormat>(byte_array.get(0));
  }
  Advance();
}

SourcePositionTableIterator::SourcePositionTableIterator(
    Handle<ByteArray> byte_array, IterationFilter filter)
    : table_(byte_array), filter_(filter) {
  if (byte_array->length() > 0) {
    index_ = 1;
    format_ = static_cast<SourcePositionTableFormat>(byte_array->get(0));
  }
  Advance();
#ifdef DEBUG
  // We can enable allocation because we keep the table in a handle.
  no_gc.Release();
#endif  // DEBUG
}

SourcePositionTableIterator::SourcePositionTableIterator(
    Vector<const byte> bytes, IterationFilter filter)
    : raw_table_(bytes), filter_(filter) {
  if (bytes.length() > 0) {
    index_ = 1;
    format_ = static_cast<SourcePositionTableFormat>(bytes[0]);
  }
  Advance();
#ifdef DEBUG
  // We can enable allocation because the underlying vector does not move.
  no_gc.Release();
#endif  // DEBUG
}

void SourcePositionTableIterator::Advance() {
  Vector<const byte> bytes =
      table_.is_null() ? raw_table_ : VectorFromByteArray(*table_);
  if (bytes.length() == 0) {
    index_ = kDone;
    return;
  }
  if (format_ == SourcePositionTableFormat::kCompressed) {
    AdvanceCompressed();
    return;
  }

  DCHECK_EQ(format_, SourcePositionTableFormat::kUncompressed);
  AdvanceUncompressed();
}

void SourcePositionTableIterator::AdvanceCompressed() {
  DCHECK_EQ(format_, SourcePositionTableFormat::kCompressed);
  Vector<const byte> bytes =
      table_.is_null() ? raw_table_ : VectorFromByteArray(*table_);
  DCHECK(!done());
  DCHECK(index_ >= 0 && index_ <= bytes.length());
  bool filter_satisfied = false;
  while (!done() && !filter_satisfied) {
    if (index_ >= bytes.length()) {
      index_ = kDone;
    } else {
      PositionTableEntry tmp;
      DecodeEntry(bytes, &index_, &tmp);
      AddAndSetEntry(current_, tmp);
      SourcePosition p = source_position();
      filter_satisfied = (filter_ == kAll) ||
                         (filter_ == kJavaScriptOnly && p.IsJavaScript()) ||
                         (filter_ == kExternalOnly && p.IsExternal());
    }
  }
}

void SourcePositionTableIterator::AdvanceUncompressed() {
  DCHECK_EQ(format_, SourcePositionTableFormat::kUncompressed);
  DCHECK(!done());

  Vector<const byte> bytes =
      table_.is_null() ? raw_table_ : VectorFromByteArray(*table_);
  bool filter_satisfied = false;
  while (!done() && !filter_satisfied) {
    if (index_ >= bytes.length()) {
      index_ = kDone;
    } else {
      DecodeUncompressedEntry(bytes, &index_, &current_);
      SourcePosition p = source_position();
      filter_satisfied = (filter_ == kAll) ||
                         (filter_ == kJavaScriptOnly && p.IsJavaScript()) ||
                         (filter_ == kExternalOnly && p.IsExternal());
    }
  }
}

namespace {

SourcePosition LookupSourcePositionLinear(ByteArray source_position_table,
                                          int code_offset) {
  SourcePosition result(0);
  for (SourcePositionTableIterator iterator(source_position_table);
       !iterator.done() && iterator.code_offset() <= code_offset;
       iterator.Advance()) {
    result = iterator.source_position();
  }
  return result;
}

constexpr int kUncompressedEntrySize = sizeof(int) + sizeof(int64_t);

PositionTableEntry GetSourcePositionAt(Vector<const byte> bytes, size_t index) {
  int raw_index = static_cast<int>(index) * kUncompressedEntrySize + 1;
  DCHECK_LE(raw_index, bytes.size() - kUncompressedEntrySize);

  PositionTableEntry result;
  DecodeUncompressedEntry(bytes, &raw_index, &result);
  return result;
}

SourcePosition LookupSourcePositionBinarySearch(ByteArray source_position_table,
                                                int code_offset) {
  Vector<const byte> bytes = VectorFromByteArray(source_position_table);
  DCHECK_EQ(bytes.size() % kUncompressedEntrySize, 1);
  const size_t entry_count = bytes.size() / kUncompressedEntrySize;
  size_t left = 0;
  size_t right = entry_count;

  // Use the variant that findes the left-most element. If the given
  // {code_offset} has no entry in the table, {left} contains the number
  // of entries with a smaller code offset then {code_offset}.
  while (left < right) {
    const size_t middle = left + (right - left) / 2;
    PositionTableEntry entry = GetSourcePositionAt(bytes, middle);
    if (entry.code_offset < code_offset) {
      left = middle + 1;
    } else {
      right = middle;
    }
  }

  // Since left does not necessarily find an entry, but point to the place
  // where {code_offset} can be inserted, {left} might be equal to
  // {entry_count}. In that case we return the last entry.
  if (left == entry_count) left--;

  // The found entry might have a larger code offset than what we are looking
  // for (as binary search finds the position where the given {code_offset}
  // would be). In this case we pick the predecessor entry.
  PositionTableEntry result = GetSourcePositionAt(bytes, left);
  if (result.code_offset > code_offset && left > 0) {
    result = GetSourcePositionAt(bytes, left - 1);
  }
  DCHECK(SourcePosition::FromRaw(result.source_position).IsJavaScript());
  return SourcePosition::FromRaw(result.source_position);
}

}  // namespace

SourcePosition LookupSourcePosition(ByteArray source_position_table,
                                    int code_offset) {
  if (source_position_table.length() == 0) return SourcePosition::Unknown();

  if (FLAG_enable_uncompressed_source_position_table) {
    return LookupSourcePositionBinarySearch(source_position_table, code_offset);
  }
  return LookupSourcePositionLinear(source_position_table, code_offset);
}

}  // namespace internal
}  // namespace v8
