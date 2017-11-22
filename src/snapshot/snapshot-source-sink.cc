// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.


#include "src/snapshot/snapshot-source-sink.h"

#include "src/base/atomic-utils.h"
#include "src/base/logging.h"
#include "src/handles-inl.h"
#include "src/objects-inl.h"

namespace v8 {
namespace internal {

void SnapshotByteSink::PutInt(uintptr_t integer, const char* description) {
  DCHECK_LT(integer, 1 << 30);
  integer <<= 2;
  int bytes = 1;
  if (integer > 0xff) bytes = 2;
  if (integer > 0xffff) bytes = 3;
  if (integer > 0xffffff) bytes = 4;
  integer |= (bytes - 1);
  Put(static_cast<int>(integer & 0xff), "IntPart1");
  if (bytes > 1) Put(static_cast<int>((integer >> 8) & 0xff), "IntPart2");
  if (bytes > 2) Put(static_cast<int>((integer >> 16) & 0xff), "IntPart3");
  if (bytes > 3) Put(static_cast<int>((integer >> 24) & 0xff), "IntPart4");
}


void SnapshotByteSink::PutRaw(const byte* data, int number_of_bytes,
                              const char* description) {
  data_.insert(data_.end(), data, data + number_of_bytes);
}

void SnapshotByteSink::PutRawAtomicRelaxed(const byte* data,
                                           int number_of_bytes,
                                           int atomic_start_offset,
                                           int atomic_end_offset,
                                           const char* description) {
  DCHECK_LE(0, atomic_start_offset);
  DCHECK_LT(atomic_start_offset, atomic_end_offset);
  DCHECK_LE(atomic_end_offset, number_of_bytes);
  data_.insert(data_.end(), data, data + atomic_start_offset);
  for (int i = atomic_start_offset; i < atomic_end_offset; i++) {
    data_.push_back(base::AsAtomic8::Relaxed_Load<byte>(data + i));
  }
  data_.insert(data_.end(), data + atomic_end_offset, data + number_of_bytes);
}

int SnapshotByteSource::GetBlob(const byte** data) {
  int size = GetInt();
  CHECK(position_ + size <= length_);
  *data = &data_[position_];
  Advance(size);
  return size;
}
}  // namespace internal
}  // namespace v8
