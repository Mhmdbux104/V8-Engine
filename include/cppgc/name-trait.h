// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_NAME_TRAIT_H_
#define INCLUDE_CPPGC_NAME_TRAIT_H_

#include <stdio.h>

#include "cppgc/internal/logging.h"
#include "v8config.h"  // NOLINT(build/include_directory)

#if defined(V8_CC_GNU)
#define PRETTY_FUNCTION_VALUE __PRETTY_FUNCTION__
#elif defined(V8_CC_MSVC)
#define PRETTY_FUNCTION_VALUE __FUNCSIG__
#else
#define PRETTY_FUNCTION_VALUE nullptr
#endif

namespace cppgc {

class NameProvider {
 public:
  static constexpr bool HideInternalNames() {
#if CPPGC_SUPPORTS_OBJECT_NAMES
    return false;
#else   // !CPPGC_SUPPORTS_OBJECT_NAMES
    return true;
#endif  // !CPPGC_SUPPORTS_OBJECT_NAMES
  }

  virtual ~NameProvider() = default;

  virtual const char* GetName() const = 0;
};

struct HeapObjectName {
  const char* value;
  bool name_was_hidden;
};

template <typename T>
class NameTrait {
 public:
  static HeapObjectName GetName(const void* obj) {
    return GetNameFor(static_cast<const T*>(obj));
  }

 private:
  static HeapObjectName GetNameFor(const NameProvider* name_provider) {
    return {name_provider->GetName(), false};
  }

  static HeapObjectName GetNameFor(...) {
#if CPPGC_SUPPORTS_OBJECT_NAMES
    CPPGC_DCHECK(!NameProvider::HideInternalNames());
    static const char* leaky_class_name = nullptr;
    if (leaky_class_name) return {leaky_class_name, false};

    // Parsing string of structure:
    //    static HeapObjectName NameTrait<int>::GetNameFor(...) [T = int]
    // Note that this only works on clang or GCC builds.
    const char* pretty_name = PRETTY_FUNCTION_VALUE;
    if (!pretty_name) return {"<No name>", true};

    const std::string raw(pretty_name);
    const auto start_pos = raw.rfind("T = ") + 4;
    CPPGC_DCHECK(std::string::npos != start_pos);
    const auto len = raw.length() - start_pos - 1;
    const std::string name = raw.substr(start_pos, len).c_str();
    char* tmp = new char[name.length() + 1];
    int written = snprintf(tmp, name.length() + 1, "%s", name.c_str());
    CPPGC_DCHECK(static_cast<size_t>(written) == name.length());
    (void)written;
    leaky_class_name = tmp;
    return {leaky_class_name, false};
#else   // !CPPGC_SUPPORTS_OBJECT_NAMES
    return {"InternalNode", true};
#endif  // !CPPGC_SUPPORTS_OBJECT_NAMES
  }
};

namespace internal {
using NameCallback = HeapObjectName (*)(const void*);
}  // namespace internal
}  // namespace cppgc

#undef PRETTY_FUNCTION

#endif  // INCLUDE_CPPGC_NAME_TRAIT_H_
