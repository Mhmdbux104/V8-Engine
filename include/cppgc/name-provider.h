// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_NAME_PROVIDER_H_
#define INCLUDE_CPPGC_NAME_PROVIDER_H_

#include "v8config.h"  // NOLINT(build/include_directory)

namespace cppgc {

/**
 * NameProvider allows for providing a human-readable name for garbage-collected
 * objects. If not used, Oilpan infers the name of an object from a C++ type on
 * the class hierarchy of the object. Note that this is not necessarily the type
 * of the actually instantiated object.
 */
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

  /**
   * Specifies a name for the garbage-collected object.
   *
   * @returns a human readable name for the object.
   */
  virtual const char* GetName() const = 0;
};

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_NAME_PROVIDER_H_
