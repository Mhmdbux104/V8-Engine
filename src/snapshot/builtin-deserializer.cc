// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/snapshot/builtin-deserializer.h"

#include "src/objects-inl.h"
#include "src/snapshot/snapshot.h"

namespace v8 {
namespace internal {

// Tracks the builtin currently being deserialized (required for allocation).
class DeserializingBuiltinScope {
 public:
  explicit DeserializingBuiltinScope(BuiltinDeserializer* builtin_deserializer,
                                     int builtin_id)
      : builtin_deserializer_(builtin_deserializer) {
    DCHECK_EQ(BuiltinDeserializer::kNoBuiltinId,
              builtin_deserializer->current_builtin_id_);
    builtin_deserializer->current_builtin_id_ = builtin_id;
  }

  ~DeserializingBuiltinScope() {
    builtin_deserializer_->current_builtin_id_ =
        BuiltinDeserializer::kNoBuiltinId;
  }

 private:
  BuiltinDeserializer* builtin_deserializer_;

  DISALLOW_COPY_AND_ASSIGN(DeserializingBuiltinScope)
};

BuiltinDeserializer::BuiltinDeserializer(const BuiltinSnapshotData* data)
    : Deserializer(data, false) {
  // We may have to relax this at some point to pack reloc infos and handler
  // tables into the builtin blob (instead of the partial snapshot cache).
  DCHECK(ReservesOnlyCodeSpace());

  builtin_offsets_ = data->BuiltinOffsets();
  DCHECK_EQ(Builtins::builtin_count, builtin_offsets_.length());
  DCHECK(std::is_sorted(builtin_offsets_.begin(), builtin_offsets_.end()));

  builtin_sizes_ = ExtractBuiltinSizes();
  DCHECK_EQ(Builtins::builtin_count, builtin_sizes_.size());
}

void BuiltinDeserializer::DeserializeEagerBuiltins() {
  DCHECK(!AllowHeapAllocation::IsAllowed());
  DCHECK_EQ(0, source()->position());

  // TODO(jgruber): Replace lazy builtins with DeserializeLazy.

  Builtins* builtins = isolate()->builtins();
  for (int i = 0; i < Builtins::builtin_count; i++) {
    builtins->set_builtin(i, DeserializeBuiltin(i));
  }

#ifdef DEBUG
  for (int i = 0; i < Builtins::builtin_count; i++) {
    Object* o = builtins->builtin(static_cast<Builtins::Name>(i));
    DCHECK(o->IsCode() && Code::cast(o)->is_builtin());
  }
#endif
}

Code* BuiltinDeserializer::DeserializeBuiltin(int builtin_id) {
  DCHECK(!AllowHeapAllocation::IsAllowed());
  DCHECK(Builtins::IsBuiltinId(builtin_id));

  DeserializingBuiltinScope scope(this, builtin_id);

  const int initial_position = source()->position();
  const uint32_t offset = builtin_offsets_[builtin_id];
  source()->set_position(offset);

  Object* o = ReadDataSingle();
  DCHECK(o->IsCode() && Code::cast(o)->is_builtin());

  // Rewind.
  source()->set_position(initial_position);

  return Code::cast(o);
}

uint32_t BuiltinDeserializer::ExtractBuiltinSize(int builtin_id) {
  DCHECK(Builtins::IsBuiltinId(builtin_id));

  const int initial_position = source()->position();
  const uint32_t offset = builtin_offsets_[builtin_id];
  source()->set_position(offset);

  // Grab the size of the code object.
  byte data = source()->Get();

  // The first bytecode can either be kNewObject, or kNextChunk if the current
  // chunk has been exhausted. Since we do allocations differently here, we
  // don't care about kNextChunk and can simply skip over it.
  if (data == kNextChunk) {
    source()->Get();  // Skip over kNextChunk's {space} parameter.
    data = source()->Get();
  }

  DCHECK_EQ(kNewObject | kPlain | kStartOfObject | CODE_SPACE, data);
  const uint32_t result = source()->GetInt() << kObjectAlignmentBits;

  // Rewind.
  source()->set_position(initial_position);

  return result;
}

std::vector<uint32_t> BuiltinDeserializer::ExtractBuiltinSizes() {
  std::vector<uint32_t> result;
  result.reserve(Builtins::builtin_count);
  for (int i = 0; i < Builtins::builtin_count; i++) {
    result.push_back(ExtractBuiltinSize(i));
  }
  return result;
}

Heap::Reservation BuiltinDeserializer::CreateReservationsForEagerBuiltins() {
  DCHECK(ReservesOnlyCodeSpace());

  Heap::Reservation result;
  uint32_t bytes_on_current_page = 0;
  const uint32_t max_chunk_size =
      static_cast<uint32_t>(MemoryAllocator::PageAreaSize(CODE_SPACE));

  for (int i = 0; i < Builtins::builtin_count; i++) {
    // TODO(jgruber): Skip lazy builtins.

    const uint32_t builtin_size = builtin_sizes_[i];
    if (bytes_on_current_page + builtin_size > max_chunk_size) {
      result.push_back({bytes_on_current_page, nullptr, nullptr});
      bytes_on_current_page = 0;
    }
    bytes_on_current_page += builtin_size;
  }

  if (bytes_on_current_page != 0) {
    result.push_back({bytes_on_current_page, nullptr, nullptr});
  }

  return result;
}

void BuiltinDeserializer::InitializeBuiltinsTable(
    const Heap::Reservation& reservation) {
  DCHECK(!AllowHeapAllocation::IsAllowed());

  // Other builtins can be replaced by DeserializeLazy so it may not be lazy.
  DCHECK(!Builtins::IsLazy(Builtins::kDeserializeLazy));

  Builtins* builtins = isolate()->builtins();

  int current_chunk_index = 0;
  Address top = reservation[current_chunk_index].start;
  Address limit = reservation[current_chunk_index].end;
  DCHECK_EQ(reservation[current_chunk_index].size, limit - top);

  for (int i = 0; i < Builtins::builtin_count; i++) {
    // TODO(jgruber): Replace lazy builtins with DeserializeLazy.

    const uint32_t builtin_size = builtin_sizes_[i];
    if (top + builtin_size > limit) {
      DCHECK_EQ(limit, top);  // Should fit exactly due to how we allocate.
      current_chunk_index++;
      top = reservation[current_chunk_index].start;
      limit = reservation[current_chunk_index].end;
      DCHECK_EQ(reservation[current_chunk_index].size, limit - top);
    }

    DCHECK_LE(top + builtin_size, limit);

    HeapObject* obj = HeapObject::FromAddress(top);
    builtins->set_builtin(i, obj);
    top += builtin_size;
  }

  DCHECK_EQ(limit, top);
  DCHECK_EQ(reservation.size(), current_chunk_index + 1);
}

Address BuiltinDeserializer::Allocate(int space_index, int size) {
  DCHECK_EQ(CODE_SPACE, space_index);
  DCHECK_EQ(ExtractBuiltinSize(current_builtin_id_), size);
  Object* obj = isolate()->builtins()->builtin(
      static_cast<Builtins::Name>(current_builtin_id_));
  DCHECK(Internals::HasHeapObjectTag(obj));
  Address address = HeapObject::cast(obj)->address();
  SkipList::Update(address, size);
  return address;
}

}  // namespace internal
}  // namespace v8
