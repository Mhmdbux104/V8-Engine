// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/low-level-heap-snapshot.h"

#include <chrono>
#include <fstream>

#include "src/base/logging.h"
#include "src/codegen/reloc-info-inl.h"

#include "src/heap/cache_model.h"
#include "src/heap/combined-heap.h"
#include "src/heap/heap-inl.h"
#include "src/heap/heap-visitor-inl.h"
#include "src/heap/marking-inl.h"
#include "src/heap/memory_access_reasons.h"
#include "src/heap/memory-chunk-inl.h"
#include "src/heap/visit-object.h"

#include "src/logging/log.h"

#include "src/objects/objects.h"
#include "src/objects/map.h"
#include "src/objects/visitors.h"



namespace v8::internal {
class HeapObjectsFilter {
 public:
  virtual ~HeapObjectsFilter() = default;
  virtual bool SkipObject(Tagged<HeapObject> object) = 0;
};

class SimulateUnreachableObjectsFilter : public HeapObjectsFilter {
 public:
  explicit SimulateUnreachableObjectsFilter(Heap* heap, EightWaySetAssociativeCache* cache_model, bool support_all_types) : heap_(heap), cache_model_(cache_model), support_all_types_(support_all_types) {
    MarkReachableObjects();
  }

  ~SimulateUnreachableObjectsFilter() override = default;

  bool SkipObject(Tagged<HeapObject> object) override {
    // Space object iterators should skip free space or filler objects.
    DCHECK(!IsFreeSpaceOrFiller(object));
    // If the bucket corresponding to the object's chunk does not exist, or the
    // object is not found in the bucket, return true.
    MemoryChunkMetadata* chunk = MemoryChunkMetadata::FromHeapObject(object);
    if (reachable_.count(chunk) == 0) return true;
    return reachable_[chunk]->count(object) == 0;
  }

 private:
  using BucketType = std::unordered_set<Tagged<HeapObject>, Object::Hasher>;

  bool MarkAsReachable(Tagged<HeapObject> object) {
    // If the bucket corresponding to the object's chunk does not exist, then
    // create an empty bucket.
    MemoryChunkMetadata* chunk = MemoryChunkMetadata::FromHeapObject(object);
    if (reachable_.count(chunk) == 0) {
      reachable_[chunk] = std::make_unique<BucketType>();
    }
    // Insert the object if not present; return whether it was indeed inserted.
    if (reachable_[chunk]->count(object)) return false;
    reachable_[chunk]->insert(object);
    return true;
  }

  class MarkingVisitor : public ObjectVisitorWithCageBases, public RootVisitor {
   public:
    explicit MarkingVisitor(SimulateUnreachableObjectsFilter* filter, EightWaySetAssociativeCache* cache_model, bool support_all_types)
        : ObjectVisitorWithCageBases(filter->heap_), filter_(filter), cache_model_(cache_model), support_all_types_(support_all_types) {}

    void cache_access(uint64_t addr, heap_dump::MemoryAccessReason reason) {
      if (!in_bailout) {
        cache_model_->Access(addr, true, reason);
      }
    }
    void VisitMapPointer(Tagged<HeapObject> object) override {
      MarkHeapObject(UncheckedCast<Map>(object->map(cage_base())));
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
                         RelocInfo* rinfo) final {
      Tagged<InstructionStream> target =
          InstructionStream::FromTargetAddress(rinfo->target_address());
      cache_access(rinfo->pc(), heap_dump::MemoryAccessReason::kFetchRelocInfo);
      MarkHeapObject(target);
    }
    void VisitEmbeddedPointer(Tagged<InstructionStream> host,
                              RelocInfo* rinfo) final {
      cache_access(rinfo->pc(), heap_dump::MemoryAccessReason::kFetchRelocInfo);
      MarkHeapObject(rinfo->target_object(cage_base()));
    }

    void VisitRootPointers(Root root, const char* description,
                           FullObjectSlot start, FullObjectSlot end) override {
      MarkPointersImpl(start, end);
    }
    void VisitRootPointers(Root root, const char* description,
                           OffHeapObjectSlot start,
                           OffHeapObjectSlot end) override {
      MarkPointersImpl(start, end);
    }


    void Visit(Tagged<HeapObject> obj) {

      Tagged<Map> map = obj->map(cage_base());
      VisitorId visitor_id = map->visitor_id();

      cache_access(obj.address() + HeapObject::kMapOffset, heap_dump::MemoryAccessReason::kFetchMap);
      // First field contains visitor Id, and instance size
      cache_access(map.address() + Map::kVisitorIdOffset, heap_dump::MemoryAccessReason::kFetchVisitorID); //First field

      cache_access(map.address() + Map::kBitFieldOffset, heap_dump::MemoryAccessReason::kFetchHasPrototypeSlotBit);

      switch (visitor_id) {
        case 49: //JSObjectFast
          cache_access(map.address() + Map::kUsedOrUnusedInstanceSizeInWordsOffset, heap_dump::MemoryAccessReason::kFetchUsedInstanceSize);
          cache_access(map.address() + Map::kInstanceSizeInWordsOffset, heap_dump::MemoryAccessReason::kFetchInstanceSize);

          jsobj_cnt++;
        break;
        case 5: //SeqOneByteString
          cache_access(obj.ptr() + 4, heap_dump::MemoryAccessReason::kFetchStringSize);

          seqonebyte_cnt++;
        break;
        case 96: //FixedArray handled by VisitWithBodyDescriptor()
          cache_access(obj.ptr(), heap_dump::MemoryAccessReason::kFetchFixedArraySize);

          fixedarray_cnt++;
        break;
        case 2: //DataObject handled by VisitDataObject() --> FeedbackMetadata
          cache_access(map.address() + Map::kInstanceSizeInWordsOffset, heap_dump::MemoryAccessReason::kFetchInstanceSize);

          dataobj_cnt++;
        break;
        default:
        break;
      }
      VisitObject(filter_->heap_->isolate(), obj, this);
    }
    void TransitiveClosure() {
      while (!marking_stack_.empty() || !bailout_stack_.empty()) {
        while (!marking_stack_.empty()){
          in_bailout = false;
          handleable_cnt++;

          Tagged<HeapObject> obj = marking_stack_.back();
          marking_stack_.pop_back();
          Visit(obj);
        }
        while (!bailout_stack_.empty()) {
          in_bailout = true;
          bailout_cnt++;

          Tagged<HeapObject> obj = bailout_stack_.back();
          bailout_stack_.pop_back();
          Visit(obj);
        }
        LOG(filter_->heap_->isolate(), LogEmitBuffer("Handleable Objects", handleable_cnt, 0));
        LOG(filter_->heap_->isolate(), LogEmitBuffer("Bailout Objects", bailout_cnt, 0));

        bailout_cnt = 0;
        handleable_cnt = 0;
      }

      LOG(filter_->heap_->isolate(), LogEmitBuffer("JSObjectFast", jsobj_cnt, 0));
      LOG(filter_->heap_->isolate(), LogEmitBuffer("SeqOneByteString", seqonebyte_cnt, 0));
      LOG(filter_->heap_->isolate(), LogEmitBuffer("FixedArray", fixedarray_cnt, 0));
      LOG(filter_->heap_->isolate(), LogEmitBuffer("FeedbackMetadata", dataobj_cnt, 0));
    }

  bool is_bailout_obj(Tagged<HeapObject> obj) {
    if (support_all_types_) return false;

    Tagged<Map> map = obj->map(cage_base());
    VisitorId visitor_id = map->visitor_id();

    return !(std::find(non_bailout_objs.begin(), non_bailout_objs.end(), visitor_id) != non_bailout_objs.end());
  }

  private:
    template <typename TSlot>
    V8_INLINE void MarkPointersImpl(TSlot start, TSlot end) {
      // Treat weak references as strong.
      for (TSlot p = start; p < end; ++p) {
        typename TSlot::TObject object = p.load(cage_base());
        cache_access(p.address(), heap_dump::MemoryAccessReason::kFetchObject);
#ifdef V8_ENABLE_DIRECT_HANDLE
        if (object.ptr() == kTaggedNullAddress) continue;
#endif
        Tagged<HeapObject> heap_object;
        if (object.GetHeapObject(&heap_object)) {
          MarkHeapObject(heap_object);
        }
      }
    }

    V8_INLINE void MarkHeapObject(Tagged<HeapObject> heap_object) {
      if (filter_->MarkAsReachable(heap_object)) {
        MemoryChunkMetadata** metadata_pointer_table = MemoryChunk::FromHeapObject(heap_object)->MetadataTableAddress();
        uint32_t metadata_index_ = MemoryChunk::MetadataTableIndex(MemoryChunk::FromHeapObject(heap_object)->address());
        cache_access((Address)(metadata_pointer_table + metadata_index_),  heap_dump::MemoryAccessReason::kFetchMetaDataPointerTable);

        MemoryChunkMetadata* metadata = metadata_pointer_table[metadata_index_ & MemoryChunkConstants::kMetadataPointerTableSizeMask];
        MarkingBitmap* bitmap = reinterpret_cast<MarkingBitmap*>(metadata->MetadataAddress() + MutablePageMetadata::MarkingBitmapOffset());
        auto MarkingAddr = bitmap->cells() + MarkingBitmap::IndexToCell(MarkingBitmap::AddressToIndex(heap_object.address()));
        cache_access((Address)MarkingAddr,  heap_dump::MemoryAccessReason::kFetchBitmap);

        if (is_bailout_obj(heap_object)) {
          bailout_stack_.push_back(heap_object);
        } else {
          marking_stack_.push_back(heap_object);
        }
      }
    }

    SimulateUnreachableObjectsFilter* filter_;
    EightWaySetAssociativeCache* cache_model_;
    bool support_all_types_;
    std::vector<Tagged<HeapObject>> marking_stack_;
    std::vector<Tagged<HeapObject>> bailout_stack_;

    std::list<int> non_bailout_objs = {2, 5, 49, 96};
    bool in_bailout = false;
    uint64_t bailout_cnt = 0;
    uint64_t handleable_cnt = 0;

    uint64_t jsobj_cnt = 0;
    uint64_t seqonebyte_cnt = 0;
    uint64_t fixedarray_cnt = 0;
    uint64_t dataobj_cnt = 0;
  };

  friend class MarkingVisitor;

  void MarkReachableObjects() {
    MarkingVisitor visitor(this, cache_model_, support_all_types_);

    heap_->IterateRoots(&visitor,base::EnumSet<SkipRoot>{
                              SkipRoot::kWeak, SkipRoot::kTracedHandles,
                              SkipRoot::kConservativeStack,
                              SkipRoot::kReadOnlyBuiltins});
    visitor.TransitiveClosure();
  }

  Heap* heap_;
  EightWaySetAssociativeCache* cache_model_;
  bool support_all_types_;

  DISALLOW_GARBAGE_COLLECTION(no_gc_)
  std::unordered_map<MemoryChunkMetadata*, std::unique_ptr<BucketType>,
                     base::hash<MemoryChunkMetadata*>>
      reachable_;
};


void GenerateLowLevelHeapSnapshot(Heap* heap,
                                  const SafepointScope& safepoint_scope,
                                  bool support_all_types,
                                  int cache_size) {
  if (support_all_types)
    LOG(heap->isolate(), LogEmitBuffer("All types", 0, 0));
  else
    LOG(heap->isolate(), LogEmitBuffer("Partial types", 0, 0));

  LOG(heap->isolate(), LogEmitBuffer("Cache Size", cache_size, 0));

  EightWaySetAssociativeCache* cache_model = new EightWaySetAssociativeCache(heap, 64, cache_size * 1024);
  SimulateUnreachableObjectsFilter filter(heap, cache_model, support_all_types);
  cache_model->DumpCacheHitRate();
}

}  // namespace v8::internal

