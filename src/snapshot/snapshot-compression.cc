// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/snapshot/snapshot-compression.h"

#include "src/utils/memcopy.h"
#include "third_party/zlib/google/compression_utils_portable.h"

namespace v8 {
namespace internal {

SnapshotData SnapshotCompression::Reallocate(uint32_t size,
                                             SnapshotData& previous_data) {
  DCHECK(size <= previous_data.size_);
  SnapshotData new_data;
  new_data.AllocateData(size);
  MemCopy(new_data.data_, previous_data.data_, size);
  return new_data;
}

uint32_t GetUncompressedSize(const Bytef* compressed_data, size_t length) {
  uint32_t size;
  if (length < sizeof(size)) {
    return 0;
  }

  MemCopy(&size, compressed_data, sizeof(size));
  return size;
}

SnapshotData SnapshotCompression::Compress(
    const SnapshotData* uncompressed_data) {
  SnapshotData first_snapshot_data;
  base::ElapsedTimer timer;
  if (FLAG_profile_deserialization) timer.Start();

  static_assert(sizeof(Bytef) == 1, "");
  const uLongf input_size =
      static_cast<uLongf>(uncompressed_data->RawData().size());
  uint32_t payload_length =
      static_cast<uint32_t>(uncompressed_data->RawData().size());

  uLongf compressed_data_size = compressBound(input_size);

  // Allocating >= the final amount we will need.
  first_snapshot_data.AllocateData(
      static_cast<uint32_t>(sizeof(payload_length) + compressed_data_size));

  byte* compressed_data =
      const_cast<byte*>(first_snapshot_data.RawData().begin());
  // Since we are doing raw compression (no zlib or gzip headers), we need to
  // manually store the uncompressed size.
  MemCopy(compressed_data, &payload_length, sizeof(payload_length));

  CHECK_EQ(zlib_internal::CompressHelper(
               zlib_internal::ZRAW, compressed_data + sizeof(payload_length),
               &compressed_data_size,
               bit_cast<const Bytef*>(uncompressed_data->RawData().begin()),
               input_size, Z_DEFAULT_COMPRESSION, nullptr, nullptr),
           Z_OK);

  // Reallocating to exactly the size we need.
  SnapshotData resized_snapshot_data = Reallocate(
      static_cast<uint32_t>(compressed_data_size) + sizeof(payload_length),
      first_snapshot_data);
  DCHECK_EQ(input_size,
            GetUncompressedSize(resized_snapshot_data.RawData().begin(),
                                resized_snapshot_data.RawData().size()));

  if (FLAG_profile_deserialization) {
    double ms = timer.Elapsed().InMillisecondsF();
    PrintF("[Compressing %d bytes took %0.3f ms]\n", payload_length, ms);
  }
  PrintF("[compresspre %d]\n", payload_length);  // TODO: delete this!
  PrintF("[compress %lu]\n",
         resized_snapshot_data.RawData().size());  // TODO: delete this!
  PrintF("[compress byte0 %x]\n",
         resized_snapshot_data.RawData().begin()[0]);  // TODO: delete this!
  PrintF("[compress byte1 %x]\n",
         resized_snapshot_data.RawData().begin()[1]);  // TODO: delete this!
  PrintF("[compress byte2 %x]\n",
         resized_snapshot_data.RawData().begin()[2]);  // TODO: delete this!
  PrintF("[compress byte3 %x]\n",
         resized_snapshot_data.RawData().begin()[3]);  // TODO: delete this!
  return resized_snapshot_data;
}

SnapshotData SnapshotCompression::Decompress(
    Vector<const byte> compressed_data) {
  PrintF("[decompress %lu]\n", compressed_data.size());  // TODO: delete this!
  PrintF("[decompress byte0 %x]\n",
         compressed_data.begin()[0]);  // TODO: delete this!
  PrintF("[decompress byte1 %x]\n",
         compressed_data.begin()[1]);  // TODO: delete this!
  PrintF("[decompress byte2 %x]\n",
         compressed_data.begin()[2]);  // TODO: delete this!
  PrintF("[decompress byte3 %x]\n",
         compressed_data.begin()[3]);  // TODO: delete this!
  SnapshotData snapshot_data;
  base::ElapsedTimer timer;
  if (FLAG_profile_deserialization) timer.Start();

  const Bytef* input_bytef = bit_cast<const Bytef*>(compressed_data.begin());

  // Since we are doing raw compression (no zlib or gzip headers), we need to
  // manually retrieve the uncompressed size.
  uint32_t uncompressed_payload_length =
      GetUncompressedSize(input_bytef, compressed_data.size());
  input_bytef += sizeof(uncompressed_payload_length);
  PrintF("[uncompress %d]\n",
         uncompressed_payload_length);  // TODO: delete this!

  snapshot_data.AllocateData(uncompressed_payload_length);

  uLongf uncompressed_size = uncompressed_payload_length;
  CHECK_EQ(zlib_internal::UncompressHelper(
               zlib_internal::ZRAW,
               bit_cast<Bytef*>(snapshot_data.RawData().begin()),
               &uncompressed_size, input_bytef,
               static_cast<uLong>(compressed_data.size() -
                                  sizeof(uncompressed_payload_length))),
           Z_OK);
  PrintF("YAY decompress %lu]\n",
         compressed_data.size());  // TODO: delete this!

  if (FLAG_profile_deserialization) {
    double ms = timer.Elapsed().InMillisecondsF();
    PrintF("[Decompressing %d bytes took %0.3f ms]\n",
           uncompressed_payload_length, ms);
  }
  return snapshot_data;
}

}  // namespace internal
}  // namespace v8
