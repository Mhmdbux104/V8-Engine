// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// This is the modification of xsum implementation in
// https://gitlab.com/radfordneal/xsum

#ifndef V8_BUILTINS_MATH_XSUM_HELPER_H_
#define V8_BUILTINS_MATH_XSUM_HELPER_H_

// /* INTERFACE TO FUNCTIONS FOR EXACT SUMMATION. */

// /* Copyright 2015, 2018, 2021 Radford M. Neal

//    Permission is hereby granted, free of charge, to any person obtaining
//    a copy of this software and associated documentation files (the
//    "Software"), to deal in the Software without restriction, including
//    without limitation the rights to use, copy, modify, merge, publish,
//    distribute, sublicense, and/or sell copies of the Software, and to
//    permit persons to whom the Software is furnished to do so, subject to
//    the following conditions:

//    The above copyright notice and this permission notice shall be
//    included in all copies or substantial portions of the Software.

//    THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
//    EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
//    MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
//    NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE
//    LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION
//    OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION
//    WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

#pragma once

#include <algorithm>
#include <cassert>
#include <iostream>
#include <span>
#include <variant>
#include <vector>

namespace XSUM {

struct XsumSmallAccumulator final {
  std::vector<int64_t> m_chunk;  // Chunks making up small accumulator
  int m_addsUntilPropagate;      // Number of remaining adds before carry
  int64_t m_Inf;                 // If non-zero, +Inf, -Inf, or NaN
  int64_t m_NaN;                 // If non-zero, a NaN value with payload
  size_t m_sizeCount;            // number of added values
  bool m_hasPosNumber;  // check if added values have at least one positive
                        // number

  XsumSmallAccumulator();
  explicit XsumSmallAccumulator(std::vector<int64_t>&& chunk,
                                const int addsUntilPropagate, const int64_t inf,
                                const int64_t nan, const size_t sizeCount,
                                const bool hasPosNumber);

  int carryPropagate();
  void addInfNan(int64_t ivalue);
  inline void add1NoCarry(double value);
  inline void incrementWhenValueAdded(double value);
};

struct XsumLargeAccumulator final {
  std::vector<uint64_t> m_chunk;       // Chunks making up large accumulator
  std::vector<int_least16_t> m_count;  // Counts of # adds remaining for chunks,
                                       // or -1 if not used yet or special
  std::vector<uint64_t> m_chunksUsed;  // Bits indicate chunks in use
  uint64_t m_usedUsed;                 // Bits indicate chunk_used entries not 0
  XsumSmallAccumulator m_sacc;         // The small accumulator to condense into

  XsumLargeAccumulator();

  void addLchunkToSmall(int_fast16_t ix);
  void largeAddValueInfNan(int_fast16_t ix, uint64_t uintv);
  void transferToSmall();
};

class XsumSmall final {
 public:
  XsumSmall();
  explicit XsumSmall(XsumSmallAccumulator sacc);
  ~XsumSmall() = default;

  void addv(const std::span<const double> vec);
  void add1(double value);
  double computeRound();
  size_t getSizeCount();
  XsumSmallAccumulator transferAccumulator();

 private:
  XsumSmallAccumulator m_sacc;
};

class XsumLarge final {
 public:
  XsumLarge();
  explicit XsumLarge(XsumSmall&& xsumsmall);
  ~XsumLarge() = default;

  void addv(const std::span<const double> vec);
  void add1(double value);
  double computeRound();

 private:
  XsumLargeAccumulator m_lacc;
};

class XsumAuto final {
 public:
  XsumAuto();
  ~XsumAuto();

  void addv(const std::span<const double> vec);
  void add1(double value);
  double computeRound();

 private:
  enum class XsumType : int16_t { XsumSmall, XsumLarge };
  XsumType m_xsumType;

  union XsumKind {
    XsumSmall m_xsmall;
    XsumLarge m_xlarge;

    XsumKind() {}
    ~XsumKind() {}
  } m_xsumKind;

  void transformToLarge();
};

}  // namespace XSUM

#endif  // V8_BUILTINS_MATH_XSUM_HELPER_H_
