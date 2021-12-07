// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_INSTRUCTION_STREAM_INL_H_
#define V8_OBJECTS_INSTRUCTION_STREAM_INL_H_

#include "src/base/memory.h"
#include "src/common/globals.h"
#include "src/heap/heap-inl.h"
#include "src/objects/instance-type-inl.h"
#include "src/objects/instruction-stream.h"
#include "src/objects/map-inl.h"
#include "src/utils/utils.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

//#include "torque-generated/src/objects/base-tq-inl.inc"

OBJECT_CONSTRUCTORS_IMPL(InstructionStream, HeapObject)
NEVER_READ_ONLY_SPACE_IMPL(InstructionStream)

CAST_ACCESSOR(InstructionStream)

INT_ACCESSORS(InstructionStream, instruction_size, kInstructionSizeOffset)
INT_ACCESSORS(InstructionStream, metadata_size, kMetadataSizeOffset)

Address InstructionStream::body_start() const {
  return field_address(kHeaderSize);
}

Address InstructionStream::body_end() const {
  return body_start() + body_size();
}

int InstructionStream::body_size() const {
  return instruction_size() + metadata_size();
}

int InstructionStream::raw_body_size() const { return body_size(); }

Address InstructionStream::entry() const { return body_start(); }

int InstructionStream::CodeSize() const { return SizeFor(body_size()); }

Address InstructionStream::instruction_start() const { return body_start(); }

Address InstructionStream::raw_instruction_start() const {
  return instruction_start();
}

Address InstructionStream::raw_instruction_end() const {
  return raw_instruction_start() + raw_instruction_size();
}

Address InstructionStream::raw_instruction_size() const {
  return instruction_size();
}

Address InstructionStream::metadata_start() const {
  return instruction_start() + instruction_size();
}

//
// [constant_pool_offset]: Offset of the constant pool.
//
int InstructionStream::constant_pool_offset() const {
  if (!FLAG_enable_embedded_constant_pool) {
    // Redirection needed since the field doesn't exist in this case.
    return code_comments_offset();
  }
  return ReadField<int>(kConstantPoolOffsetOffset);
}

void InstructionStream::set_constant_pool_offset(int value) {
  if (!FLAG_enable_embedded_constant_pool) {
    // Redirection needed since the field doesn't exist in this case.
    return;
  }
  DCHECK_LE(value, metadata_size());
  WriteField<int>(kConstantPoolOffsetOffset, value);
}

Address InstructionStream::constant_pool() const {
  if (!has_constant_pool()) return kNullAddress;
  return metadata_start() + constant_pool_offset();
}

int InstructionStream::constant_pool_size() const {
  const int size = code_comments_offset() - constant_pool_offset();
  DCHECK_IMPLIES(!FLAG_enable_embedded_constant_pool, size == 0);
  DCHECK_GE(size, 0);
  return size;
}

bool InstructionStream::has_constant_pool() const {
  return constant_pool_size() > 0;
}

//
// [code_comments_offset]: Offset of the code comment section.
//
INT_ACCESSORS(InstructionStream, code_comments_offset,
              kConstantPoolOffsetOffset)

//
// [relocation_info] accessors.
//
ByteArray InstructionStream::relocation_info() const {
  PtrComprCageBase cage_base = main_cage_base();
  return InstructionStream::relocation_info(cage_base);
}

ByteArray InstructionStream::relocation_info(PtrComprCageBase cage_base) const {
  ByteArray value =
      TaggedField<ByteArray, kRelocationInfoOffset>::load(cage_base, *this);
  // DCHECK(get_condition);
  return value;
}

void InstructionStream::set_relocation_info(ByteArray value,
                                            WriteBarrierMode mode) {
  // DCHECK(set_condition);
  TaggedField<ByteArray, kRelocationInfoOffset>::store(*this, value);
  CONDITIONAL_WRITE_BARRIER(*this, kRelocationInfoOffset, value, mode);
}

ByteArray InstructionStream::unchecked_relocation_info() const {
  PtrComprCageBase cage_base = main_cage_base();
  Object value =
      TaggedField<Object, kRelocationInfoOffset>::load(cage_base, *this);

  return ByteArray::unchecked_cast(value);
}

//
// [code] accessors.
//

Object InstructionStream::code(AcquireLoadTag tag) const {
  PtrComprCageBase cage_base = main_cage_base();
  return InstructionStream::code(cage_base, tag);
}

Object InstructionStream::code(PtrComprCageBase cage_base,
                               AcquireLoadTag) const {
  CHECK(V8_INSTRUCTION_STREAM_BOOL);
  Object value =
      TaggedField<Object, kCodeOffset>::Acquire_Load(cage_base, *this);
  return Object(value);
}

void InstructionStream::set_code(Object value, ReleaseStoreTag,
                                 WriteBarrierMode mode) {
  CHECK(V8_INSTRUCTION_STREAM_BOOL);
  TaggedField<Object, kCodeOffset>::Release_Store(*this, value);
  CONDITIONAL_WRITE_BARRIER(*this, kCodeOffset, value, mode);
}

//
// [code_data_container] accessors.
//

Object InstructionStream::code_data_container(AcquireLoadTag tag) const {
  PtrComprCageBase cage_base = main_cage_base();
  return InstructionStream::code_data_container(cage_base, tag);
}

Object InstructionStream::code_data_container(PtrComprCageBase cage_base,
                                              AcquireLoadTag) const {
  CHECK(V8_INSTRUCTION_STREAM_BOOL);
  Object value = TaggedField<Object, kCodeDataContainerOffset>::Acquire_Load(
      cage_base, *this);
  return Object(value);
}

void InstructionStream::set_code_data_container(Object value, ReleaseStoreTag,
                                                WriteBarrierMode mode) {
  CHECK(V8_INSTRUCTION_STREAM_BOOL);
  TaggedField<Object, kCodeDataContainerOffset>::Release_Store(*this, value);
  CONDITIONAL_WRITE_BARRIER(*this, kCodeDataContainerOffset, value, mode);
}

//
// Other methods.
//

PtrComprCageBase InstructionStream::main_cage_base() const {
#ifdef V8_EXTERNAL_CODE_SPACE
  Address cage_base_hi = ReadField<Tagged_t>(kMainCageBaseUpper32BitsOffset);
  return PtrComprCageBase(cage_base_hi << 32);
#else
  return GetPtrComprCageBase(*this);
#endif
}

void InstructionStream::set_main_cage_base(Address cage_base) {
#ifdef V8_EXTERNAL_CODE_SPACE
  Tagged_t cage_base_hi = static_cast<Tagged_t>(cage_base >> 32);
  WriteField<Tagged_t>(kMainCageBaseUpper32BitsOffset, cage_base_hi);
#else
  UNREACHABLE();
#endif
}

void InstructionStream::WipeOutHeader() {
  {
    Address* location =
        reinterpret_cast<Address*>(field_address(kRelocationInfoOffset));
    *location = kNullAddress;
  }
  {
    Address* location = reinterpret_cast<Address*>(field_address(kCodeOffset));
    *location = kNullAddress;
  }
  set_main_cage_base(kNullAddress);
}

void InstructionStream::clear_padding() {
  // Clear the padding between the header and `raw_body_start`.
  if (FIELD_SIZE(kOptionalPaddingOffset) != 0) {
    memset(reinterpret_cast<void*>(address() + kOptionalPaddingOffset), 0,
           FIELD_SIZE(kOptionalPaddingOffset));
  }

  // Clear the padding after `raw_body_end`.
  size_t trailing_padding_size =
      CodeSize() - InstructionStream::kHeaderSize - body_size();
  memset(reinterpret_cast<void*>(body_end()), 0, trailing_padding_size);
}

// bool InstructionStream::contains(Isolate* isolate, Address inner_pointer) {
//   if (is_off_heap_trampoline()) {
//     if (OffHeapInstructionStart(isolate, inner_pointer) <= inner_pointer &&
//         inner_pointer < OffHeapInstructionEnd(isolate, inner_pointer)) {
//       return true;
//     }
//   }
//   return (address() <= inner_pointer) && (inner_pointer < address() +
//   CodeSize());
// }

Address InstructionStream::InstructionStart(Isolate* isolate,
                                            Address pc) const {
  return raw_instruction_start();
}

Address InstructionStream::InstructionEnd(Isolate* isolate, Address pc) const {
  return raw_instruction_end();
}

int InstructionStream::GetOffsetFromInstructionStart(Isolate* isolate,
                                                     Address pc) const {
  Address instruction_start = InstructionStart(isolate, pc);
  Address offset = pc - instruction_start;
  DCHECK_LE(offset, instruction_size());
  return static_cast<int>(offset);
}

InstructionStream InstructionStream::GetCodeFromTargetAddress(Address address) {
  {
    // TODO(jgruber,v8:6666): Support embedded builtins here. We'd need to pass
    // in the current isolate.
    Address start =
        reinterpret_cast<Address>(Isolate::CurrentEmbeddedBlobCode());
    Address end = start + Isolate::CurrentEmbeddedBlobCodeSize();
    CHECK(address < start || address >= end);
  }

  HeapObject instruction_stream =
      HeapObject::FromAddress(address - InstructionStream::kHeaderSize);
  // Unchecked cast because we can't rely on the map currently
  // not being a forwarding pointer.
  return InstructionStream::unchecked_cast(instruction_stream);
}

InstructionStream InstructionStream::GetObjectFromEntryAddress(
    Address location_of_address) {
  Address code_entry = base::Memory<Address>(location_of_address);
  HeapObject code =
      HeapObject::FromAddress(code_entry - InstructionStream::kHeaderSize);
  // Unchecked cast because we can't rely on the map currently
  // not being a forwarding pointer.
  return InstructionStream::unchecked_cast(code);
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_INSTRUCTION_STREAM_INL_H_
