// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SNAPSHOT_EMBEDDED_EMBEDDED_HEAP_FILE_WRITER_H_
#define V8_SNAPSHOT_EMBEDDED_EMBEDDED_HEAP_FILE_WRITER_H_

#include <fstream>
#include <ostream>
#include <string>
#include <unordered_map>
#include <vector>

#include "src/base/macros.h"
#include "src/common/globals.h"
#include "src/objects/objects.h"
#include "src/roots/roots.h"

namespace v8 {
namespace internal {

class Page;
class ReadOnlyHeap;

#define EMBEDDED_HEAP_LABEL_LIST(V)                          \
  /* Memory chunks */                                        \
  V(uint32_t, v8_embedded_heap_page_count_)                  \
  V(const uint8_t*, v8_embedded_heap_page_blobs_[])          \
  V(uint32_t, v8_embedded_heap_page_sizes_[])                \
  /* Read-only object cache */                               \
  V(uint32_t, v8_embedded_heap_object_cache_size_)           \
  V(v8::internal::Address, v8_embedded_heap_object_cache_[]) \
  /* Read-only roots*/                                       \
  V(v8::internal::Address, v8_embedded_heap_roots_[])

class EmbeddedHeap final {
 public:
  explicit EmbeddedHeap(Isolate* isolate);

  static constexpr size_t kRootsCount =
      static_cast<size_t>(RootIndex::kReadOnlyRootsCount);

  void VisitObject(HeapObject object);
  void VisitTaggedPointer(Address address);
  void AddCachedReadOnlyObject(HeapObject object);
  void Print(std::ostream& stream) const;

 private:
  // Untagged Address relative to the blob start.
  using BlobIndex_t = size_t;

  struct PageInfo {
    BlobIndex_t blob_index;
    size_t size;
  };

  BlobIndex_t ToBlobIndex(Address address) const;

  std::string LabelName(BlobIndex_t index) const;

  void PrintPrelude(std::ostream& stream) const;
  void PrintLabel(std::ostream& stream, std::string const& label) const;
  void PrintPointer(std::ostream& stream, BlobIndex_t pointer) const;
  void PrintLong(std::ostream& stream, uint32_t value) const;
  void PrintComment(std::ostream& stream, const char* comment) const;

  void VisitPage(Page* page);
  void VisitPointer(void* address);
  // Slightly lower level function than visit pointer for weird, out of bounds
  // values.
  void PatchBlobPointer(void* address, BlobIndex_t value);

  void NeedsLabel(BlobIndex_t index);
  void MarkAsPointer(BlobIndex_t index);

  // Per page information.
  std::unordered_map<Page*, PageInfo> page_infos_;
  // All pages of the read-only heap combined into a single blob. Pointers
  // within the blob are never tagged.
  std::vector<byte> blob_;
  // A slot is a pointer if it is iterated over by Iterate.
  std::vector<bool> pointers_;
  // Should a pointer be tagged or left alone.
  std::vector<bool> tagged_;
  // A slot is a label if some other pointer contains it.
  std::vector<bool> labels_;
  // If we have a good name for a label it is stored here.
  std::unordered_map<BlobIndex_t, std::string> pretty_labels_;

  BlobIndex_t read_only_roots_[kRootsCount];
  std::vector<BlobIndex_t> read_only_object_cache_;

  DISALLOW_COPY_AND_ASSIGN(EmbeddedHeap);
};

class EmbeddedHeapFileWriterInterface {
 public:
  virtual void CreateEmbeddedHeap(Isolate* isolate) = 0;
  virtual void AddCachedReadOnlyObject(HeapObject object) = 0;
};

class EmbeddedHeapFileWriter final : public EmbeddedHeapFileWriterInterface {
 public:
  void CreateEmbeddedHeap(Isolate* isolate) override;
  void AddCachedReadOnlyObject(HeapObject object) override;
  void WriteFile(const char* embedded_heap_file_path);

 private:
  std::unique_ptr<EmbeddedHeap> embedded_heap_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_SNAPSHOT_EMBEDDED_EMBEDDED_HEAP_FILE_WRITER_H_
