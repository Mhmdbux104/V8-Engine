// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/snapshot/compressed-snapshot-data.h"

#include "src/utils/memcopy.h"
#include "third_party/zlib/google/compression_utils_portable.h"

namespace v8 {
namespace internal {

Vector<const byte> CompressedSnapshotData::Decompress() {
  if (!owned_bytes_.empty()) {
    return owned_bytes_;
  }
  DCHECK(!input_bytes_.empty());
  DCHECK(is_compressed_);
  // Do decompression
  DecompressHelper();
  return owned_bytes_;
}

Vector<const byte> CompressedSnapshotData::Compress() {
  if (!owned_bytes_.empty()) {
    return owned_bytes_;
  }
  DCHECK(!input_bytes_.empty());
  DCHECK(!is_compressed_);
  // Do compression
  CompressHelper();
  return owned_bytes_;
}

void CompressedSnapshotData::Reallocate(uint32_t size) {
  DCHECK(size <= owned_bytes_.size());
  Vector<byte> new_data = Vector<byte>::New(size);
  MemCopy(new_data.begin(), owned_bytes_.begin(), size);
  owned_bytes_.Dispose();
  owned_bytes_ = new_data;
}

uint32_t GetUncompressedSize(const Bytef* compressed_data, size_t length) {
  uint32_t size;
  if (length < sizeof(size)) {
    return 0;
  }

  MemCopy(&size, compressed_data, sizeof(size));
  return size;
}

void CompressedSnapshotData::CompressHelper() {
  base::ElapsedTimer timer;
  if (FLAG_profile_deserialization) timer.Start();

  static_assert(sizeof(Bytef) == 1, "");
  const uLongf input_size = static_cast<uLongf>(input_bytes_.size());
  uint32_t payload_length = static_cast<uint32_t>(input_bytes_.size());

  uLongf compressed_data_size = compressBound(input_size);

  // Allocating >= the final amount we will need.
  owned_bytes_ =
      Vector<byte>::New(sizeof(payload_length) + input_bytes_.size());
  // Since we are doing raw compression (no zlib or gzip headers), we need to
  // manually store the uncompressed size.
  MemCopy(owned_bytes_.begin(), &payload_length, sizeof(payload_length));

  if (zlib_internal::CompressHelper(
          zlib_internal::ZRAW, owned_bytes_.begin() + sizeof(payload_length),
          &compressed_data_size, bit_cast<const Bytef*>(input_bytes_.begin()),
          input_size, Z_DEFAULT_COMPRESSION, nullptr, nullptr) != Z_OK) {
    owned_bytes_.Dispose();
    CHECK_WITH_MSG(false, "Failed v8 snapshot compression.");
  }

  // Reallocating to exactly the size we need.
  Reallocate(static_cast<uint32_t>(compressed_data_size) +
             sizeof(payload_length));
  DCHECK_EQ(input_size,
            GetUncompressedSize(owned_bytes_.begin(), owned_bytes_.size()));

  if (FLAG_profile_deserialization) {
    double ms = timer.Elapsed().InMillisecondsF();
    PrintF("[Compressing %d bytes took %0.3f ms]\n", payload_length, ms);
  }
}

void CompressedSnapshotData::DecompressHelper() {
  base::ElapsedTimer timer;
  if (FLAG_profile_deserialization) timer.Start();

  const Bytef* input_bytef = bit_cast<const Bytef*>(input_bytes_.begin());
  // Retrieving manually stored pre-compression payload length, since we are
  // using raw compression and not using a header with uncompressed size built
  // in.
  uint32_t uncompressed_payload_length =
      GetUncompressedSize(input_bytef, input_bytes_.size());
  input_bytef += sizeof(uncompressed_payload_length);

  uLongf uncompressed_size = uncompressed_payload_length;

  owned_bytes_ = Vector<byte>::New(uncompressed_size);

  if (zlib_internal::UncompressHelper(
          zlib_internal::ZRAW, bit_cast<Bytef*>(owned_bytes_.begin()),
          &uncompressed_size, input_bytef,
          static_cast<uLongf>(input_bytes_.size() -
                              sizeof(uncompressed_payload_length))) != Z_OK) {
    owned_bytes_.Dispose();
    CHECK_WITH_MSG(false, "Failed v8 snapshot decompression.");
  }

  if (FLAG_profile_deserialization) {
    double ms = timer.Elapsed().InMillisecondsF();
    PrintF("[Decompressing %d bytes took %0.3f ms]\n",
           uncompressed_payload_length, ms);
  }
}

}  // namespace internal
}  // namespace v8
