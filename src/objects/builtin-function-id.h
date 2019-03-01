// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_OBJECTS_BUILTIN_FUNCTION_ID_H_
#define V8_OBJECTS_BUILTIN_FUNCTION_ID_H_

#include <stdint.h>

namespace v8 {
namespace internal {

// List of builtin functions we want to identify to improve code
// generation.
//
// Each entry has a name of a global object property holding an object
// optionally followed by ".prototype", a name of a builtin function
// on the object (the one the id is set for), and a label.
//
// Installation of ids for the selected builtin functions is handled
// by the bootstrapper.
#define FUNCTIONS_WITH_ID_LIST(V)                                    \
  V(Array, isArray, ArrayIsArray)                                    \
  V(Array.prototype, concat, ArrayConcat)                            \
  V(Array.prototype, every, ArrayEvery)                              \
  V(Array.prototype, fill, ArrayPrototypeFill)                       \
  V(Array.prototype, filter, ArrayFilter)                            \
  V(Array.prototype, findIndex, ArrayPrototypeFindIndex)             \
  V(Array.prototype, forEach, ArrayForEach)                          \
  V(Array.prototype, includes, ArrayIncludes)                        \
  V(Array.prototype, indexOf, ArrayIndexOf)                          \
  V(Array.prototype, join, ArrayPrototypeJoin)                       \
  V(Array.prototype, lastIndexOf, ArrayPrototypeLastIndexOf)         \
  V(Array.prototype, map, ArrayMap)                                  \
  V(Array.prototype, pop, ArrayPop)                                  \
  V(Array.prototype, push, ArrayPush)                                \
  V(Array.prototype, reverse, ArrayPrototypeReverse)                 \
  V(Array.prototype, shift, ArrayShift)                              \
  V(Array.prototype, slice, ArrayPrototypeSlice)                     \
  V(Array.prototype, some, ArraySome)                                \
  V(Array.prototype, splice, ArrayPrototypeSplice)                   \
  V(Array.prototype, unshift, ArrayUnshift)                          \
  V(Date, now, DateNow)                                              \
  V(Date.prototype, getDate, DatePrototypeGetDate)                   \
  V(Date.prototype, getDay, DatePrototypeGetDay)                     \
  V(Date.prototype, getFullYear, DatePrototypeGetFullYear)           \
  V(Date.prototype, getHours, DatePrototypeGetHours)                 \
  V(Date.prototype, getMilliseconds, DatePrototypeGetMilliseconds)   \
  V(Date.prototype, getMinutes, DatePrototypeGetMinutes)             \
  V(Date.prototype, getMonth, DatePrototypeGetMonth)                 \
  V(Date.prototype, getSeconds, DatePrototypeGetSeconds)             \
  V(Date.prototype, getTime, DatePrototypeGetTime)                   \
  V(Function.prototype, apply, FunctionPrototypeApply)               \
  V(Function.prototype, bind, FunctionPrototypeBind)                 \
  V(Function.prototype, call, FunctionPrototypeCall)                 \
  V(Object, assign, ObjectAssign)                                    \
  V(Object, create, ObjectCreate)                                    \
  V(Object, is, ObjectIs)                                            \
  V(Object.prototype, hasOwnProperty, ObjectPrototypeHasOwnProperty) \
  V(Object.prototype, isPrototypeOf, ObjectPrototypeIsPrototypeOf)   \
  V(Object.prototype, toString, ObjectToString)                      \
  V(RegExp.prototype, compile, RegExpPrototypeCompile)               \
  V(RegExp.prototype, exec, RegExpPrototypeExec)                     \
  V(RegExp.prototype, test, RegExpPrototypeTest)                     \
  V(RegExp.prototype, toString, RegExpPrototypeToString)             \
  V(String.prototype, charCodeAt, StringPrototypeCharCodeAt)         \
  V(String.prototype, charAt, StringCharAt)                          \
  V(String.prototype, codePointAt, StringPrototypeCodePointAt)       \
  V(String.prototype, concat, StringPrototypeConcat)                 \
  V(String.prototype, endsWith, StringPrototypeEndsWith)             \
  V(String.prototype, includes, StringPrototypeIncludes)             \
  V(String.prototype, indexOf, StringPrototypeIndexOf)               \
  V(String.prototype, lastIndexOf, StringPrototypeLastIndexOf)       \
  V(String.prototype, repeat, StringRepeat)                          \
  V(String.prototype, slice, StringPrototypeSlice)                   \
  V(String.prototype, startsWith, StringPrototypeStartsWith)         \
  V(String.prototype, substr, StringPrototypeSubstr)                 \
  V(String.prototype, substring, StringSubstring)                    \
  V(String.prototype, toString, StringPrototypeToString)             \
  V(String.prototype, trim, StringPrototypeTrim)                     \
  V(String.prototype, trimLeft, StringPrototypeTrimStart)            \
  V(String.prototype, trimRight, StringPrototypeTrimEnd)             \
  V(String.prototype, valueOf, StringPrototypeValueOf)               \
  V(String, fromCharCode, StringFromCharCode)                        \
  V(String, fromCodePoint, StringFromCodePoint)                      \
  V(String, raw, StringRaw)                                          \
  V(Math, random, MathRandom)                                        \
  V(Math, floor, MathFloor)                                          \
  V(Math, round, MathRound)                                          \
  V(Math, ceil, MathCeil)                                            \
  V(Math, abs, MathAbs)                                              \
  V(Math, log, MathLog)                                              \
  V(Math, log1p, MathLog1p)                                          \
  V(Math, log2, MathLog2)                                            \
  V(Math, log10, MathLog10)                                          \
  V(Math, cbrt, MathCbrt)                                            \
  V(Math, exp, MathExp)                                              \
  V(Math, expm1, MathExpm1)                                          \
  V(Math, sqrt, MathSqrt)                                            \
  V(Math, pow, MathPow)                                              \
  V(Math, max, MathMax)                                              \
  V(Math, min, MathMin)                                              \
  V(Math, cos, MathCos)                                              \
  V(Math, cosh, MathCosh)                                            \
  V(Math, sign, MathSign)                                            \
  V(Math, sin, MathSin)                                              \
  V(Math, sinh, MathSinh)                                            \
  V(Math, tan, MathTan)                                              \
  V(Math, tanh, MathTanh)                                            \
  V(Math, acos, MathAcos)                                            \
  V(Math, acosh, MathAcosh)                                          \
  V(Math, asin, MathAsin)                                            \
  V(Math, asinh, MathAsinh)                                          \
  V(Math, atan, MathAtan)                                            \
  V(Math, atan2, MathAtan2)                                          \
  V(Math, atanh, MathAtanh)                                          \
  V(Math, imul, MathImul)                                            \
  V(Math, clz32, MathClz32)                                          \
  V(Math, fround, MathFround)                                        \
  V(Math, trunc, MathTrunc)                                          \
  V(Number, isFinite, NumberIsFinite)                                \
  V(Number, isInteger, NumberIsInteger)                              \
  V(Number, isNaN, NumberIsNaN)                                      \
  V(Number, isSafeInteger, NumberIsSafeInteger)                      \
  V(Number, parseFloat, NumberParseFloat)                            \
  V(Number, parseInt, NumberParseInt)                                \
  V(Number.prototype, toString, NumberToString)                      \
  V(Map.prototype, clear, MapPrototypeClear)                         \
  V(Map.prototype, delete, MapPrototypeDelete)                       \
  V(Map.prototype, entries, MapPrototypeEntries)                     \
  V(Map.prototype, forEach, MapPrototypeForEach)                     \
  V(Map.prototype, has, MapPrototypeHas)                             \
  V(Map.prototype, keys, MapPrototypeKeys)                           \
  V(Map.prototype, get, MapPrototypeGet)                             \
  V(Map.prototype, set, MapPrototypeSet)                             \
  V(Map.prototype, values, MapPrototypeValues)                       \
  V(Set.prototype, add, SetPrototypeAdd)                             \
  V(Set.prototype, clear, SetPrototypeClear)                         \
  V(Set.prototype, delete, SetPrototypeDelete)                       \
  V(Set.prototype, entries, SetPrototypeEntries)                     \
  V(Set.prototype, forEach, SetPrototypeForEach)                     \
  V(Set.prototype, has, SetPrototypeHas)                             \
  V(Set.prototype, values, SetPrototypeValues)                       \
  V(WeakMap.prototype, delete, WeakMapPrototypeDelete)               \
  V(WeakMap.prototype, has, WeakMapHas)                              \
  V(WeakMap.prototype, set, WeakMapPrototypeSet)                     \
  V(WeakSet.prototype, add, WeakSetPrototypeAdd)                     \
  V(WeakSet.prototype, delete, WeakSetPrototypeDelete)               \
  V(WeakSet.prototype, has, WeakSetHas)

#ifdef V8_INTL_SUPPORT
#define INTL_FUNCTIONS_WITH_ID_LIST(V)                             \
  V(String.prototype, toLowerCase, StringPrototypeToLowerCaseIntl) \
  V(String.prototype, toUpperCase, StringPrototypeToUpperCaseIntl)
#else
#define INTL_FUNCTIONS_WITH_ID_LIST(V)                         \
  V(String.prototype, toLowerCase, StringPrototypeToLowerCase) \
  V(String.prototype, toUpperCase, StringPrototypeToUpperCase)
#endif

#define ATOMIC_FUNCTIONS_WITH_ID_LIST(V)              \
  V(Atomics, load, AtomicsLoad)                       \
  V(Atomics, store, AtomicsStore)                     \
  V(Atomics, exchange, AtomicsExchange)               \
  V(Atomics, compareExchange, AtomicsCompareExchange) \
  V(Atomics, add, AtomicsAdd)                         \
  V(Atomics, sub, AtomicsSub)                         \
  V(Atomics, and, AtomicsAnd)                         \
  V(Atomics, or, AtomicsOr)                           \
  V(Atomics, xor, AtomicsXor)

enum class BuiltinFunctionId : uint8_t {
  kArrayConstructor,
#define DECL_FUNCTION_ID(ignored1, ignore2, name) k##name,
  FUNCTIONS_WITH_ID_LIST(DECL_FUNCTION_ID)
      INTL_FUNCTIONS_WITH_ID_LIST(DECL_FUNCTION_ID)
          ATOMIC_FUNCTIONS_WITH_ID_LIST(DECL_FUNCTION_ID)
#undef DECL_FUNCTION_ID
  // These are manually assigned to special getters during bootstrapping.
  kArrayBufferPrototypeGetByteLength,
  kArrayBufferIsView,
  kArrayPrototypeEntries,
  kArrayPrototypeKeys,
  kArrayPrototypeValues,
  kArrayIteratorPrototypeNext,
  kBigIntConstructor,
  kMapPrototypeGetSize,
  kSetPrototypeGetSize,
  kMapIteratorPrototypeNext,
  kSetIteratorPrototypeNext,
  kDataViewPrototypeGetBuffer,
  kDataViewPrototypeGetByteLength,
  kDataViewPrototypeGetByteOffset,
  kFunctionPrototypeHasInstance,
  kGlobalDecodeURI,
  kGlobalDecodeURIComponent,
  kGlobalEncodeURI,
  kGlobalEncodeURIComponent,
  kGlobalEscape,
  kGlobalUnescape,
  kGlobalIsFinite,
  kGlobalIsNaN,
  kNumberConstructor,
  kPromiseAll,
  kPromisePrototypeCatch,
  kPromisePrototypeFinally,
  kPromisePrototypeThen,
  kPromiseRace,
  kPromiseReject,
  kPromiseResolveTrampoline,
  kSymbolConstructor,
  kSymbolPrototypeToString,
  kSymbolPrototypeValueOf,
  kTypedArrayPrototypeByteLength,
  kTypedArrayPrototypeByteOffset,
  kTypedArrayPrototypeEntries,
  kTypedArrayPrototypeKeys,
  kTypedArrayPrototypeLength,
  kTypedArrayPrototypeToStringTag,
  kTypedArrayPrototypeValues,
  kSharedArrayBufferPrototypeGetByteLength,
  kStringConstructor,
  kStringPrototypeIterator,
  kStringIteratorPrototypeNext,
  kStringToLowerCaseIntl,
  kStringToUpperCaseIntl,
  kInvalidBuiltinFunctionId = static_cast<uint8_t>(-1),
};

}  // namespace internal
}  // namespace v8

#endif  // V8_OBJECTS_BUILTIN_FUNCTION_ID_H_
