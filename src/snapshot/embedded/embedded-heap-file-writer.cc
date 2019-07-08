// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/snapshot/embedded/embedded-heap-file-writer.h"

#include <algorithm>
#include <sstream>

#include "src/heap/read-only-heap.h"
#include "src/heap/spaces-inl.h"
#include "src/heap/spaces.h"
#include "src/objects/maybe-object.h"
#include "src/objects/objects-inl.h"
#include "src/objects/slots-inl.h"
#include "src/utils/ostreams.h"

namespace v8 {
namespace internal {

namespace {

class EmbeddedHeapVisitor : public ObjectVisitor {
 public:
  explicit EmbeddedHeapVisitor(EmbeddedHeap* embedded_heap)
      : embedded_heap_(embedded_heap) {}

  void VisitPointers(HeapObject host, ObjectSlot start, ObjectSlot end) {
    for (ObjectSlot p = start; p < end; ++p) {
      if ((*p).IsHeapObject() && p.address() != 0) {
        DCHECK((*p).IsStrong());
        embedded_heap_->VisitPointer(p.address());
      }
    }
  }

  void VisitPointers(HeapObject host, MaybeObjectSlot start,
                     MaybeObjectSlot end) {
    VisitPointers(host, ObjectSlot(start), ObjectSlot(end));
  }

  // These shouldn't happen in read-only heap.
  void VisitCodeTarget(Code host, RelocInfo* rinfo) { UNREACHABLE(); }
  void VisitEmbeddedPointer(Code host, RelocInfo* rinfo) { UNREACHABLE(); }

 private:
  EmbeddedHeap* const embedded_heap_;

  DISALLOW_COPY_AND_ASSIGN(EmbeddedHeapVisitor);
};

}  // namespace

EmbeddedHeap::EmbeddedHeap(Isolate* isolate) {
  const ReadOnlyHeap* const ro_heap = isolate->heap()->read_only_heap();
  // This only gets populated during deserialization, if it's non-zero here
  // we have a problem.
  DCHECK(!ro_heap->read_only_object_cache_is_initialized());
  ReadOnlySpace* const ro_space = ro_heap->read_only_space();

  BlobIndex_t page_index = 0;
  // Iterate backwards to be more human friendly. Many things will be randomly
  // decided by unoredered_map, but the blob will be in increasing order.
  for (Page* page = ro_space->last_page(); page != nullptr;
       page = page->prev_page()) {
    page_infos_[page].blob_index = page_index;
    page_infos_[page].size = page->size();
    page_index += page->size();
  }

  const size_t blob_size = page_index;
  DCHECK_EQ(blob_size % kTaggedSize, 0);
  blob_.resize(blob_size);
  pointers_.resize(blob_size / kTaggedSize);
  labels_.resize(blob_size / kTaggedSize);

  for (Page* page : *ro_space) {
    BlobIndex_t page_index = page_infos_.at(page).blob_index;
    std::copy_n(reinterpret_cast<const byte*>(page->address()), page->size(),
                &blob_[page_index]);
    NeedsLabel(page_index);
  }

  // Copy the read-only roots.
  const RootsTable& roots_table = isolate->roots_table();
  for (size_t i = 0; i < kRootsCount; ++i) {
    read_only_roots_[i] =
        ToBlobIndex(roots_table[static_cast<RootIndex>(i)] - kHeapObjectTag);
    NeedsLabel(read_only_roots_[i]);
  }

  // Find the 'pretty' labels.
  for (size_t i = 0; i < ReadOnlyRoots::kEntriesCount; ++i) {
    RootIndex root_index = static_cast<RootIndex>(i);
    pretty_labels_[ToBlobIndex(roots_table[root_index] - kHeapObjectTag)] =
        RootsTable::name(root_index);
  }
}

void EmbeddedHeap::VisitObject(HeapObject object) {
  if (object.IsString()) {
    // TODO(goszczycki): Should this do anything else?
    pretty_labels_[ToBlobIndex(object.address())] = "string";
  }
}

void EmbeddedHeap::VisitPointer(Address address) {
  // TODO(goszczycki): Can the pointee be null?
  BlobIndex_t index = ToBlobIndex(address);
  BlobIndex_t pointee_index =
      ToBlobIndex(*reinterpret_cast<Tagged_t*>(&blob_[index]) - kHeapObjectTag);

  *reinterpret_cast<Tagged_t*>(&blob_[index]) = pointee_index + kHeapObjectTag;

  MarkAsPointer(index);
  NeedsLabel(pointee_index);
}

void EmbeddedHeap::AddCachedReadOnlyObject(HeapObject object) {
  // We only embed the read-only roots.
  Page* page = Page::FromHeapObject(object);
  if (page_infos_.count(page) == 0) {
    return;
  }

  DCHECK(!page_infos_.empty());
  BlobIndex_t index = ToBlobIndex(object.address());
  read_only_object_cache_.push_back(index);
  NeedsLabel(index);
}

EmbeddedHeap::BlobIndex_t EmbeddedHeap::ToBlobIndex(Address address) const {
  DCHECK_NE(address, 0);
  DCHECK_TAG_ALIGNED(address);
  Page* const page = Page::FromAddress(address);
  return address - page->address() + page_infos_.at(page).blob_index;
}

void EmbeddedHeap::NeedsLabel(BlobIndex_t index) {
  DCHECK_EQ(index % kTaggedSize, 0);
  labels_[index / kTaggedSize] = true;
}
void EmbeddedHeap::MarkAsPointer(BlobIndex_t index) {
  DCHECK_EQ(index % kTaggedSize, 0);
  pointers_[index / kTaggedSize] = true;
}

std::string EmbeddedHeap::LabelName(BlobIndex_t index) const {
  std::ostringstream ss;
  auto const& pretty_label = pretty_labels_.find(index);
  if (pretty_label == pretty_labels_.end()) {
    ss << ".ptr_" << AsHex(index);
  } else {
    ss << ".known_" << AsHex(index) << "_" << pretty_label->second;
  }
  return ss.str();
}

void EmbeddedHeap::PrintPrelude(std::ostream& stream) const {
  stream << ".macro tagged ptr\n"
            ".quad \\ptr + 1\n"
            ".endm\n";
}

void EmbeddedHeap::Print(std::ostream& stream) const {
  // TODO(goszczycki): Remove this.
  STATIC_ASSERT(kTaggedSize == 8);

  stream << "/* Autogenerated file. Do not edit. */\n\n";
  stream << ".section .rodata\n";
  PrintPrelude(stream);

  PrintLabel(stream, "v8_embedded_heap_page_count_");
  PrintLong(stream, static_cast<uint32_t>(page_infos_.size()));

  // Page starts.
  PrintLabel(stream, "v8_embedded_heap_page_blobs_");
  for (const auto& kv : page_infos_) {
    PrintPointer(stream, kv.second.blob_index);
  }

  // Page lengths.
  PrintLabel(stream, "v8_embedded_heap_page_sizes_");
  for (const auto& kv : page_infos_) {
    PrintLong(stream, static_cast<uint32_t>(kv.second.size));
  }

  // Read-only object cache.
  PrintLabel(stream, "v8_embedded_heap_object_cache_size_");
  PrintLong(stream, static_cast<uint32_t>(read_only_object_cache_.size()));
  PrintLabel(stream, "v8_embedded_heap_object_cache_");
  for (BlobIndex_t address : read_only_object_cache_) {
    PrintPointer(stream, address);
  }

  // Read-only roots.
  PrintLabel(stream, "v8_embedded_heap_roots_");
  for (size_t i = 0; i < kRootsCount; ++i) {
    PrintPointer(stream, read_only_roots_[i]);
  }

  // Blob.
  for (BlobIndex_t i = 0; i < blob_.size(); i += kTaggedSize) {
    Tagged_t value = *reinterpret_cast<const Tagged_t*>(&blob_[i]);
    if (labels_[i / kTaggedSize]) {
      stream << LabelName(i) << ":\n";
    }
    if (pointers_[i / kTaggedSize]) {
      // TODO(goszczycki): Add PlatfromDependentEmbeddedFileWriter API for this
      // stuff.
      stream << "\ttagged " << LabelName(value - kHeapObjectTag) << "\n";
    } else {
      // TODO(goszczycki): Do something clever for strings perhaps?
      constexpr bool kPrefixHex = true;
      stream << "\t.quad " << AsHex(value, 1, kPrefixHex) << "\n";
    }
  }
}

void EmbeddedHeap::PrintLabel(std::ostream& stream,
                              std::string const& label) const {
  stream << "\n.balign 8\n";
  stream << ".global " << label << '\n';
  stream << label << ":\n";
}

void EmbeddedHeap::PrintPointer(std::ostream& stream,
                                BlobIndex_t pointer) const {
  stream << "\t.quad " << LabelName(pointer) << '\n';
}

void EmbeddedHeap::PrintLong(std::ostream& stream, uint32_t value) const {
  stream << "\t.long " << value << '\n';
}

void EmbeddedHeapFileWriter::CreateEmbeddedHeap(Isolate* isolate) {
  DCHECK_NOT_NULL(isolate);
  embedded_heap_.reset(new EmbeddedHeap(isolate));
  EmbeddedHeapVisitor visitor(embedded_heap_.get());
  ReadOnlyHeapObjectIterator iterator(isolate->heap()->read_only_heap());
  for (HeapObject object = iterator.Next(); !object.is_null();
       object = iterator.Next()) {
    embedded_heap_->VisitObject(object);
    object.Iterate(&visitor);
  }
  // TODO(goszczycki): Add some sort of DEBUG only verfication.
}

void EmbeddedHeapFileWriter::AddCachedReadOnlyObject(HeapObject object) {
  embedded_heap_->AddCachedReadOnlyObject(object);
}

void EmbeddedHeapFileWriter::WriteFile(const char* embedded_heap_file_path) {
  if (embedded_heap_file_path == nullptr) return;
  std::ofstream output(embedded_heap_file_path);
  embedded_heap_->Print(output);
}

}  // namespace internal
}  // namespace v8
