// Copyright 2019 The Chromium Authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_CRDTP_SERIALIZABLE_H_
#define V8_CRDTP_SERIALIZABLE_H_

#include <cstdint>
#include <vector>
#include "export.h"

namespace v8_crdtp {
// =============================================================================
// Serializable - An object to be emitted as a sequence of bytes.
// =============================================================================

class Serializable {
 public:
  // The default implementation invokes AppendSerialized with an empty vector
  // and returns it; some subclasses may override and move out internal state
  // instead to avoid copying.
  virtual std::vector<uint8_t> TakeSerialized() &&;

  virtual void AppendSerialized(std::vector<uint8_t>* out) const = 0;

  // Converts the serialized output to JSON. This is intentionally not a virtual
  // method, because it's implemented in the Serializable class itself, to avoid
  // burdening all implementations of this interface with serialization support.
  std::vector<uint8_t> ToJSON() const;

  virtual ~Serializable() = default;
};
}  // namespace v8_crdtp

#endif  // V8_CRDTP_SERIALIZABLE_H_
