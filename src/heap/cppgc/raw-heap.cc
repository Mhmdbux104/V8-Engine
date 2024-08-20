// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/cppgc/raw-heap.h"

#include "src/heap/cppgc/heap-space.h"

namespace cppgc {
namespace internal {

// static
constexpr size_t RawHeap::kNumberOfRegularSpaces;

RawHeap::RawHeap(
    HeapBase* heap,
    const std::vector<std::unique_ptr<CustomSpaceBase>>& custom_spaces)
    : main_heap_(heap) {
  if (internal::SingleNormalSpaceFlag::Get()) {
    spaces_.push_back(std::make_unique<NormalPageSpace>(
        this, static_cast<size_t>(SingleNormalSpaceType::kNormal1), false));
    spaces_.push_back(std::make_unique<NormalPageSpace>(
        this, static_cast<size_t>(SingleNormalSpaceType::kNormalFinalizable1),
        false));
    spaces_.push_back(std::make_unique<LargePageSpace>(
        this, static_cast<size_t>(SingleNormalSpaceType::kLarge)));
    // With single normal space flag we don't use any compaction space, unless
    // there is one compactable.
    if (std::any_of(custom_spaces.begin(), custom_spaces.end(),
                    [](const auto& space) { return space->IsCompactable(); })) {
      spaces_.push_back(std::make_unique<NormalPageSpace>(
          this, static_cast<size_t>(SingleNormalSpaceType::kCompactable1),
          true));
    }
    std::transform(
        custom_spaces.begin(), custom_spaces.end(),
        std::back_inserter(is_provided_custom_space_compactible_),
        [](const auto& custom_space) { return custom_space->IsCompactable(); });
    return;
  }

  for (size_t i = 0; i < static_cast<size_t>(RegularSpaceType::kLarge); ++i) {
    spaces_.push_back(std::make_unique<NormalPageSpace>(this, i, false));
  }
  spaces_.push_back(std::make_unique<LargePageSpace>(
      this, static_cast<size_t>(RegularSpaceType::kLarge)));
  DCHECK_EQ(kNumberOfRegularSpaces, spaces_.size());
  for (size_t i = 0; i < custom_spaces.size(); i++) {
    spaces_.push_back(std::make_unique<NormalPageSpace>(
        this, kNumberOfRegularSpaces + i, custom_spaces[i]->IsCompactable()));
  }
}

RawHeap::~RawHeap() = default;

LargePageSpace& RawHeap::GetLargePageSpace() {
  if (internal::SingleNormalSpaceFlag::Get()) {
    return LargePageSpace::From(*Space(RawHeap::SingleNormalSpaceType::kLarge));
  }
  return LargePageSpace::From(*Space(RawHeap::RegularSpaceType::kLarge));
}

}  // namespace internal
}  // namespace cppgc
