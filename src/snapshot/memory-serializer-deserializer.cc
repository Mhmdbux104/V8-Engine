// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/snapshot/memory-serializer-deserializer.h"

#include "src/common/globals.h"
#include "src/common/ptr-compr-inl.h"
#include "src/heap/factory-inl.h"

namespace v8 {
namespace internal {

void MemorySerializer::Serialize(
    BaseSpace* space, SnapshotByteSink& sink, Isolate* isolate,
    std::initializer_list<MemoryRegion> unmapped_regions) {
  // Memory dump serializer format, for pages of type T
  // --------------------------------------------------------------------
  // page_content_[1..n]     - content of each page
  // kSynchronize            - end mark
  // --------------------------------------------------------------------
  //   page_content:
  //   ------------------------------------------------------------------
  //   kTPage                  - page begin mark
  //   segment_content_[1..n]  - content of each segment
  //   kFinalizeTPage          - page end mark
  //   ------------------------------------------------------------------
  //     segment_content:
  //     ----------------------------------------------------------------
  //     kTSegment               - segment mark
  //     offset                  - start of segment rel. to area_start
  //     size                    - size of segment in bytes
  //     bytes_[1..size]         - content
  //     ----------------------------------------------------------------

  DCHECK_EQ(sink.Position(), 0);

  // TODO(v8:13840, olivf): Support other memory spaces
  CHECK(space == isolate->read_only_heap()->read_only_space());
  auto& pages = static_cast<ReadOnlySpace*>(space)->pages();
  Bytecode page_mark = Bytecode::kReadOnlyPage;
  Bytecode segment_mark = Bytecode::kReadOnlySegment;
  Bytecode page_end_mark = Bytecode::kFinalizeReadOnlyPage;

  auto writeSegment = [&sink, segment_mark](BasicMemoryChunk* p, Address pos,
                                            size_t page_content_bytes) {
    sink.Put(segment_mark, "segment begin");
    sink.PutInt(pos - p->area_start(), "segment start offset");
    sink.PutInt(page_content_bytes, "segment byte size");
#ifdef MEMORY_SANITIZER
    __msan_check_mem_is_initialized(reinterpret_cast<void*>(pos),
                                    static_cast<int>(page_content_bytes));
#endif
    sink.PutRaw(reinterpret_cast<const byte*>(pos),
                static_cast<int>(page_content_bytes), "page");
  };

  for (auto page : pages) {
    sink.Put(page_mark, "page begin");
    Tagged_t ptr =
        V8HeapCompressionScheme::CompressAny(reinterpret_cast<Address>(page));
    sink.PutInt(ptr, "page start offset");

    Address pos = page->area_start();

    // If this page contains unmapped regions split it into multiple segments.
    for (auto r = unmapped_regions.begin(); r != unmapped_regions.end(); ++r) {
      // Regions must be sorted an non-overlapping
      if (r + 1 != unmapped_regions.end()) {
        CHECK(r->first < (r + 1)->first);
        CHECK(r->first + r->second < (r + 1)->first);
      }
      if (base::IsInRange(r->first, pos, page->area_end())) {
        size_t content_bytes = r->first - pos;
        writeSegment(page, pos, content_bytes);
        pos += content_bytes + r->second;
      }
    }

    // Pages are shrunk, but memory at the end of the area is still
    // uninitialized and we do not want to include it in the snapshot.
    size_t page_content_bytes = page->HighWaterMark() - pos;
    writeSegment(page, pos, page_content_bytes);
    sink.Put(page_end_mark, "page end");
  }
  sink.Put(Bytecode::kSynchronize, "space end");
}

void MemoryDeserializer::Deserialize(SnapshotByteSource& in, Isolate* isolate) {
  auto cage = isolate->GetPtrComprCage();

  while (true) {
    switch (in.Get()) {
      case Bytecode::kReadOnlyPage: {
        Address pos = cage->base() + in.GetInt();
        isolate->read_only_heap()->read_only_space()->AllocateNextPageAt(pos);
        break;
      }
      case Bytecode::kReadOnlySegment: {
        ReadOnlySpace* ro_space = isolate->read_only_heap()->read_only_space();
        ReadOnlyPage* cur_page = ro_space->pages().back();
        Address start = cur_page->area_start() + in.GetInt();
        int size = in.GetInt();
        CHECK_LE(start + size, cur_page->area_end());
        in.CopyRaw(reinterpret_cast<void*>(start), size);
        ro_space->top_ = start + size;
        break;
      }
      case Bytecode::kFinalizeReadOnlyPage: {
        isolate->read_only_heap()
            ->read_only_space()
            ->FinalizeExternallyInitializedPage();
        break;
      }
      case Bytecode::kSynchronize:
        return;
      default:
        UNREACHABLE();
    }
  }
}

}  // namespace internal
}  // namespace v8
