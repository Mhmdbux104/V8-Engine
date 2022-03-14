// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMMON_OPERATION_H_
#define V8_COMMON_OPERATION_H_

#include <ostream>

#define ARITHMETIC_OPERATIONS_LIST_GENERATOR(V, _) \
  V(_, Add)                                        \
  V(_, Subtract)                                   \
  V(_, Multiply)                                   \
  V(_, Divide)                                     \
  V(_, Modulus)                                    \
  V(_, Exponentiate)                               \
  V(_, BitwiseAnd)                                 \
  V(_, BitwiseOr)                                  \
  V(_, BitwiseXor)                                 \
  V(_, ShiftLeft)                                  \
  V(_, ShiftRight)                                 \
  V(_, ShiftRightLogical)

#define UNARY_OPERATIONS_LIST_GENERATOR(V, _) \
  V(_, BitwiseNot)                            \
  V(_, Negate)                                \
  V(_, Increment)                             \
  V(_, Decrement)

#define COMPARISON_OPERATIONS_LIST_GENERATOR(V, _) \
  V(_, Equal)                                      \
  V(_, StrictEqual)                                \
  V(_, LessThan)                                   \
  V(_, LessThanOrEqual)                            \
  V(_, GreaterThan)                                \
  V(_, GreaterThanOrEqual)

#define OPERATIONS_GENERATOR(V, _)           \
  ARITHMETIC_OPERATIONS_LIST_GENERATOR(V, _) \
  UNARY_OPERATIONS_LIST_GENERATOR(V, _)      \
  COMPARISON_OPERATIONS_LIST_GENERATOR(V, _)

#define OPERATIONS_ADAPTER(V, Prefix, Name, Suffix) V(Prefix##Name##Suffix)

#define OPERATIONS_SIMPLE_NAME(V, Name) \
  OPERATIONS_ADAPTER(V, /*Empty*/, Name, /*Empty*/)

#define ARITHMETIC_OPERATIONS(V) \
  ARITHMETIC_OPERATIONS_LIST_GENERATOR(OPERATIONS_SIMPLE_NAME, V)
#define UNARY_OPERATIONS(V) \
  UNARY_OPERATIONS_LIST_GENERATOR(OPERATIONS_SIMPLE_NAME, V)
#define COMPARISON_OPERATIONS(V) \
  COMPARISON_OPERATIONS_LIST_GENERATOR(OPERATIONS_SIMPLE_NAME, V)

#define OPERATIONS(V) OPERATIONS_GENERATOR(OPERATIONS_SIMPLE_NAME, V)

enum class Operation {
#define DEFINE_OP(name) k##name,
  OPERATIONS(DEFINE_OP)
#undef DEFINE_OP
};

inline std::ostream& operator<<(std::ostream& os, const Operation& operation) {
  switch (operation) {
#define CASE(name)         \
  case Operation::k##name: \
    return os << #name;
    OPERATIONS(CASE)
#undef CASE
  }
}

#endif  // V8_COMMON_OPERATION_H_
