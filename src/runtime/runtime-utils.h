// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_RUNTIME_RUNTIME_UTILS_H_
#define V8_RUNTIME_RUNTIME_UTILS_H_

#include "src/base/logging.h"
#include "src/common/globals.h"
#include "src/objects/objects.h"
#include "src/runtime/runtime.h"

namespace v8 {
namespace internal {

// Cast the given object to a value of the specified type and store
// it in a variable with the given name.  If the object is not of the
// expected type we crash safely.
#define CONVERT_ARG_DCHECKED(Type, name, index) \
  DCHECK(args[index].Is##Type());               \
  Type name = Type::cast(args[index]);

#define CONVERT_ARG_HANDLE_DCHECKED(Type, name, index) \
  DCHECK(args[index].Is##Type());                      \
  Handle<Type> name = args.at<Type>(index);

#define CONVERT_NUMBER_ARG_HANDLE_DCHECKED(name, index) \
  DCHECK(args[index].IsNumber());                       \
  Handle<Object> name = args.at(index);

#define CONVERT_BOOLEAN_ARG_DCHECKED(name, index) \
  DCHECK(args[index].IsBoolean());                \
  bool name = args[index].IsTrue(isolate);

#define CONVERT_SMI_ARG_DCHECKED(name, index)      \
  DCHECK(args[index].IsSmi());                     \
  int name = args.smi_at(index);                   \
  /* Ensure we have a Smi and not a TaggedIndex */ \
  DCHECK_IMPLIES(args[index].IsTaggedIndex(),      \
                 name == TaggedIndex(args[index].ptr()).value());

#define CONVERT_TAGGED_INDEX_ARG_DCHECKED(name, index) \
  DCHECK(args[index].IsTaggedIndex());                 \
  int name = args.tagged_index_at(index);

#define CONVERT_DOUBLE_ARG_DCHECKED(name, index) \
  DCHECK(args[index].IsNumber());                \
  double name = args.number_at(index);

#define CONVERT_SIZE_ARG_DCHECKED(name, index)   \
  DCHECK(args[index].IsNumber());                \
  Handle<Object> name##_object = args.at(index); \
  size_t name = 0;                               \
  CHECK(TryNumberToSize(*name##_object, &name));

#define CONVERT_NUMBER_CHECKED(type, name, Type, obj) \
  DCHECK(obj.IsNumber());                             \
  type name = NumberTo##Type(obj);

#define CONVERT_INT32_ARG_DCHECKED(name, index) \
  DCHECK(args[index].IsNumber());               \
  int32_t name = 0;                             \
  CHECK(args[index].ToInt32(&name));

#define CONVERT_UINT32_ARG_DCHECKED(name, index) \
  DCHECK(args[index].IsNumber());                \
  uint32_t name = 0;                             \
  CHECK(args[index].ToUint32(&name));

#define CONVERT_PROPERTY_ATTRIBUTES_CHECKED(name, index)                     \
  DCHECK(args[index].IsSmi());                                               \
  DCHECK_EQ(args.smi_at(index) & ~(READ_ONLY | DONT_ENUM | DONT_DELETE), 0); \
  PropertyAttributes name = static_cast<PropertyAttributes>(args.smi_at(index));

// A mechanism to return a pair of Object pointers in registers (if possible).
// How this is achieved is calling convention-dependent.
// All currently supported x86 compiles uses calling conventions that are cdecl
// variants where a 64-bit value is returned in two 32-bit registers
// (edx:eax on ia32, r1:r0 on ARM).
// In AMD-64 calling convention a struct of two pointers is returned in rdx:rax.
// In Win64 calling convention, a struct of two pointers is returned in memory,
// allocated by the caller, and passed as a pointer in a hidden first parameter.
#ifdef V8_HOST_ARCH_64_BIT
struct ObjectPair {
  Address x;
  Address y;
};

static inline ObjectPair MakePair(Object x, Object y) {
  ObjectPair result = {x.ptr(), y.ptr()};
  // Pointers x and y returned in rax and rdx, in AMD-x64-abi.
  // In Win64 they are assigned to a hidden first argument.
  return result;
}
#else
using ObjectPair = uint64_t;
static inline ObjectPair MakePair(Object x, Object y) {
#if defined(V8_TARGET_LITTLE_ENDIAN)
  return x.ptr() | (static_cast<ObjectPair>(y.ptr()) << 32);
#elif defined(V8_TARGET_BIG_ENDIAN)
  return y->ptr() | (static_cast<ObjectPair>(x->ptr()) << 32);
#else
#error Unknown endianness
#endif
}
#endif

}  // namespace internal
}  // namespace v8

#endif  // V8_RUNTIME_RUNTIME_UTILS_H_
