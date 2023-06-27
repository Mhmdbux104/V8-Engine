// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_SNAPSHOT_SORT_BUILTINS_H_
#define V8_SNAPSHOT_SORT_BUILTINS_H_

#include <unordered_map>
#include <vector>

#include "src/builtins/builtins.h"
#include "src/common/globals.h"
#include "src/diagnostics/basic-block-profiler.h"

// This script was used to generate the order of builtins.
// The inputswere the builtin size, call graph and basic block execution count.
// There are 3 steps in this sorting algorithm:
// 1. Initializing cluster and sorting:
//  A cluster represents a group of functions. At the beginning, each
//  function was in an individual cluster, and we sort these clusters
//  by their density (which means how frequently this function was invoked).
//
// 2. Merge the best predecessor:
//  After step 1, we will get lots of clusters which may contain only
//  one function. According to this order, we traversal each function
//  and merge cluster with some conditions, like:
//   1) The most income call frequency.
//   2) Income probability bigger than a threshold, like 0.1
//   3) Merged cluster size couldn't bigger than a threshold, like 1 mb.
//   4) Predecessor cluster density couldn't bigger than new merged cluster than
//   N times, N is 8 now.
//
// 3. Sorting clusters:
//  After step 2, we obtain lots of clusters which comprise several functions.
//  We will finally sort these clusters by their density.

namespace v8 {
namespace internal {
// The first int is the call-count / caller-count, the second int is the
// call-count / callee-count, If the caller-count or callee-count is 0, we take
// -1 into this pair.
using Freq = std::pair<int32_t, int32_t>;
// The key is the callee builtin, the value is call frenquency in percent
// (mostly range in 0 ~ 100).
using CallFreq = std::unordered_map<i::Builtin, Freq>;
// The key is the caller builtin.
using CallGraph = std::unordered_map<i::Builtin, CallFreq>;
// The key is the builtin id, the value is density of builtin (range in 0 ~
// 10000).
using BuiltinDensityMap = std::unordered_map<i::Builtin, uint32_t>;
// The index is the builtin id, the value is size of builtin (in byte).
using BuiltinSize = std::vector<uint32_t>;
// The key is the builtin id, the value is the cluster id.
using BuiltinClusterMap = std::unordered_map<i::Builtin, uint32_t>;

class Cluster;

class BuiltinsSorter {
  const int32_t kMinArcProbabilityThreshold = 10;
  const uint32_t kMaxClusterSize = 1048576;
  const uint32_t kMaxDensityDecreaseThreshold = 8;

  const std::string kBuiltinCallBlockDensityMarker = "block_count";
  const std::string kBuiltinDensityMarker = "builtin_count";

  struct BuiltinDensitySlot {
    BuiltinDensitySlot(uint32_t density, i::Builtin builtin) {
      this->density_ = density;
      this->builtin_ = builtin;
    }

    uint32_t density_;
    i::Builtin builtin_;
  };

  struct ClusterDensitySlot {
    ClusterDensitySlot(uint32_t density, uint32_t cluster_id) {
      this->density_ = density;
      this->cluster_id_ = cluster_id;
    }

    uint32_t density_;
    uint32_t cluster_id_;
  };

 public:
  BuiltinsSorter();
  ~BuiltinsSorter();
  void InitializeCallGraph(const char* hints_file,
                           const std::vector<uint32_t>& size);
  void InitializeClusters();
  void MergeBestPredecessors();
  std::vector<i::Builtin> SortBuiltins(const char* hints_file,
                                       const std::vector<uint32_t>& size);
  std::vector<uint32_t> SortClusters();
  i::Builtin FindBestPredecessorOf(i::Builtin callee);

 private:
  std::vector<Cluster*> clusters_;
  // Pair of denstity of cluster and cluster pointer
  std::vector<BuiltinDensitySlot> builtin_density_order_;

  CallGraph call_graph_;

  BuiltinDensityMap builtin_density_map_;

  BuiltinSize builtin_size_;

  BuiltinClusterMap builtin_cluster_map_;

  friend class Cluster;
};

class Cluster {
 public:
  Cluster(uint32_t id, uint32_t sample, uint32_t size, i::Builtin target,
          BuiltinsSorter* sorter);
  void Merge(Cluster* other);
  uint64_t sample();

 private:
  uint32_t id_;
  // Max initialized sample as 10000
  uint32_t density_;
  // In byte
  uint32_t size_;
  std::vector<i::Builtin> targets_;
  BuiltinsSorter* sorter_;

  friend class BuiltinsSorter;
};

}  // namespace internal

}  // namespace v8

#endif  // V8_SNAPSHOT_SORT_BUILTINS_H_
