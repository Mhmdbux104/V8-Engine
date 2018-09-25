// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SNAPSHOT_READ_ONLY_SERIALIZER_H_
#define V8_SNAPSHOT_READ_ONLY_SERIALIZER_H_

#include <bitset>
#include "include/v8.h"
#include "src/snapshot/serializer.h"

namespace v8 {
namespace internal {

class ReadOnlySerializer : public Serializer<> {
 public:
  explicit ReadOnlySerializer(Isolate* isolate);
  ~ReadOnlySerializer() override;

  // Serialize ReadOnlySpace linearly.
  void SerializeReadOnlySpace();

  bool can_be_rehashed() const { return can_be_rehashed_; }
  bool root_has_been_serialized(int root_index) const {
    return root_has_been_serialized_.test(root_index);
  }

 private:
  void SerializeObject(HeapObject* o, HowToCode how_to_code,
                       WhereToPoint where_to_point, int skip) override;
  void Synchronize(VisitorSynchronization::SyncTag tag) override;

  void CheckRehashability(HeapObject* obj);

  std::bitset<static_cast<size_t>(RootIndex::kStrongRootListLength)>
      root_has_been_serialized_;
  // Indicates whether we only serialized hash tables that we can rehash.
  // TODO(yangguo): generalize rehashing, and remove this flag.
  bool can_be_rehashed_;

  DISALLOW_COPY_AND_ASSIGN(ReadOnlySerializer);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SNAPSHOT_READ_ONLY_SERIALIZER_H_
