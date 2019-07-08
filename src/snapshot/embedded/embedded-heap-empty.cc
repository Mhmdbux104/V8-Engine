// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Used for building without embedded heap data.

#include "src/snapshot/embedded/embedded-heap-file-writer.h"

#define EMPTY_DEFAULT(type, name, default) \
  extern "C" type const name;              \
  type const name = default;
EMBEDDED_HEAP_LABEL_LIST(EMPTY_DEFAULT)
#undef EMPTY_DEFAULT
