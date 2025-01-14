// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/low-level-heap-snapshot.h"

#include <chrono>
#include <fstream>

#include "src/base/logging.h"
#include "src/codegen/reloc-info-inl.h"
#include "src/heap/combined-heap.h"
#include "src/heap/heap-inl.h"
#include "src/heap/heap-visitor-inl.h"
#include "src/objects/map.h"
#include "src/heap/cache_model.h"
#include "src/heap/memory_access_reasons.h"
#include "src/logging/log.h"

#include "src/heap/marking-inl.h"

namespace v8::internal {

class FileOutputStream {
 public:
  explicit FileOutputStream(std::string filename) : out_(filename.c_str()) {}

  void EmitBuffer(const char* buffer, size_t len) {
    for (size_t i = 0; i < len; i++) {
      if (i > 0) {
        out_ << "," << std::endl;
      }
      out_ << std::hex << buffer[i];
    }
  }

  void EmitAddress(Address address) {
    out_ << "0x" << std::hex << address << std::dec;
  }

  template <typename T>
  std::ofstream& operator<<(T&& t) {
    out_ << t;
    return out_;
  }

  std::ofstream& stream() { return out_; }

 private:
  std::ofstream out_;
};
#include "src/objects/heap-object.h"

class PointerVisitor : public HeapVisitor<PointerVisitor> {
private:

  template <typename TSlot>
  V8_INLINE void MarkPointersImpl(TSlot start, TSlot end) {
    // Treat weak references as strong.
    for (TSlot p = start; p < end; ++p) {
      typename TSlot::TObject object = p.load(cage_base());
      cache_access(p.address(), heap_dump::MemoryAccessReason::kFetchObject);
      if (object.ptr() == kTaggedNullAddress) continue;
      if (IsHeapObject(object)) {
        Tagged<HeapObject> heap_object = UncheckedCast<HeapObject>(object);
        MarkHeapObject(heap_object);
      }
    }
  }

 public:
  explicit PointerVisitor(Isolate* isolate, FileOutputStream& out, EightWaySetAssociativeCache* cache_model)
      : HeapVisitor(isolate), out_(out), cache_model_(cache_model){}

  V8_INLINE static constexpr bool EnableConcurrentVisitation() { return false; }

  void cache_access(uint64_t addr, heap_dump::MemoryAccessReason reason) {
    cache_model_->Access(addr, true, reason);
  }

  void MarkHeapObject(Tagged<HeapObject> heap_object) {
    MemoryChunkMetadata* metadata = MemoryChunkMetadata::FromHeapObject(heap_object);
    cache_access((Address)metadata,  heap_dump::MemoryAccessReason::kFetchMetaData);

    MarkingBitmap* bitmap = reinterpret_cast<MarkingBitmap*>(metadata->MetadataAddress() + MutablePageMetadata::MarkingBitmapOffset());
    auto MarkingAddr = bitmap->cells() + MarkingBitmap::IndexToCell(MarkingBitmap::AddressToIndex(heap_object.address()));
    cache_access((Address)MarkingAddr,  heap_dump::MemoryAccessReason::kFetchBitmap);
  }

  void VisitPointers(Tagged<HeapObject> host, ObjectSlot start,
                     ObjectSlot end) override {
    MarkPointersImpl(start, end);
  }

  void VisitPointers(Tagged<HeapObject> host, MaybeObjectSlot start,
                     MaybeObjectSlot end) final {
    MarkPointersImpl(start, end);
  }

  void VisitInstructionStreamPointer(Tagged<Code> host,
                                     InstructionStreamSlot slot) override {
    Tagged<Object> maybe_code = slot.load(code_cage_base());
    cache_access(slot.address(), heap_dump::MemoryAccessReason::kFetchObject);
    Tagged<HeapObject> heap_object;
    if (maybe_code.GetHeapObject(&heap_object)) {
      MarkHeapObject(heap_object);
    }
  }

  void VisitCodeTarget(Tagged<InstructionStream> host,
                       RelocInfo* rinfo) override {
    Tagged<InstructionStream> target =
        InstructionStream::FromTargetAddress(rinfo->target_address());

    cache_access(rinfo->pc(), heap_dump::MemoryAccessReason::kFetchRelocInfo);
    MarkHeapObject(target);
  }

  void VisitEmbeddedPointer(Tagged<InstructionStream> host,
                            RelocInfo* rinfo) override {
    DCHECK(RelocInfo::IsEmbeddedObjectMode(rinfo->rmode()));
    cache_access(rinfo->pc(), heap_dump::MemoryAccessReason::kFetchRelocInfo);
    MarkHeapObject(rinfo->target_object(cage_base()));
  }

  void VisitProtectedPointer(Tagged<TrustedObject> host,
                             ProtectedPointerSlot slot) override {
    cache_access(slot.address(), heap_dump::MemoryAccessReason::kFetchObject);
    Tagged<Object> object = slot.load();
    Tagged<HeapObject> heap_object;
    if (object.GetHeapObject(&heap_object)) {
      MarkHeapObject(heap_object);
    }
  }

  void VisitProtectedPointer(Tagged<TrustedObject> host,
                             ProtectedMaybeObjectSlot slot) override {
    cache_access(slot.address(), heap_dump::MemoryAccessReason::kFetchObject);
    Tagged<MaybeObject> object = slot.load();
    Tagged<HeapObject> heap_object;
    if (object.GetHeapObject(&heap_object)) {
      MarkHeapObject(heap_object);
    }
  }

  void VisitExternalPointer(Tagged<HeapObject> host,
                            ExternalPointerSlot slot) override {

    cache_access(slot.address(), heap_dump::MemoryAccessReason::kFetchObject);
    cache_access(slot.tag(), heap_dump::MemoryAccessReason::kFetchExtPointTag);
  }

  void VisitMapPointer(Tagged<HeapObject> host) override {
    VisitPointer(host, host->map_slot());
  }

 private:
  [[maybe_unused]] FileOutputStream& out_;
  EightWaySetAssociativeCache* cache_model_;
};

void GenerateLowLevelHeapSnapshot(Heap* heap,
                                  const SafepointScope& safepoint_scope, bool visit_all_types, int cache_size) {
  Isolate* isolate = heap->isolate();
  ReadOnlyRoots roots(isolate);
  PtrComprCageBase cage_base(isolate);

  EightWaySetAssociativeCache* cache_model = new EightWaySetAssociativeCache(heap, 64, cache_size * 1024);

  const auto now = std::chrono::system_clock::now();
  const std::time_t time = std::chrono::system_clock::to_time_t(now);

  std::stringstream filename;
  filename << "v8-" << isolate << "-"
           << std::put_time(std::localtime(&time), "%Y-%m-%d-%H:%M:%S") << "-"
           << heap->gc_count() << ".heapdump";
  FileOutputStream out(filename.str());

  CombinedHeapObjectIterator iterator(heap, safepoint_scope);
  PointerVisitor visitor(isolate, out, cache_model);

  uint64_t jsobj_cnt = 0;
  uint64_t seqonebyte_cnt = 0;
  uint64_t fixedarray_cnt = 0;
  uint64_t dataobj_cnt = 0;
  for (Tagged<HeapObject> obj = iterator.Next(); !obj.is_null(); obj = iterator.Next()) {
    Tagged<Map> map = obj->map(cage_base);
    //int object_size = obj->SizeFromMap(map);
    VisitorId visitor_id = map->visitor_id();
    visitor.cache_access(obj.address() + HeapObject::kMapOffset, heap_dump::MemoryAccessReason::kFetchMap);
    // First field contains visitor Id, and instance size
    visitor.cache_access(map.address() + Map::kVisitorIdOffset, heap_dump::MemoryAccessReason::kFetchVisitorID); //First field

    visitor.cache_access(map.address() + Map::kBitFieldOffset, heap_dump::MemoryAccessReason::kFetchHasPrototypeSlotBit);
    switch (visitor_id) {
       case 49: //JSObjectFast
         visitor.cache_access(map.address() + Map::kUsedOrUnusedInstanceSizeInWordsOffset, heap_dump::MemoryAccessReason::kFetchUsedInstanceSize);
         visitor.cache_access(map.address() + Map::kInstanceSizeInWordsOffset, heap_dump::MemoryAccessReason::kFetchInstanceSize);
         visitor.Visit(obj);
         jsobj_cnt++;
       break;
       case 5: //SeqOneByteString
          visitor.cache_access(obj.ptr() + 4, heap_dump::MemoryAccessReason::kFetchStringSize);
          visitor.Visit(obj);
          seqonebyte_cnt++;
       break;
       case 96: //FixedArray handled by VisitWithBodyDescriptor()
         visitor.cache_access(obj.ptr(), heap_dump::MemoryAccessReason::kFetchFixedArraySize);
         visitor.Visit(obj);
         fixedarray_cnt++;
       break;
       case 2: //DataObject handled by VisitDataObject() --> FeedbackMetadata
         visitor.cache_access(map.address() + Map::kInstanceSizeInWordsOffset, heap_dump::MemoryAccessReason::kFetchInstanceSize);
         visitor.Visit(obj);
         dataobj_cnt++;
       break;
       default:
         if (visit_all_types)
           visitor.Visit(obj);
       break;
    }
  }

  if (visit_all_types)
    LOG(isolate, LogEmitBuffer("All types", 0, 0));
  else
    LOG(isolate, LogEmitBuffer("Partial types", 0, 0));

  LOG(isolate, LogEmitBuffer("Cache Size", cache_size, 0));
  LOG(isolate, LogEmitBuffer("JSObjectFast", jsobj_cnt, 0));
  LOG(isolate, LogEmitBuffer("SeqOneByteString", seqonebyte_cnt, 0));
  LOG(isolate, LogEmitBuffer("FixedArray", fixedarray_cnt, 0));
  LOG(isolate, LogEmitBuffer("FeedbackMetadata", dataobj_cnt, 0));
  cache_model->DumpCacheHitRate();
}

}  // namespace v8::internal

