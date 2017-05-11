// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTERPRETER_BYTECODE_SWITCH_TABLE_H_
#define V8_INTERPRETER_BYTECODE_SWITCH_TABLE_H_

#include "src/bit-vector.h"
#include "src/zone/zone.h"

namespace v8 {
namespace internal {
namespace interpreter {

class BytecodeArrayBuilder;

// A switch table for a set of targets in a bytecode array. When an entry in the
// table is bound, it represents a known position in the bytecode array. If no
// entries match, the switch falls through.
class V8_EXPORT_PRIVATE BytecodeSwitchTable final : public ZoneObject {
 public:
  // Constructs a new BytecodeSwitchTable in |zone| with the given number of
  // entries, where the indices of the table start at |index_base|.
  static BytecodeSwitchTable* New(Zone* zone, int num_entries, int index_base) {
    DCHECK_GT(num_entries, 0);
    return new (zone) BytecodeSwitchTable(zone, num_entries, index_base);
  }

  size_t table_index() const { return table_index_; }
  size_t switch_offset() const { return switch_offset_; }
  int index_base() const { return index_base_; }
  int size() const { return bound_.length(); }
  bool is_bound(int index) const {
    DCHECK_GE(index, index_base_);
    DCHECK_LT(index, index_base_ + size());
    return bound_.Contains(index - index_base_);
  }

  size_t ConstantPoolEntryFor(int index) {
    DCHECK_NE(table_index_, kInvalidIndex);
    DCHECK_GE(index, index_base_);
    return table_index_ + index - index_base_;
  }

 private:
  static const size_t kInvalidIndex = static_cast<size_t>(-1);
  static const size_t kInvalidOffset = static_cast<size_t>(-1);

  BytecodeSwitchTable(Zone* zone, int num_entries, int index_base)
      : table_index_(kInvalidIndex),
        switch_offset_(kInvalidOffset),
        index_base_(index_base),
        bound_(num_entries, zone) {}

  void mark_bound(int index) {
    DCHECK_GE(index, index_base_);
    DCHECK_LT(index, index_base_ + size());
    bound_.Add(index - index_base_);
  }

  void set_table_index(size_t index) {
    DCHECK_EQ(table_index_, kInvalidIndex);
    table_index_ = index;
  }
  void set_switch_offset(size_t offset) {
    DCHECK_EQ(switch_offset_, kInvalidOffset);
    switch_offset_ = offset;
  }

  size_t table_index_;
  size_t switch_offset_;
  int index_base_;
  BitVector bound_;

  friend class BytecodeArrayWriter;
};

}  // namespace interpreter
}  // namespace internal
}  // namespace v8

#endif  // V8_INTERPRETER_BYTECODE_SWITCH_TABLE_H_
