// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.


#include "src/snapshot/snapshot-source-sink.h"

#include <iostream>

#include "src/base/logging.h"
#include "src/handles-inl.h"
#include "src/objects-inl.h"

namespace v8 {
namespace internal {

int g_number_of_bytes;
int g_i;

void SnapshotByteSink::Put(byte b, const char* description) {
  data_.push_back(b);
  const size_t len = data_.size();
  if (len > 0x59dd0 - 0x1000 &&
      data_[len-1] == 0xf0 &&
      data_[len-2] == 0x5d &&
      data_[len-3] == 0x89 &&
      data_[len-4] == 0x48 &&
      data_[len-5] == 0xe0 &&
      data_[len-6] == 0x75 &&
      data_[len-7] == 0x89 &&
      data_[len-8] == 0x4c &&
      data_[len-9] == 0xd0 &&
      data_[len-10] == 0x4d &&
      data_[len-11] == 0x89 &&
      data_[len-12] == 0x4c &&
      data_[len-13] == 0xcc &&
      data_[len-14] == 0x0 &&
      true) {
    char hex[100];
    sprintf(hex, "%zx", len);
    std::cerr << "len " << hex << " " << g_number_of_bytes << " " << g_i << std::endl;
    CHECK(false);
  }
      // 00 cc 4c 89 4d d0 4c 89  75 e0 48 89 5d f0
}

void SnapshotByteSink::PutInt(uintptr_t integer, const char* description) {
  DCHECK_LT(integer, 1 << 30);
  integer <<= 2;
  int bytes = 1;
  if (integer > 0xFF) bytes = 2;
  if (integer > 0xFFFF) bytes = 3;
  if (integer > 0xFFFFFF) bytes = 4;
  integer |= (bytes - 1);
  Put(static_cast<int>(integer & 0xFF), "IntPart1");
  if (bytes > 1) Put(static_cast<int>((integer >> 8) & 0xFF), "IntPart2");
  if (bytes > 2) Put(static_cast<int>((integer >> 16) & 0xFF), "IntPart3");
  if (bytes > 3) Put(static_cast<int>((integer >> 24) & 0xFF), "IntPart4");
}


void SnapshotByteSink::PutRaw(const byte* data, int number_of_bytes,
                              const char* description) {
  g_number_of_bytes = number_of_bytes;
  for (int i = 0; i < number_of_bytes; ++i) {
    g_i = i;
    Put(data[i], description);
  }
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
