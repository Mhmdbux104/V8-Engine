// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_HEAP_REFERENCE_SUMMARIZER_H_
#define V8_HEAP_REFERENCE_SUMMARIZER_H_

#include <unordered_set>

#include "src/objects/heap-object.h"

namespace v8 {
namespace internal {

class Heap;
class WeakObjects;

struct ReferenceSummary {
  enum Type {
    kAll,
    kOnlyStrong,
  };

  // All objects which the chosen object has strong pointers to.
  std::unordered_set<HeapObject, Object::Hasher> strong_references;

  // All objects which the chosen object has weak pointers to, except for
  // those contained in strong_references. The values in ephemeron hash tables
  // are also included here, even though they aren't normal weak pointers.
  std::unordered_set<HeapObject, Object::Hasher> weak_references;
};

class ReferenceSummarizer {
 public:
  explicit ReferenceSummarizer(Heap* heap);
  ~ReferenceSummarizer();

  // Produces a set of objects referred to by the object. This function uses a
  // realistic marking visitor, so its results are likely to match real GC
  // behavior. Intended only for verification.
  ReferenceSummary SummarizeReferencesFrom(
      HeapObject obj,
      ReferenceSummary::Type type = ReferenceSummary::kAll) const;

 private:
  Heap* heap_;

  // The WeakObjects constructor is very slow in debug builds, so this allows
  // for reusing a single instance across all calls to
  // SummarizeReferencesFrom. It is cleaned at the end of each call.
  std::unique_ptr<WeakObjects> weak_objects_for_summarizing_references_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_HEAP_REFERENCE_SUMMARIZER_H_
