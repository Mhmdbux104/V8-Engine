// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_CPPGC_HEAP_STATISTICS_H_
#define INCLUDE_CPPGC_HEAP_STATISTICS_H_

#include <memory>
#include <string>
#include <vector>

namespace cppgc {

/**
 * `HeapStatistics` contains memory consumption and utilization statistics for a
 * cppgc heap. Brief statistics contain only the top-level allocated and used
 * memory statistics for the entire heap. Detailed statistics also contain a
 * break down per space and page, as well as freelist statistics and object type
 * histograms. Note that used memory reported by brief statistics and detailed
 * statistics might differ slightly.
 */
struct HeapStatistics final {
  enum DetailLevel : uint8_t {
    kBrief,
    kDetailed,
  };

  struct ObjectStatistics {
    size_t num_types = 0;
    std::vector<std::string> type_name;
    std::vector<size_t> type_count;
    std::vector<size_t> type_bytes;
  };

  struct PageStatistics {
    size_t allocated_size_bytes = 0;
    size_t used_size_bytes = 0;
  };

  struct FreeListStatistics {
    std::vector<size_t> bucket_size;
    std::vector<size_t> free_count;
    std::vector<size_t> free_size;
  };

  struct SpaceStatistics {
    std::string name;
    size_t allocated_size_bytes = 0;
    size_t used_size_bytes = 0;
    std::vector<PageStatistics> page_stats;
    FreeListStatistics free_list_stats;
    // Only filled when NameProvider::HideInternalNames() is false.
    ObjectStatistics object_stats;
  };

  size_t allocated_size_bytes = 0;
  size_t used_size_bytes = 0;
  DetailLevel detail_level;

  // Only filled when detail_level is kDetailed.
  std::vector<SpaceStatistics> space_stats;
};

}  // namespace cppgc

#endif  // INCLUDE_CPPGC_HEAP_STATISTICS_H_
