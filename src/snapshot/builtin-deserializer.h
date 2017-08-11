// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SNAPSHOT_BUILTIN_DESERIALIZER_H_
#define V8_SNAPSHOT_BUILTIN_DESERIALIZER_H_

#include "src/snapshot/deserializer.h"

namespace v8 {
namespace internal {

class SnapshotData;

class BuiltinDeserializer final : public Deserializer {
 public:
  explicit BuiltinDeserializer(const SnapshotData* data)
      : Deserializer(data, false) {}

  void InitializeAndReserveSpace(Isolate* isolate);
  bool DeserializeAllBuiltins();
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SNAPSHOT_BUILTIN_DESERIALIZER_H_
