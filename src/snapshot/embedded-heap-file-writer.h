// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SNAPSHOT_EMBEDDED_HEAP_FILE_WRITER_H_
#define V8_SNAPSHOT_EMBEDDED_HEAP_FILE_WRITER_H_

#include <fstream>
#include <ostream>
#include <unordered_map>
#include <vector>

#include "src/base/macros.h"
#include "src/globals.h"
#include "src/objects.h"
#include "src/roots.h"

namespace v8 {
namespace internal {

class Page;
class ReadOnlyHeap;

#define EMBEDDED_HEAP_LABEL_LIST(V)                                           \
  V(int32_t, v8_embedded_heap_blob_size_, 0)                                  \
  V(const uint8_t*, v8_embedded_heap_blob_, nullptr)                          \
  V(const v8::internal::Address*, v8_embedded_heap_read_only_roots_, nullptr) \
  V(uint32_t, v8_embedded_heap_read_only_object_cache_size_, 0)               \
  V(const v8::internal::Address*, v8_embedded_heap_read_only_object_cache_,   \
    nullptr)

// Untagged Address relative to the blob start.
using BlobIndex_t = size_t;

class EmbeddedHeap final {
 public:
  explicit EmbeddedHeap(ReadOnlyHeap* ro_heap);

  static constexpr size_t kRootsCount =
      static_cast<size_t>(RootIndex::kReadOnlyRootsCount);

  void VisitPointer(Address address);
  void AddCachedReadOnlyObject(HeapObject object);
  void Print(std::ostream& stream) const;

 private:
  BlobIndex_t ToBlobIndex(Address address) const;

  void PrintLabel(std::ostream& stream, std::string const& label) const;
  void PrintPointer(std::ostream& stream, BlobIndex_t pointer) const;

  void NeedsLabel(BlobIndex_t index);
  void MarkAsPointer(BlobIndex_t index);

  // Offset into the blob given a page.
  std::unordered_map<Page*, BlobIndex_t> page_blob_index_;
  // All pages of the read-only heap combined into a single blob. Pointers
  // within the blob are always correctly tagged.
  std::vector<byte> blob_;
  // A slot is a pointer if it is iterated over by Iterate.
  std::vector<bool> pointers_;
  // A slot is a label if some other pointer contains it.
  std::vector<bool> labels_;

  BlobIndex_t read_only_roots_[kRootsCount];
  std::vector<BlobIndex_t> read_only_object_cache_;

  DISALLOW_COPY_AND_ASSIGN(EmbeddedHeap);
};

class EmbeddedHeapFileWriter final {
 public:
  void CreateEmbeddedHeap(ReadOnlyHeap* ro_heap);
  void AddCachedReadOnlyObject(HeapObject object);
  void WriteFile(const char* embedded_heap_file_path);

 private:
  std::unique_ptr<EmbeddedHeap> embedded_heap_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SNAPSHOT_EMBEDDED_HEAP_FILE_WRITER_H_
