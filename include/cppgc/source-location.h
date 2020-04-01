// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_SOURCE_LOCATION_H_
#define INCLUDE_CPPGC_SOURCE_LOCATION_H_

#include <string>

#include "include/v8config.h"

#if defined(__has_builtin)
#define CPPGC_SUPPORTS_LOCATION_BUILTINS                                 \
  (__has_builtin(__builtin_FUNCTION) && __has_builtin(__builtin_FILE) && \
   __has_builtin(__builtin_LINE))
#elif defined(V8_CC_GNU) && __GNUC__ >= 5
#define CPPGC_SUPPORTS_LOCATION_BUILTINS 1
#elif defined(V8_CC_INTEL) && __ICC >= 1800
#define CPPGC_SUPPORTS_LOCATION_BUILTINS 1
#else
#define CPPGC_SUPPORTS_LOCATION_BUILTINS 0
#endif

#if CPPGC_SUPPORTS_LOCATION_BUILTINS
#define CPPGC_FROM_HERE ::cppgc::SourceLocation::Current()
#else
#define CPPGC_FROM_HERE ::cppgc::SourceLocation(__func__, __FILE__, __LINE__)
#endif  // CPPGC_SUPPORTS_LOCATION_BUILTINS

namespace cppgc {

// Encapsulates source location. May be replaced with std::source_location with
// C++20.
class V8_EXPORT SourceLocation final {
 public:
#if CPPGC_SUPPORTS_LOCATION_BUILTINS
  static constexpr SourceLocation Current(
      const char* function = __builtin_FUNCTION(),
      const char* file = __builtin_FILE(), size_t line = __builtin_LINE()) {
    return SourceLocation(function, file, line);
  }
#else
  static constexpr SourceLocation Current() { return SourceLocation(); }
#endif

  constexpr SourceLocation() = default;
  constexpr SourceLocation(const char* function, const char* file, size_t line)
      : function_(function), file_(file), line_(line) {}

  constexpr const char* Function() const { return function_; }
  constexpr const char* FileName() const { return file_; }
  constexpr size_t Line() const { return line_; }

  std::string ToString() const;

 private:
  const char* function_ = nullptr;
  const char* file_ = nullptr;
  size_t line_ = 0u;
};

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_SOURCE_LOCATION_H_
