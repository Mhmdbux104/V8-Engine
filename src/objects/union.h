// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_UNION_H_
#define V8_OBJECTS_UNION_H_

#include "src/base/union.h"
#include "src/objects/bigint.h"
#include "src/objects/heap-number.h"
#include "src/objects/heap-object.h"
#include "src/objects/objects.h"
#include "src/objects/smi.h"

namespace v8 {
namespace internal {

template <typename... Types>
using TaggedUnion = base::Union<RawTagged<Address>, Types...>;
template <typename... Types>
using ObjectUnion = base::Union<Object, Types...>;
template <typename... Types>
using HeapObjectUnion = base::Union<HeapObject, Types...>;

using Number = ObjectUnion<Smi, HeapNumber>;
using Numeric = Number::Extend<BigInt>;

}  // namespace internal
}  // namespace v8

#endif  // V8_OBJECTS_UNION_H_
