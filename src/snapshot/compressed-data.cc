// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/snapshot/compressed-data.h"
#include <bits/stdint-uintn.h>

#include "src/utils/memcopy.h"
#include "third_party/zlib/chromeconf.h"
#include "third_party/zlib/google/compression_utils_portable.h"

namespace v8 {
namespace internal {

CompressedData::CompressedData(const std::vector<byte>* payload,
                               const Serializer* cs, uint32_t header_size,
                               uint32_t num_reservations_offset,
                               uint32_t payload_length_offset) {
  DisallowHeapAllocation no_gc;
  std::vector<Reservation> reservations = cs->EncodeReservations();

  // Calculate sizes.
  uint32_t reservation_size =
      static_cast<uint32_t>(reservations.size()) * kUInt32Size;
  uint32_t payload_offset = header_size + reservation_size;
  uint32_t padded_payload_offset = POINTER_SIZE_ALIGN(payload_offset);

  // Compressesing payload first, since the compressor allocates memory for the
  // header.
  uint32_t compressed_size =
      CompressPayload(payload->data(), static_cast<uint32_t>(payload->size()),
                      padded_payload_offset);

  // Zero out pre-payload data. Part of that is only used for padding.
  memset(data_, 0, padded_payload_offset);

  // Set header values.
  SetMagicNumber();
  SetHeaderValue(num_reservations_offset,
                 static_cast<int>(reservations.size()));
  SetHeaderValue(payload_length_offset, compressed_size);

  // Copy reservation chunk sizes.
  CopyBytes(data_ + header_size, reinterpret_cast<byte*>(reservations.data()),
            reservation_size);
}

CompressedData::CompressedData(const byte* data, uint32_t size,
                               uint32_t header_size,
                               uint32_t num_reservations_offset,
                               uint32_t payload_length_offset) {
  uint32_t reservation_size =
      GetHeaderValue(data, num_reservations_offset) * kUInt32Size;
  uint32_t payload_offset = header_size + reservation_size;
  uint32_t padded_payload_offset = POINTER_SIZE_ALIGN(payload_offset);
  uint32_t compressed_size = GetHeaderValue(data, payload_length_offset);
  DCHECK_EQ(padded_payload_offset + compressed_size, size);
  if (data != nullptr && size != 0) {
    DecompressPayload(data, compressed_size, padded_payload_offset);
  }
}

void CompressedData::AllocateData(uint32_t size) {
  DCHECK(!owns_data_);
  data_ = NewArray<byte>(size);
  size_ = size;
  owns_data_ = true;
}

void CompressedData::ReallocateData(uint32_t size) {
  DCHECK(owns_data_);
  byte* new_data = NewArray<byte>(size);
  MemCopy(new_data, data_, size);
  DeleteArray(data_);
  data_ = new_data;
  size_ = size;
}

uint32_t CompressedData::CompressPayload(const byte* payload,
                                         uint32_t payload_length,
                                         uint32_t header_size) {
  static_assert(sizeof(Cr_z_Bytef) == 1, "");
  const Cr_z_uLongf input_size = static_cast<Cr_z_uLongf>(payload_length);

  Cr_z_uLongf compressed_data_size =
      zlib_internal::GZipExpectedCompressedSize(input_size);

  // Allocating >= the final amount we will need.
  AllocateData(header_size + static_cast<uint32_t>(compressed_data_size));

  // TODO - do raw compression
  if (zlib_internal::GzipCompressHelper(data_ + header_size,
                                        &compressed_data_size,
                                        bit_cast<const Cr_z_Bytef*>(payload),
                                        input_size, nullptr, nullptr) != Z_OK) {
    free(data_);
    DCHECK(false);
  }

  // Reallocating to exactly the size we need.
  ReallocateData(header_size + static_cast<uint32_t>(compressed_data_size));
  DCHECK_EQ(input_size, zlib_internal::GetUncompressedSize(data_, size_));
  return static_cast<uint32_t>(compressed_data_size);
}

void CompressedData::DecompressPayload(const byte* data, uint32_t size,
                                       uint32_t header_size) {
  const Bytef* payload_bytef = bit_cast<const Bytef*>(data + header_size);
  uLongf uncompressed_size =
      zlib_internal::GetUncompressedSize(payload_bytef, size);
  Vector<byte> payload_dest =
      Vector<byte>::New(header_size + uncompressed_size);
  // Copying the headers.
  MemCopy(payload_dest.begin(), data, header_size);

  // TODO - do raw decompression
  if (zlib_internal::GzipUncompressHelper(
          bit_cast<Bytef*>(payload_dest.begin() + header_size),
          &uncompressed_size, payload_bytef, size) != Z_OK) {
    payload_dest.Dispose();
    return;
  }
  owns_data_ = true;
  data_ = payload_dest.begin();
  size_ = static_cast<uint32_t>(uncompressed_size) + header_size;
}

}  // namespace internal
}  // namespace v8
