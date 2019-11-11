// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SNAPSHOT_COMPRESSED_DATA_H_
#define V8_SNAPSHOT_COMPRESSED_DATA_H_

#include "src/snapshot/serializer-common.h"
#include "src/snapshot/serializer.h"

namespace v8 {
namespace internal {

class V8_EXPORT_PRIVATE CompressedData : public SerializedData {
 public:
  // Used when producing.
  explicit CompressedData(const std::vector<byte>* payload,
                          const Serializer* cs, uint32_t header_size,
                          uint32_t num_reservations_offset,
                          uint32_t payload_length_offset);

  // Used when consuming.
  explicit CompressedData(const byte* data, uint32_t size, uint32_t header_size,
                          uint32_t num_reservations_offset,
                          uint32_t payload_length_offset);

 private:
  uint32_t CompressPayload(const byte* payload, uint32_t payload_length,
                           uint32_t header_size);
  void DecompressPayload(const byte* data, uint32_t size, uint32_t header_size);
  void AllocateData(uint32_t size);
  void ReallocateData(uint32_t size);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SNAPSHOT_COMPRESSED_DATA_H_
