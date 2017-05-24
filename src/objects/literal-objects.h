// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_LITERAL_OBJECTS_H_
#define V8_OBJECTS_LITERAL_OBJECTS_H_

#include <tuple>

#include "src/objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

// BoilerplateDescription is a list of properties consisting of name value
// pairs. In addition to the properties, it provides the projected number
// of properties in the backing store. This number includes properties with
// computed names that are not
// in the list.
class BoilerplateDescription : public FixedArray {
 public:
  Object* name(int index) const;
  Object* value(int index) const;

  // The number of boilerplate properties.
  int size() const;

  // Number of boilerplate properties and properties with computed names.
  int backing_store_size() const;

  void set_backing_store_size(Isolate* isolate, int backing_store_size);

  DECLARE_CAST(BoilerplateDescription)

 private:
  bool has_number_of_properties() const;
};

// Pair of {ElementsKind} and an array of constant values for {ArrayLiteral}
// expressions. Used to communicate with the runtime for literal boilerplate
// creation within the {Runtime_CreateArrayLiteral} method.
class ConstantElementsPair : public Tuple2 {
 public:
  DECL_INT_ACCESSORS(elements_kind)
  DECL_ACCESSORS(constant_values, FixedArrayBase)

  DECLARE_CAST(ConstantElementsPair)

  static const int kElementsKindOffset = kValue1Offset;
  static const int kConstantValuesOffset = kValue2Offset;

 private:
  DISALLOW_IMPLICIT_CONSTRUCTORS(ConstantElementsPair);
};

class MethodFlags {
 public:
  enum MethodKind { kNormal, kGetter, kSetter };

  class NeedsHomeObjectBits : public BitField<bool, 0, 1> {};
  class MethodKindBits
      : public BitField<MethodKind, NeedsHomeObjectBits::kNext, 2> {};
  class NeedsSetFunctionNameBits
      : public BitField<bool, MethodKindBits::kNext, 1> {};
  class ComputedNameIndexBits
      : public BitField<unsigned, NeedsSetFunctionNameBits::kNext, 27> {};

  static const unsigned kInvalidComputedNameIndex = ComputedNameIndexBits::kMax;

  static inline int Encode(bool needs_home_object, MethodKind method_kind,
                           bool needs_set_function_name,
                           unsigned computed_name_index);
};

class ClassBoilerplate : public FixedArray {
 public:
  DECLARE_CAST(ClassBoilerplate)

  inline int static_methods_count() const;
  inline int static_accessor_methods_count() const;
  inline int instance_methods_count() const;
  inline int instance_accessor_methods_count() const;
  inline int start_position() const;
  inline int end_position() const;

  inline int static_method_flags(int index) const;
  inline std::tuple<int, Object*, int> static_method(int index) const;
  inline int instance_method_flags(int index) const;
  inline std::tuple<int, Object*, int> instance_method(int index) const;

  inline void set_static_method(int index, int flags, Object* name,
                                int closure_argument_index);

  inline void set_instance_method(int index, int flags, Object* name,
                                  int closure_argument_index);

  static Handle<ClassBoilerplate> New(Isolate* isolate,
                                      int static_methods_count,
                                      int static_accessor_methods_count,
                                      int instance_methods_count,
                                      int instance_accessor_methods_count,
                                      int start_position, int end_position);

  static const int kStaticMethodsCountIndex = 0;
  static const int kStaticAccessorMethodsCountIndex = 1;
  static const int kInstanceMethodsCountIndex = 2;
  static const int kInstanceAccessorMethodsCountIndex = 3;
  static const int kStartPositionIndex = 4;
  static const int kEndPositionIndex = 5;
  static const int kDataStartIndex = 6;

  static const int kEntryFlagsIndex = 0;
  static const int kEntryNameIndex = 1;
  static const int kClosureArgumentIndexIndex = 2;
  static const int kEntrySize = 3;

 private:
  inline int static_method_entry(int index) const;
  inline int instance_method_entry(int index) const;
};

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_OBJECTS_LITERAL_OBJECTS_H_
