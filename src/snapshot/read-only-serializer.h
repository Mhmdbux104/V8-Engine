// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SNAPSHOT_READ_ONLY_SERIALIZER_H_
#define V8_SNAPSHOT_READ_ONLY_SERIALIZER_H_

#include <bitset>
#include "include/v8.h"
#include "src/snapshot/roots-serializer.h"

namespace v8 {
namespace internal {

class ReadOnlySerializer : public RootsSerializer {
 public:
  explicit ReadOnlySerializer(Isolate* isolate);
  ~ReadOnlySerializer() override;

  void SerializeReadOnlyRoots();

  void FinalizeSerialization();

  bool SerializeUsingReadOnlyObjectCache(SnapshotByteSink* sink,
                                         HeapObject* obj, HowToCode how_to_code,
                                         WhereToPoint where_to_point, int skip);

 private:
  void SerializeObject(HeapObject* o, HowToCode how_to_code,
                       WhereToPoint where_to_point, int skip) override;
  bool MustBeDeferred(HeapObject* object) override;

  ObjectCacheIndexMap object_cache_index_map_;

  DISALLOW_COPY_AND_ASSIGN(ReadOnlySerializer);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SNAPSHOT_READ_ONLY_SERIALIZER_H_
