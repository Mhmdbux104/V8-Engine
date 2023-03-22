// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SNAPSHOT_MEMORY_SERIALIZER_DESERIALIZER_H_
#define V8_SNAPSHOT_MEMORY_SERIALIZER_DESERIALIZER_H_

#include <cstdint>
#include <initializer_list>

#include "src/snapshot/snapshot-source-sink.h"

namespace v8 {
namespace internal {

class BaseSpace;

class MemorySerializerDeserializer {
 public:
  enum Bytecode {
    kReadOnlyPage,
    kReadOnlySegment,
    kFinalizeReadOnlyPage,
    kSynchronize,
  };
};

class MemorySerializer {
 public:
  using MemoryRegion = std::pair<Address, size_t>;
  static void Serialize(BaseSpace* space, SnapshotByteSink& sink,
                        Isolate* isolate,
                        std::initializer_list<MemoryRegion> unmapped_regions);

 private:
  using Bytecode = MemorySerializerDeserializer::Bytecode;
};

class MemoryDeserializer {
 public:
  static void Deserialize(SnapshotByteSource& source, Isolate* isolate);

 private:
  using Bytecode = MemorySerializerDeserializer::Bytecode;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SNAPSHOT_MEMORY_SERIALIZER_DESERIALIZER_H_
