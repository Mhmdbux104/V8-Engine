// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_BASELINE_BYTECODE_OFFSET_ITERATOR_H_
#define V8_BASELINE_BYTECODE_OFFSET_ITERATOR_H_

#include "src/base/vlq.h"
#include "src/common/globals.h"
#include "src/interpreter/bytecode-array-iterator.h"
#include "src/objects/code.h"
#include "src/objects/fixed-array.h"

namespace v8 {
namespace internal {

class BytecodeArray;

namespace baseline {

class V8_EXPORT_PRIVATE BytecodeOffsetIterator {
 public:
  // TODO(pthier): Create un-handlified version.
  BytecodeOffsetIterator(Handle<ByteArray> mapping_table,
                         Handle<BytecodeArray> bytecodes);
  ~BytecodeOffsetIterator();

  inline void Advance() {
    DCHECK(!done());
    current_pc_start_ = current_pc_end_;
    if (current_index_ < data_length_) {
      current_pc_end_ += ReadPosition();
    }
    bytecode_iterator_.Advance();
  }

  inline void AdvanceToBytecodeOffset(int bytecode_offset) {
    while (current_bytecode_offset() < bytecode_offset) {
      Advance();
    }
    DCHECK(bytecode_offset == current_bytecode_offset() ||
           // If kFunctionEntryBytecodeOffset is passed as bytecode_ofset, we
           // want to return the PC for the first real bytecode.
           bytecode_offset == kFunctionEntryBytecodeOffset);
  }

  inline void AdvanceToPC(Address pc) {
    while (current_pc_end() < pc) {
      Advance();
    }
    // pc could be inside the baseline prologue, wich means we didn't record any
    // position for it.
    DCHECK((pc > current_pc_start() || current_bytecode_offset() == 0) &&
           pc <= current_pc_end());
  }

  inline bool done() const {
    // Note: current_index_ always points to the next index to read from.
    return current_index_ > data_length_;
  }
  inline Address current_pc_start() const {
    DCHECK(!done());
    return current_pc_start_;
  }
  inline Address current_pc_end() const {
    DCHECK(!done());
    return current_pc_end_;
  }

  inline int current_bytecode_offset() const {
    DCHECK(!done());
    return bytecode_iterator_.current_offset();
  }

  static void UpdatePointersCallback(void* iterator) {
    reinterpret_cast<BytecodeOffsetIterator*>(iterator)->UpdatePointers();
  }

  void UpdatePointers();

 private:
  inline int ReadPosition() {
    return base::VLQDecodeUnsigned(data_start_address_, &current_index_);
  }

  Handle<ByteArray> mapping_table_;
  byte* data_start_address_;
  int data_length_;
  int current_index_;
  Address current_pc_start_;
  Address current_pc_end_;
  interpreter::BytecodeArrayIterator bytecode_iterator_;
  LocalHeap* local_heap_;
};

}  // namespace baseline
}  // namespace internal
}  // namespace v8

#endif  // V8_BASELINE_BYTECODE_OFFSET_ITERATOR_H_
