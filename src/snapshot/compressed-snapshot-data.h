// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SNAPSHOT_COMPRESSED_SNAPSHOT_DATA_H_
#define V8_SNAPSHOT_COMPRESSED_SNAPSHOT_DATA_H_

#include "src/snapshot/serializer-common.h"
#include "src/snapshot/serializer.h"
#include "src/snapshot/snapshot.h"
#include "src/utils/vector.h"

namespace v8 {
namespace internal {

class V8_EXPORT_PRIVATE CompressedSnapshotData {
 public:
  // Used for compressing.
  explicit CompressedSnapshotData(const SnapshotData* snapshot_data)
      : input_bytes_(snapshot_data->RawData()), is_compressed_(false) {}

  // Used for decompressing.
  explicit CompressedSnapshotData(Vector<const byte> compressed_bytes)
      : input_bytes_(compressed_bytes), is_compressed_(true) {}

  explicit CompressedSnapshotData(CompressedSnapshotData&& other) V8_NOEXCEPT
      : input_bytes_(other.input_bytes_),
        is_compressed_(other.is_compressed_) {
    Vector<byte> empty;
    owned_bytes_ = other.owned_bytes_;
    other.owned_bytes_ = empty;
  }

  CompressedSnapshotData(const CompressedSnapshotData&) = delete;
  CompressedSnapshotData& operator=(const CompressedSnapshotData&) = delete;

  ~CompressedSnapshotData() {
    if (!owned_bytes_.empty()) {
      owned_bytes_.Dispose();
    }
  }

  Vector<const byte> Decompress();
  Vector<const byte> Compress();

 private:
  void Reallocate(uint32_t size);
  void CompressHelper();
  void DecompressHelper();
  Vector<byte> owned_bytes_;
  Vector<const byte> input_bytes_;
  bool is_compressed_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SNAPSHOT_COMPRESSED_SNAPSHOT_DATA_H_
