// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_ACCESS_H_
#define V8_COMPILER_TURBOSHAFT_ACCESS_H_

#include "src/common/globals.h"
#include "src/compiler/access-builder.h"
#include "src/compiler/turboshaft/index.h"
#include "src/compiler/turboshaft/representations.h"
#include "src/compiler/write-barrier-kind.h"
#include "src/objects/map.h"

namespace v8::internal::compiler::turboshaft {

struct FieldInfo : public ZoneObject {};

//   template <typename Object, typename Field>
//   V<Field> LoadFieldT(V<Object> heap_object,
//                       const TSFieldAccess<Object, Field>& field) {
//     MemoryRepresentation memory_rep = field.memory_rep;
// #ifdef V8_ENABLE_SANDBOX
//     if (field.is_sandboxed_external) {
//       // Fields for sandboxed external pointer contain a 32-bit handle, not a
//       // 64-bit raw pointer.
//       memory_rep = MemoryRepresentation::Uint32();
//     }
// #endif  // V8_ENABLE_SANDBOX
//     V<Field> value =
//         Load(heap_object, LoadOp::Kind::Aligned(BaseTaggedness::kTaggedBase),
//              memory_rep, field.offset);
// #ifdef V8_ENABLE_SANDBOX
//     if (field.is_sandboxed_external) {
//       value = DecodeExternalPointer(value, field.external_pointer_tag);
//     }
//     if (field.is_bounded_size_access) {
//       DCHECK(!field.is_sandboxed_external);
//       value = ShiftRightLogical(value, kBoundedSizeShift,
//                                 WordRepresentation::PointerSized());
//     }
// #endif  // V8_ENABLE_SANDBOX
//     return value;
//   }
//
//   TSAccessBuilder access_;

//    return LoadFieldT(V<HeapObject>::Cast(object), access_.HeapObject_Map());
//    return LoadFieldT(map, access_.Map_InstanceType());

template <typename ObjectT, typename FieldT>
struct TSFieldAccess {
  using object_type = V<ObjectT>;
  using field_type = V<FieldT>;
  MemoryRepresentation memory_rep;
  int32_t offset;
  WriteBarrierKind write_barrier;
  bool is_sandboxed_external = false;
  bool is_bounded_size_access = false;
  ExternalPointerTag external_pointer_tag = kExternalPointerNullTag;
};

class TSAccessBuilder {
 public:
  TSFieldAccess<HeapObject, Map> HeapObject_Map(
      WriteBarrierKind write_barrier = kMapWriteBarrier) const {
    auto access = TSFieldAccess<HeapObject, Map>{
        MemoryRepresentation::TaggedPointer(),
        HeapObject::kMapOffset,
        write_barrier,
    };
    DCHECK(Verify(access, AccessBuilder::ForMap(write_barrier)));
    return access;
  }

  TSFieldAccess<Map, Word32> Map_InstanceType() const {
    auto access = TSFieldAccess<Map, Word32>{
        MemoryRepresentation::Uint16(),
        Map::kInstanceTypeOffset,
        kNoWriteBarrier,
    };
    DCHECK(Verify(access, AccessBuilder::ForMapInstanceType()));
    return access;
  }

 private:
  template <typename Object, typename Field>
  bool Verify(const TSFieldAccess<Object, Field>& access,
              const FieldAccess& tf_access) const {
    return tf_access.base_is_tagged == true &&
           tf_access.offset == access.offset &&
           MemoryRepresentation::FromMachineType(tf_access.machine_type) ==
               access.memory_rep &&
           tf_access.write_barrier_kind == access.write_barrier &&
           tf_access.external_pointer_tag == access.external_pointer_tag &&
           tf_access.is_bounded_size_access == access.is_bounded_size_access &&
           tf_access.type.Is(compiler::Type::ExternalPointer()) ==
               access.is_sandboxed_external;
  }
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_ACCESS_H_
