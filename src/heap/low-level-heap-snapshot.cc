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
#include "src/heap/objects-visiting-inl.h"
#include "src/objects/map.h"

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

class PointerVisitor : public HeapVisitor<int, PointerVisitor> {
 public:
  explicit PointerVisitor(Isolate* isolate, FileOutputStream& out)
      : HeapVisitor(isolate), out_(out) {}

  V8_INLINE static constexpr bool EnableConcurrentVisitation() { return false; }

  void VisitPointers(Tagged<HeapObject> host, ObjectSlot start,
                     ObjectSlot end) override {
    VisitPointers(host, MaybeObjectSlot(start), MaybeObjectSlot(end));
  }

  void VisitPointers(Tagged<HeapObject> host, MaybeObjectSlot start,
                     MaybeObjectSlot end) final {
    for (MaybeObjectSlot slot = start; slot < end; ++slot) {
      out_ << "t " << (slot.address() - host.address()) << " ";
      Tagged<MaybeObject> object = slot.load(cage_base());
      out_.EmitAddress(object.ptr());
      out_.stream() << std::endl;
    }
  }

  void VisitInstructionStreamPointer(Tagged<Code> host,
                                     InstructionStreamSlot slot) override {
    out_ << "i " << (slot.address() - host.address()) << " ";
    Tagged<Object> istream = slot.load(code_cage_base());
    out_.EmitAddress(istream.ptr());
  }

  void VisitCodeTarget(Tagged<InstructionStream> host,
                       RelocInfo* rinfo) override {
    Tagged<InstructionStream> target =
        InstructionStream::FromTargetAddress(rinfo->target_address());
    out_ << "tar " << (rinfo->pc() - host.address()) << " ";
    out_.EmitAddress(target->address());
    out_.stream() << std::endl;
  }

  void VisitEmbeddedPointer(Tagged<InstructionStream> host,
                            RelocInfo* rinfo) override {
    DCHECK(RelocInfo::IsEmbeddedObjectMode(rinfo->rmode()));
    Tagged<HeapObject> object = rinfo->target_object(cage_base());
    out_ << "emb " << (rinfo->pc() - host.address()) << " ";
    out_.EmitAddress(object->address());
    out_.stream() << std::endl;
  }

  void VisitProtectedPointer(Tagged<TrustedObject> host,
                             ProtectedPointerSlot slot) override {
    out_ << "p " << (slot.address() - host.address()) << " ";
    Tagged<Object> object = slot.load();
    out_.EmitAddress(object.ptr());
    out_.stream() << std::endl;
  }

  void VisitExternalPointer(Tagged<HeapObject> host,
                            ExternalPointerSlot slot) override {
    out_ << "ext " << (slot.address() - host.address()) << " " << slot.tag()
         << std::endl;
  }

  void VisitMapPointer(Tagged<HeapObject> host) override {
    VisitPointer(host, host->map_slot());
  }

 private:
  FileOutputStream& out_;
};

void GenerateLowLevelHeapSnapshot(Heap* heap,
                                  const SafepointScope& safepoint_scope) {
  Isolate* isolate = heap->isolate();
  ReadOnlyRoots roots(isolate);
  PtrComprCageBase cage_base(isolate);

  const auto now = std::chrono::system_clock::now();
  const std::time_t time = std::chrono::system_clock::to_time_t(now);

  std::stringstream filename;
  filename << "v8-" << isolate << "-"
           << std::put_time(std::localtime(&time), "%Y-%m-%d-%H:%M:%S") << "-"
           << heap->gc_count() << ".heapdump";
  FileOutputStream out(filename.str());

  CombinedHeapObjectIterator iterator(heap, safepoint_scope);
  PointerVisitor visitor(isolate, out);

  for (Tagged<HeapObject> obj = iterator.Next(); !obj.is_null();
       obj = iterator.Next()) {
    Tagged<Map> map = obj->map(cage_base);
    int object_size = obj->SizeFromMap(map);
    // Object start:
    // o <address> <size> <visitor-id:int> <visitor-id:string>
    // <instance-type:int> <instance-type:string>\n
    out << "o ";
    out.EmitAddress(obj.address());
    VisitorId visitor_id = map->visitor_id();
    out << " " << object_size << " " << visitor_id << " "
        << ToString(visitor_id) << " " << static_cast<int>(map->instance_type())
        << " " << map->instance_type() << std::endl;
    // Slots in the object will be emitted like this:
    // <kind> <offset> <target>\n
    //    kind: t/i/tar/emb/p/ext
    visitor.Visit(obj);
  }
}

}  // namespace v8::internal
