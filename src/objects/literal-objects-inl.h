// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_LITERAL_OBJECTS_INL_H_
#define V8_LITERAL_OBJECTS_INL_H_

#include "src/objects-inl.h"
#include "src/objects/literal-objects.h"

// Has to be the last include (doesn't have include guards):
#include "src/objects/object-macros.h"

namespace v8 {
namespace internal {

int MethodFlags::Encode(bool needs_home_object, MethodKind method_kind,
                        bool needs_set_function_name,
                        unsigned computed_name_index) {
  DCHECK(ComputedNameIndexBits::is_valid(computed_name_index));
  int flags = NeedsHomeObjectBits::encode(needs_home_object) |
              MethodKindBits::encode(method_kind) |
              NeedsSetFunctionNameBits::encode(needs_set_function_name) |
              ComputedNameIndexBits::encode(computed_name_index);
  return flags;
}

CAST_ACCESSOR(ClassBoilerplate)

int ClassBoilerplate::static_methods_count() const {
  return Smi::cast(get(kStaticMethodsCountIndex))->value();
}

int ClassBoilerplate::static_accessor_methods_count() const {
  return Smi::cast(get(kStaticAccessorMethodsCountIndex))->value();
}

int ClassBoilerplate::instance_methods_count() const {
  return Smi::cast(get(kInstanceMethodsCountIndex))->value();
}

int ClassBoilerplate::instance_accessor_methods_count() const {
  return Smi::cast(get(kInstanceAccessorMethodsCountIndex))->value();
}

int ClassBoilerplate::start_position() const {
  return Smi::cast(get(kStartPositionIndex))->value();
}

int ClassBoilerplate::end_position() const {
  return Smi::cast(get(kEndPositionIndex))->value();
}

int ClassBoilerplate::static_method_entry(int index) const {
  DCHECK_LE(0, index);
  DCHECK_LT(index, static_methods_count());
  return kDataStartIndex + index * kEntrySize;
}

int ClassBoilerplate::instance_method_entry(int index) const {
  DCHECK_LE(0, index);
  DCHECK_LT(index, instance_methods_count());
  return kDataStartIndex + (static_methods_count() + index) * kEntrySize;
}

int ClassBoilerplate::static_method_flags(int index) const {
  int entry = static_method_entry(index);
  return Smi::cast(get(entry + kEntryFlagsIndex))->value();
}

std::tuple<int, Object*, int> ClassBoilerplate::static_method(int index) const {
  int entry = static_method_entry(index);
  int flags = Smi::cast(get(entry + kEntryFlagsIndex))->value();
  Object* name = get(entry + kEntryNameIndex);
  int closure_argument_index =
      Smi::cast(get(entry + kClosureArgumentIndexIndex))->value();
  return std::make_tuple(flags, name, closure_argument_index);
}

void ClassBoilerplate::set_static_method(int index, int flags, Object* name,
                                         int closure_argument_index) {
  int entry = static_method_entry(index);
  set(entry + kEntryFlagsIndex, Smi::FromInt(flags));
  set(entry + kEntryNameIndex, name);
  set(entry + kClosureArgumentIndexIndex, Smi::FromInt(closure_argument_index));
}

int ClassBoilerplate::instance_method_flags(int index) const {
  int entry = instance_method_entry(index);
  return Smi::cast(get(entry + kEntryFlagsIndex))->value();
}

std::tuple<int, Object*, int> ClassBoilerplate::instance_method(
    int index) const {
  int entry = instance_method_entry(index);
  int flags = Smi::cast(get(entry + kEntryFlagsIndex))->value();
  Object* name = get(entry + kEntryNameIndex);
  int closure_argument_index =
      Smi::cast(get(entry + kClosureArgumentIndexIndex))->value();
  return std::make_tuple(flags, name, closure_argument_index);
}

void ClassBoilerplate::set_instance_method(int index, int flags, Object* name,
                                           int closure_argument_index) {
  int entry = instance_method_entry(index);
  set(entry + kEntryFlagsIndex, Smi::FromInt(flags));
  set(entry + kEntryNameIndex, name);
  set(entry + kClosureArgumentIndexIndex, Smi::FromInt(closure_argument_index));
}

}  // namespace internal
}  // namespace v8

#include "src/objects/object-macros-undef.h"

#endif  // V8_LITERAL_OBJECTS_INL_H_
