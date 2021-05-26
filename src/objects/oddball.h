// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_ODDBALL_H_
#define V8_OBJECTS_ODDBALL_H_

#include "src/common/torque.h"
#include "src/objects/primitive-heap-object.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

#include "torque-generated/src/objects/oddball-tq.inc"

// Use _Number for now. TODO: Fix.
class _Number;

// The Oddball describes objects null, undefined, true, and false.
class Oddball : public PrimitiveHeapObject {
  friend class tq::Torque<tq::Export, tq::CustomCppClass, tq::CustomMap,
                          tq::ApiExposedInstanceTypeValue<0x43>,
                          tq::HighestInstanceTypeWithinParentClassRange,
                          tq::NoTorque, tq::NoVerifier>;

 public:
  inline double to_number_raw() const;
  inline void set_to_number_raw(double value);

  DECL_ACCESSORS(to_string, String)
  DECL_ACCESSORS(to_number, Object)
  DECL_ACCESSORS(type_of, String)

  // Layout description.
  static tq::Field<double>::Offset kToNumberRawOffset = HeapObject::kHeaderSize;
  static tq::Field<String>::Offset kToStringOffset =
      kToNumberRawOffset + kDoubleSize;
  static tq::Field<_Number>::Offset kToNumberOffset =
      kToStringOffset + kTaggedSize;
  static tq::Field<String>::Offset kTypeOfOffset =
      kToNumberOffset + kTaggedSize;
  static tq::Field<Smi>::Offset kKindOffset = kTypeOfOffset + kTaggedSize;
  static const int kSize = kKindOffset + kTaggedSize;

  DECL_CAST(Oddball)
  //  DECL_VERIFIER(Oddball)

  // [to_number_raw]: Cached raw to_number computed at startup.
  inline void set_to_number_raw_as_bits(uint64_t bits);

  inline byte kind() const;
  inline void set_kind(byte kind);

  // Oddball has a custom verifier.
  void OddballVerify(Isolate* isolate);

  // ES6 section 7.1.3 ToNumber for Boolean, Null, Undefined.
  V8_WARN_UNUSED_RESULT static inline Handle<Object> ToNumber(
      Isolate* isolate, Handle<Oddball> input);

  // Initialize the fields.
  static void Initialize(Isolate* isolate, Handle<Oddball> oddball,
                         const char* to_string, Handle<Object> to_number,
                         const char* type_of, byte kind);

  static const byte kFalse = 0;
  static const byte kTrue = 1;
  static const byte kNotBooleanMask = static_cast<byte>(~1);
  static const byte kTheHole = 2;
  static const byte kNull = 3;
  static const byte kArgumentsMarker = 4;
  static const byte kUndefined = 5;
  static const byte kUninitialized = 6;
  static const byte kOther = 7;
  static const byte kException = 8;
  static const byte kOptimizedOut = 9;
  static const byte kStaleRegister = 10;
  static const byte kSelfReferenceMarker = 10;
  static const byte kBasicBlockCountersMarker = 11;

  class BodyDescriptor;

  STATIC_ASSERT(kKindOffset == Internals::kOddballKindOffset);
  STATIC_ASSERT(kNull == Internals::kNullOddballKind);
  STATIC_ASSERT(kUndefined == Internals::kUndefinedOddballKind);

  DECL_PRINTER(Oddball)

  inline static int32_t SizeFor() {
    DCHECK(kHeaderSize == kSize && kHeaderSize == 28);
    const int32_t size = kHeaderSize;
    return size;
  }
  inline int32_t AllocatedSize() const { return SizeFor(); }
  constexpr Oddball() = default;
  inline explicit Oddball(Address ptr);
  //  TQ_OBJECT_CONSTRUCTORS(Oddball)
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_ODDBALL_H_
