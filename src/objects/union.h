// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_UNION_H_
#define V8_OBJECTS_UNION_H_

#include <type_traits>

#include "src/base/union.h"
#include "src/objects/bigint.h"
#include "src/objects/heap-number.h"
#include "src/objects/heap-object.h"
#include "src/objects/objects.h"
#include "src/objects/smi.h"

namespace v8 {
namespace internal {

template <typename BaseType, typename... Types>
class TaggedUnionBase : public base::Union<BaseType, Types...> {
  static_assert(std::is_base_of<RawTagged<Address>, BaseType>::value,
                "Base has to be a subclass of RawTagged");

 public:
  // Import constructors from Union
  using base::Union<BaseType, Types...>::Union;

  constexpr TaggedUnionBase() = default;

  static TaggedUnionBase unchecked_cast(Object obj) {
    return TaggedUnionBase(BaseType::unchecked_cast(obj));
  }

  // Helper for extending a TaggedUnionBase to include new types with the same
  // base.
  template <typename... NewTypes>
  using Extend = TaggedUnionBase<BaseType, NewTypes..., Types...>;

 protected:
  template <typename TFieldType, int kFieldOffset>
  friend class TaggedField;

  inline explicit TaggedUnionBase(Address ptr)
      : base::Union<BaseType, Types...>(ptr) {}
};

template <typename... Types>
using TaggedUnion = TaggedUnionBase<RawTagged<Address>, Types...>;
template <typename... Types>
using ObjectUnion = TaggedUnionBase<Object, Types...>;
template <typename... Types>
using HeapObjectUnion = TaggedUnionBase<HeapObject, Types...>;

using Number = ObjectUnion<Smi, HeapNumber>;
using Numeric = Number::Extend<BigInt>;

}  // namespace internal
}  // namespace v8

#endif  // V8_OBJECTS_UNION_H_
