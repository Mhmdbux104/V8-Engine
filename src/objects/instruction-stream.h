// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_INSTRUCTION_STREAM_H_
#define V8_OBJECTS_INSTRUCTION_STREAM_H_

#include "src/objects/heap-object.h"
#include "src/objects/objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

class ByteArray;
class Code;
class CodeDesc;

class Factory;
class LocalFactory;
template <typename Impl>
class FactoryBase;

// InstructionStream objects contain executable part of the Code objects when
// V8_EXTERNAL_CODE_SPACE is enabled.
class InstructionStream final : public HeapObject {
 public:
  NEVER_READ_ONLY_SPACE

  // All InstructionStream objects have the following layout:
  //
  //  +--------------------------+
  //  |          header          |
  //  | padded to code alignment |
  //  +--------------------------+  <-- raw_body_start()
  //  |       instructions       |   == raw_instruction_start()
  //  |           ...            |
  //  | padded to meta alignment |      see kMetadataAlignment
  //  +--------------------------+  <-- raw_instruction_end()
  //  |         metadata         |   == raw_metadata_start() (MS)
  //  |           ...            |
  //  |                          |  <-- MS + handler_table_offset()
  //  |                          |  <-- MS + constant_pool_offset()
  //  |                          |  <-- MS + code_comments_offset()
  //  |                          |  <-- MS + unwinding_info_offset()
  //  | padded to obj alignment  |
  //  +--------------------------+  <-- raw_metadata_end() == raw_body_end()
  //  | padded to code alignment |
  //  +--------------------------+
  //
  // In other words, the variable-size 'body' consists of 'instructions' and
  // 'metadata'. The layout of the metadata section is defined by respective
  // fields in Code object.
  //

  // Constants for use in static asserts, stating whether the body is adjacent,
  // i.e. instructions and metadata areas are adjacent.
  // TODO(v8:11880): remove once not needed.
  static constexpr bool kOnHeapBodyIsContiguous = true;

  inline Address instruction_start() const;

  inline int instruction_size() const;
  inline void set_instruction_size(int value);

  inline int metadata_size() const;
  inline void set_metadata_size(int value);
  inline Address metadata_start() const;
  inline Address metadata_end() const;

  // [constant_pool_offset]: Offset of the constant pool.
  inline int constant_pool_offset() const;
  inline void set_constant_pool_offset(int offset);
  inline Address constant_pool() const;
  inline int constant_pool_size() const;
  inline bool has_constant_pool() const;

  // [code_comments_offset]: Offset of the code comment section.
  inline int code_comments_offset() const;
  inline void set_code_comments_offset(int offset);

  inline Address body_start() const;
  inline Address body_end() const;

  inline int body_size() const;

  // Full object size (header + body).
  inline int CodeSize() const;

  // TODO(v8:11880): remove. These getters are added in order to make the
  // interface of InstructionStream compatible with Code.
  inline Address raw_instruction_start() const;
  inline Address raw_instruction_end() const;
  inline Address raw_instruction_size() const;
  inline int raw_body_size() const;
  inline Address InstructionStart(Isolate* isolate, Address pc) const;
  inline Address InstructionEnd(Isolate* isolate, Address pc) const;

  // [relocation_info]: Code relocation information
  DECL_ACCESSORS(relocation_info, ByteArray)
  // Unchecked accessors to be used during GC.
  inline ByteArray unchecked_relocation_info() const;

  // [code]: A Code object associated with this instruction stream.
  DECL_RELEASE_ACQUIRE_ACCESSORS(code, Object)

  // [code_data_container]: A container indirection for all mutable fields.
  // Basically, it's a shortcut for code()->code_data_container() used
  // from generated code.
  DECL_RELEASE_ACQUIRE_ACCESSORS(code_data_container,
                                 Object /* CodeDataContainer */)

  // The entire code object including its header is copied verbatim to the
  // snapshot so that it can be written in one, fast, memcpy during
  // deserialization. The deserializer will overwrite some pointers, rather
  // like a runtime linker, but the random allocation addresses used in the
  // mksnapshot process would still be present in the unlinked snapshot data,
  // which would make snapshot production non-reproducible. This method wipes
  // out the to-be-overwritten header data for reproducible snapshots.
  inline void WipeOutHeader();

  // When V8_EXTERNAL_CODE_SPACE is enabled, InstructionStream objects are
  // allocated in a separate pointer compression cage instead of the cage where
  // all the other objects are allocated.
  // This field contains cage base value which is used for decompressing
  // the references to non-code space objects (map, code, etc.).
  inline PtrComprCageBase main_cage_base() const;
  inline void set_main_cage_base(Address cage_base);

  // Clear uninitialized padding space. This ensures that the snapshot content
  // is deterministic. Depending on the V8 build mode there could be no padding.
  inline void clear_padding();

  // Convert a target address into a code object.
  static inline InstructionStream GetCodeFromTargetAddress(Address address);

  // Convert an entry address into an object.
  static inline InstructionStream GetObjectFromEntryAddress(
      Address location_of_address);

  // Code entry point.
  inline Address entry() const;

  // Computes offset of the |pc| from the instruction start. The |pc| must
  // belong to this code.
  inline int GetOffsetFromInstructionStart(Isolate* isolate, Address pc) const;

  // Returns true if pc is inside this object's instructions.
  // inline bool contains(Isolate* isolate, Address pc);

  // Returns the object size for a given body (used for allocation).
  static int SizeFor(int body_size) {
    return RoundUp(kHeaderSize + body_size, kCodeAlignment);
  }

  DECL_CAST(InstructionStream)

  // Dispatched behavior.
  DECL_PRINTER(InstructionStream)
  DECL_VERIFIER(InstructionStream)

  // Layout description.
#define INSTRUCTION_STREAM_FIELDS(V)                                          \
  V(kRelocationInfoOffset, kTaggedSize)                                       \
  V(kCodeOffset, kTaggedSize)                                                 \
  V(kCodeDataContainerOffset, kTaggedSize)                                    \
  /* Data or code not directly visited by GC directly starts here. */         \
  /* The serializer needs to copy bytes starting from here verbatim. */       \
  /* Objects embedded into code is visited via reloc info stored in */        \
  /* associated Code object. */                                               \
  V(kDataStart, 0)                                                            \
  V(kMainCageBaseUpper32BitsOffset,                                           \
    V8_EXTERNAL_CODE_SPACE_BOOL ? kTaggedSize : 0)                            \
  /* V(kBodySizeOffset, kIntSize) */                                          \
  V(kInstructionSizeOffset, kIntSize)                                         \
  V(kMetadataSizeOffset, kIntSize)                                            \
  /* Offsets describing inline metadata tables, relative to MetadataStart. */ \
  /* V(kHandlerTableOffsetOffset, kIntSize) */                                \
  V(kConstantPoolOffsetOffset,                                                \
    FLAG_enable_embedded_constant_pool ? kIntSize : 0)                        \
  V(kCodeCommentsOffsetOffset, kIntSize)                                      \
  V(kUnwindingInfoOffsetOffset, kInt32Size)                                   \
  V(kUnalignedHeaderSize, 0)                                                  \
  /* Add padding to align the instruction start following right after */      \
  /* the InstructionStream object header. */                                  \
  V(kOptionalPaddingOffset, CODE_POINTER_PADDING(kOptionalPaddingOffset))     \
  V(kHeaderSize, 0)

  DEFINE_FIELD_OFFSET_CONSTANTS(HeapObject::kHeaderSize,
                                INSTRUCTION_STREAM_FIELDS)
#undef INSTRUCTION_STREAM_FIELDS

  /*
    // This documents the amount of free space we have in each InstructionStream
    // object header due to padding for code alignment.
  #if V8_TARGET_ARCH_ARM64
    static constexpr int kHeaderPaddingSize =
        V8_EXTERNAL_CODE_SPACE_BOOL ? 8 : (COMPRESS_POINTERS_BOOL ? 12 : 24);
  #elif V8_TARGET_ARCH_MIPS64
    static constexpr int kHeaderPaddingSize = 24;
  #elif V8_TARGET_ARCH_LOONG64
    static constexpr int kHeaderPaddingSize = 24;
  #elif V8_TARGET_ARCH_X64
    static constexpr int kHeaderPaddingSize =
        V8_EXTERNAL_CODE_SPACE_BOOL ? 8 : (COMPRESS_POINTERS_BOOL ? 12 : 56);
  #elif V8_TARGET_ARCH_ARM
    static constexpr int kHeaderPaddingSize = 12;
  #elif V8_TARGET_ARCH_IA32
    static constexpr int kHeaderPaddingSize = 12;
  #elif V8_TARGET_ARCH_MIPS
    static constexpr int kHeaderPaddingSize = 12;
  #elif V8_TARGET_ARCH_PPC64
    static constexpr int kHeaderPaddingSize =
        FLAG_enable_embedded_constant_pool ? (COMPRESS_POINTERS_BOOL ? 8 : 20)
                                           : (COMPRESS_POINTERS_BOOL ? 12 : 24);
  #elif V8_TARGET_ARCH_S390X
    static constexpr int kHeaderPaddingSize = COMPRESS_POINTERS_BOOL ? 12 : 24;
  #elif V8_TARGET_ARCH_RISCV64
    static constexpr int kHeaderPaddingSize = (COMPRESS_POINTERS_BOOL ? 12 :
  24); #else #error Unknown architecture. #endif
    STATIC_ASSERT(FIELD_SIZE(kOptionalPaddingOffset) == kHeaderPaddingSize);
  */
  class BodyDescriptor;

  // Relocate the code by delta bytes. Called to signal that this code
  // object has been moved by delta bytes.
  void Relocate(intptr_t delta);

  // Migrate code from desc without flushing the instruction cache.
  void CopyFromNoFlush(ByteArray reloc_info, Heap* heap, const CodeDesc& desc);
  void RelocateFromDesc(ByteArray reloc_info, Heap* heap, const CodeDesc& desc);

  // Copy the RelocInfo portion of |desc| to |dest|. The ByteArray must be
  // exactly the same size as the RelocInfo in |desc|.
  static inline void CopyRelocInfoToByteArray(ByteArray dest,
                                              const CodeDesc& desc);

  // Flushes the instruction cache for the executable instructions of this code
  // object. Make sure to call this while the code is still writable.
  void FlushICache() const;

 private:
  inline void set_body_size(int size);

  friend Factory;
  friend FactoryBase<Factory>;
  friend FactoryBase<LocalFactory>;

  OBJECT_CONSTRUCTORS(InstructionStream, HeapObject);
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_INSTRUCTION_STREAM_H_
