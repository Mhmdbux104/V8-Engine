// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/utils/cfi-benchmark.h"

int dummy_verify_hash;

static void DummyHash(const unsigned char* data, size_t sz) {
  int hash = 0;
  for (size_t i = 0; i + 3 < sz; i += 4) {
    hash += *(const int*)&data[i];
  }
  dummy_verify_hash = hash;
}

void DummyVerify(const unsigned char* data, size_t sz) {
  for (int i = 0; i < dummy_hash_reps; i++) {
    DummyHash(data, sz);
  }
}
