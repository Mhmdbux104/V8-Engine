// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/compiler/turboshaft/types.h"

#include <sstream>

#include "src/base/logging.h"
#include "src/heap/factory.h"

namespace v8::internal::compiler::turboshaft {

std::pair<uint32_t, uint32_t> uint64_to_high_low(uint64_t value) {
  return {static_cast<uint32_t>(value >> 32), static_cast<uint32_t>(value)};
}

bool Type::Is(const Type& other) const {
  DCHECK(!IsInvalid());
  DCHECK(!other.IsInvalid());
  if (kind() == Kind::kNone || other.kind() == Kind::kAny) return true;
  if (kind() == Kind::kAny || other.kind() == Kind::kNone) return false;

  if (kind() != other.kind()) return false;

  switch (kind()) {
    case Kind::kInvalid:
    case Kind::kNone:
    case Kind::kAny:
    case Kind::kFirstComplexType:
      UNREACHABLE();

    case Kind::kWord32: {
      ConstWordRangeType<32> range(&payload_);
      ConstWordRangeType<32> other_range(&other.payload_);
      return range.Is(other_range);
    }
    case Kind::kWord64: {
      ConstWordRangeType<64> range(&payload_);
      ConstWordRangeType<64> other_range(&other.payload_);
      return range.Is(other_range);
    }
    case Kind::kFloat32:
      return float32_min() >= other.float32_min() &&
             float32_max() <= other.float32_max();
    case Kind::kFloat64:
      return float64_min() >= other.float64_min() &&
             float64_max() <= other.float64_max();
  }
}

bool Type::Maybe(const Type& other) const {
  // TODO(nicohartmann@): Need to implement this.
  UNIMPLEMENTED();
}

void Type::PrintTo(std::ostream& stream) const {
  switch (kind()) {
    case Kind::kInvalid:
    case Kind::kFirstComplexType:
      UNREACHABLE();
    case Kind::kNone:
      stream << "None";
      break;
    case Kind::kWord32: {
      ConstWordRangeType<32> range(&payload_);
      range.PrintTo(stream);
      break;
    }
    case Kind::kWord64: {
      ConstWordRangeType<64> range(&payload_);
      range.PrintTo(stream);
      break;
    }
    case Kind::kFloat32: {
      stream << "Float32";
      if (float32_min() == float32_max()) {
        stream << "(" << float32_min() << ")";
      } else if (float32_min() > std::numeric_limits<float>::min() ||
                 float32_max() < std::numeric_limits<float>::max()) {
        stream << "(" << float32_min() << ", " << float32_max() << ")";
      }
      break;
    }
    case Kind::kFloat64:
      stream << "Float64";
      break;
    case Kind::kAny:
      stream << "Any";
      break;
  }
}

void Type::Print() const {
  StdoutStream os;
  PrintTo(os);
  os << std::endl;
}

Type Type::LeastUpperBound(const Type& l, const Type& r, Zone* zone) {
  UNIMPLEMENTED();
}

Handle<TurboshaftType> Type::AllocateOnHeap(Factory* factory) const {
  switch (kind()) {
    case Kind::kWord32: {
      ConstWordRangeType<32> range(&payload_);
      return factory->NewTurboshaftWord32Type(range.from(), range.to(),
                                              AllocationType::kYoung);
    }
    case Kind::kWord64: {
      ConstWordRangeType<64> range(&payload_);
      const auto [from_high, from_low] = uint64_to_high_low(range.from());
      const auto [to_high, to_low] = uint64_to_high_low(range.to());
      return factory->NewTurboshaftWord64Type(from_high, from_low, to_high,
                                              to_low, AllocationType::kYoung);
    }
    default:
      UNIMPLEMENTED();
  }
}

}  // namespace v8::internal::compiler::turboshaft
