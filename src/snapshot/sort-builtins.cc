// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "sort-builtins.h"

#include <algorithm>
#include <fstream>

#include "src/snapshot/embedded/embedded-data-inl.h"
#include "src/snapshot/embedded/embedded-data.h"

namespace v8 {
namespace internal {

Cluster::Cluster(uint32_t id, uint32_t density, uint32_t size, Builtin target,
                 BuiltinsSorter* sorter)
    : id_(id), density_(density), size_(size), sorter_(sorter) {
  targets_.push_back(target);
  sorter_->builtin_cluster_map_[target] = id;
}

BuiltinsSorter::BuiltinsSorter() {}

BuiltinsSorter::~BuiltinsSorter() {
  for (Cluster* cls : clusters_) {
    delete cls;
  }
}

void Cluster::Merge(Cluster* other) {
  for (Builtin builtin : other->targets_) {
    targets_.push_back(builtin);
    sorter_->builtin_cluster_map_.emplace(builtin, id_);
  }
  density_ = static_cast<uint32_t>(
      ((static_cast<uint64_t>(density_) * size_) +
       (static_cast<uint64_t>(other->density_) * other->size_)) /
      (size_ + other->size_));
  size_ += other->size_;
  other->density_ = 0;
  other->size_ = 0;
}

uint64_t Cluster::sample() { return size_ * density_; }

void BuiltinsSorter::InitializeClusters() {
  for (uint32_t i = 0; i < static_cast<uint32_t>(builtin_size_.size()); i++) {
    Builtin id = static_cast<Builtin>(i);
    Cluster* cls =
        new Cluster(i, builtin_density_map_[id], builtin_size_[i], id, this);
    clusters_.push_back(cls);
    builtin_density_order_.push_back(
        BuiltinDensitySlot{builtin_density_map_[id], id});
  }

  std::sort(builtin_density_order_.begin(), builtin_density_order_.end(),
            [](const BuiltinDensitySlot& x, const BuiltinDensitySlot& y) {
              return x.density_ > y.density_;
            });
}

Builtin BuiltinsSorter::FindBestPredecessorOf(Builtin callee) {
  Builtin bestPred = Builtin::kNoBuiltinId;
  int32_t bestProb = 0;

  for (auto caller_it = call_graph_.begin(); caller_it != call_graph_.end();
       caller_it++) {
    Builtin caller = caller_it->first;
    if (caller_it->second.count(callee) > 0) {
      if (bestPred == Builtin::kNoBuiltinId ||
          caller_it->second[callee].second > bestProb) {
        bestPred = caller;
        bestProb = caller_it->second[callee].second;
      }
    }

    if (bestProb < kMinArcProbabilityThreshold ||
        bestPred == Builtin::kNoBuiltinId)
      continue;

    uint32_t predClsId = builtin_cluster_map_[bestPred];
    uint32_t succClsId = builtin_cluster_map_[callee];
    Cluster* predCls = clusters_[predClsId];
    Cluster* succCls = clusters_[succClsId];

    if (predClsId == succClsId) continue;
    if (predCls->density_ == 0 || predCls->size_ == 0) continue;
    if (predCls->size_ + succCls->size_ > kMaxClusterSize) continue;

    uint32_t new_density =
        static_cast<uint32_t>((predCls->sample() + succCls->sample()) /
                              (predCls->size_ + succCls->size_));

    if (predCls->density_ / kMaxDensityDecreaseThreshold > new_density)
      continue;
  }

  return bestPred;
}

void BuiltinsSorter::MergeBestPredecessors() {
  for (size_t i = 0; i < builtin_density_order_.size(); i++) {
    Builtin id = builtin_density_order_[i].builtin_;
    Cluster* succ_cluster = clusters_[builtin_cluster_map_[id]];

    Builtin bestPred = FindBestPredecessorOf(id);
    if (bestPred != Builtin::kNoBuiltinId) {
      Cluster* pred_cluster = clusters_[builtin_cluster_map_[bestPred]];
      pred_cluster->Merge(succ_cluster);
    }
  }
}

std::vector<uint32_t> BuiltinsSorter::SortClusters() {
  // first is the density, second is the cluster id
  std::vector<ClusterDensitySlot> clusters_density;

  for (size_t i = 0; i < clusters_.size(); i++) {
    clusters_density.push_back(
        ClusterDensitySlot{clusters_[i]->density_, clusters_[i]->id_});
  }

  std::sort(clusters_density.begin(), clusters_density.end(),
            [](const ClusterDensitySlot& x, const ClusterDensitySlot& y) {
              return x.density_ > y.density_;
            });

  std::vector<uint32_t> ordered_clusters;
  for (size_t i = 0; i < clusters_density.size(); i++) {
    if (clusters_density[i].cluster_id_ > 0)
      ordered_clusters.push_back(clusters_density[i].cluster_id_);
  }

  return ordered_clusters;
}

bool AddBuiltinIfNotExist(Builtin builtin, std::vector<Builtin>& order,
                          std::unordered_map<Builtin, bool>& builtin_pushed) {
  if (builtin_pushed.count(builtin) == 0) {
    order.push_back(builtin);
    builtin_pushed.emplace(builtin, true);
    return true;
  }
  return false;
}

void BuiltinsSorter::InitializeCallGraph(const char* hints_file,
                                         const std::vector<uint32_t>& size) {
  std::ifstream file(hints_file);
  CHECK_WITH_MSG(file.good(), "Can't read log file");

  BuiltinsStaticDataProfiler* profiler = BuiltinsStaticDataProfiler::Get();

  std::unordered_map<std::string, Builtin> name2id;
  for (Builtin i = Builtins::kFirst; i <= Builtins::kLast; ++i) {
    std::string name = Builtins::name(i);
    name2id.emplace(name, i);
    builtin_size_.push_back(size.at(static_cast<uint32_t>(i)));
  }

  for (std::string line; std::getline(file, line);) {
    std::string token;
    std::istringstream line_stream(line);
    // We must put lines start with kBuiltinDensityMarker before lines start
    // with kBuiltinCallBlockDensityMarker, because we have to density to
    // calculate call freq
    if (!std::getline(line_stream, token, ',')) continue;
    if (token == kBuiltinCallBlockDensityMarker) {
      // Any line starting with kBuiltinCallBlockDensityMarker is a execution
      // freq of block with call. The format is:
      //   literal kBuiltinCallBlockDensityMarker , caller , block ,
      //   normolized_density
      std::string caller_name;
      CHECK(std::getline(line_stream, caller_name, ','));
      Builtin caller_id = name2id[caller_name];

      char* end = nullptr;
      errno = 0;
      CHECK(std::getline(line_stream, token, ','));
      int32_t block_id = static_cast<int32_t>(strtoul(token.c_str(), &end, 0));
      CHECK(errno == 0 && end != token.c_str());

      CHECK(std::getline(line_stream, token, ','));
      int32_t normolized_density =
          static_cast<int32_t>(strtoul(token.c_str(), &end, 0));
      CHECK(errno == 0 && end != token.c_str());
      CHECK(line_stream.eof());

      BuiltinBlockCall* block_call = profiler->GetCallForBuiltin(caller_id);
      if (block_call) {
        int caller_freq = 0;
        int callee_freq = 0;
        int caller_density = 0;
        int callee_density = 0;

        CHECK(builtin_density_map_.count(caller_id));
        caller_density = builtin_density_map_.at(caller_id);

        // TODO(v8:13938): Remove the below if check when we just log
        // interesting block(contain call other builtins) execution count into
        // log file.
        if (block_call->count(block_id)) {
          // If the line of block density make sense(means it contain call to
          // other builtins in this block).
          for (const auto& callee_id : block_call->at(block_id)) {
            if (caller_density != 0) {
              caller_freq = normolized_density * 100 / caller_density;
            } else {
              // If the caller density was normolized as 0 but the block density
              // was not, we set caller freq as 100, otherwise it's 0.
              caller_freq = normolized_density ? 100 : 0;
            }

            if (builtin_density_map_.count(callee_id)) {
              callee_density = builtin_density_map_.at(callee_id);
              if (callee_density != 0) {
                callee_freq = normolized_density * 100 / callee_density;
              } else {
                // Same as caller freq when callee density exists but is 0.
                callee_freq = normolized_density ? 100 : 0;
              }

            } else {
              // If callee_density was not exist, it means the callee was not
              // compiled by TurboFan, we couldn't get the callee count, so we
              // set it as -1.
              callee_freq = -1;
            }

            Freq freq = Freq(caller_freq, callee_freq);
            if (call_graph_.count(caller_id) == 0) {
              call_graph_.emplace();
            }
            if (call_graph_[caller_id].count(callee_id) == 0) {
              call_graph_[caller_id].emplace();
            }

            call_graph_[caller_id][callee_id] = freq;
          }
        }
      }
      CHECK(line_stream.eof());
    } else if (token == kBuiltinDensityMarker) {
      // Any line starting with kBuiltinDensityMarker is a function hash record.
      // As defined by V8FileLogger::BuiltinHashEvent, the format is:
      //   literal kBuiltinDensityMarker , builtin_name , density
      std::string builtin_name;
      CHECK(std::getline(line_stream, builtin_name, ','));
      std::getline(line_stream, token, ',');
      CHECK(line_stream.eof());
      char* end = nullptr;
      int density = static_cast<int>(strtol(token.c_str(), &end, 0));
      CHECK(errno == 0 && end != token.c_str());

      Builtin builtin_id = name2id[builtin_name];
      builtin_density_map_.emplace(builtin_id, density);
    }
  }
}

std::vector<Builtin> BuiltinsSorter::SortBuiltins(
    const char* hints_file, const std::vector<uint32_t>& size) {
  InitializeCallGraph(hints_file, size);

  // Step 1: initialization
  InitializeClusters();

  // Step 2: Merge best predecessors
  MergeBestPredecessors();

  // Step 3: Sort clusters again
  std::vector<uint32_t> order_cluster = SortClusters();

  std::unordered_map<Builtin, bool> builtin_sorted;
  std::vector<Builtin> builtin_order;

  // For tier0 builtins
  for (Builtin i = Builtins::kFirst; i <= Builtins::kLastTier0; ++i) {
    AddBuiltinIfNotExist(i, builtin_order, builtin_sorted);
  }

  // For functions in the sorted cluster from step 3
  for (size_t i = 0; i < order_cluster.size(); i++) {
    Cluster* cls = clusters_[order_cluster[i]];
    for (size_t j = 0; j < cls->targets_.size(); j++) {
      Builtin builtin = cls->targets_[j];
      AddBuiltinIfNotExist(builtin, builtin_order, builtin_sorted);
    }
  }

  // For the redundant builtins
  for (Builtin i = Builtins::kFirst; i <= Builtins::kLast; ++i) {
    AddBuiltinIfNotExist(i, builtin_order, builtin_sorted);
  }

  return builtin_order;
}

}  // namespace internal
}  // namespace v8
