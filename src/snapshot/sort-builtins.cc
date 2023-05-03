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

Cluster::Cluster(uint32_t id, uint32_t density, uint32_t size,
                 i::Builtin target, BuiltinsSorter* sorter)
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
  for (i::Builtin builtin : other->targets_) {
    targets_.push_back(builtin);
    sorter_->builtin_cluster_map_.emplace(builtin, id_);
  }
  // fix bug here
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
    i::Builtin id = static_cast<i::Builtin>(i);
    Cluster* cls =
        new Cluster(i, builtin_density_[id], builtin_size_[i], id, this);
    clusters_.push_back(cls);
    builtin_density_order_.push_back(std::make_pair(builtin_density_[id], id));
    // PrintF("*************\n");
    // PrintF("Cluster: %u, density: %u, size: %u\n", i, cls->density_,
    // cls->size_);
  }

  std::sort(builtin_density_order_.begin(), builtin_density_order_.end(),
            [](const std::pair<uint32_t, i::Builtin>& x,
               const std::pair<uint32_t, i::Builtin>& y) {
              return x.first > y.first;
            });
}

i::Builtin BuiltinsSorter::FindBestPredecessorOf(i::Builtin callee) {
  i::Builtin bestPred = i::Builtin::kNoBuiltinId;
  int32_t bestProb = 0;

  for (auto caller_it = call_graph_.begin(); caller_it != call_graph_.end();
       caller_it++) {
    i::Builtin caller = caller_it->first;
    if (caller_it->second.count(callee) > 0) {
      if (bestPred == i::Builtin::kNoBuiltinId ||
          caller_it->second[callee].second > bestProb) {
        bestPred = caller;
        bestProb = caller_it->second[callee].second;
      }
    }

    if (bestProb < kMinArcProbabilityThreshold ||
        bestPred == i::Builtin::kNoBuiltinId)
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
  for (uint64_t i = 0; i < builtin_density_order_.size(); i++) {
    i::Builtin id = builtin_density_order_[i].second;
    Cluster* succ_cluster = clusters_[builtin_cluster_map_[id]];

    i::Builtin bestPred = FindBestPredecessorOf(id);
    if (bestPred != i::Builtin::kNoBuiltinId) {
      Cluster* pred_cluster = clusters_[builtin_cluster_map_[bestPred]];
      pred_cluster->Merge(succ_cluster);
    }
  }
}

std::vector<uint32_t> BuiltinsSorter::SortClusters() {
  // first is the density, second is the cluster id
  std::vector<std::pair<uint32_t, uint32_t>> clusters_density;

  for (uint64_t i = 0; i < clusters_.size(); i++) {
    clusters_density.push_back(
        std::make_pair(clusters_[i]->density_, clusters_[i]->id_));
  }

  std::sort(
      clusters_density.begin(), clusters_density.end(),
      [](const std::pair<uint32_t, uint32_t>& x,
         const std::pair<uint32_t, uint32_t>& y) { return x.first > y.first; });

  std::vector<uint32_t> ordered_clusters;
  for (uint64_t i = 0; i < clusters_density.size(); i++) {
    if (clusters_density[i].second > 0)
      ordered_clusters.push_back(clusters_density[i].second);
  }

  return ordered_clusters;
}

bool AddBuiltinIfNotExist(
    i::Builtin builtin, std::vector<i::Builtin>& order,
    std::unordered_map<i::Builtin, bool>& builtin_pushed) {
  if (builtin_pushed.count(builtin) == 0) {
    order.push_back(builtin);
    builtin_pushed.emplace(builtin, true);
    return true;
  }
  return false;
}

void BuiltinsSorter::InitializeCallGraph(const char* hints_file,
                                         std::vector<uint32_t>* size) {
  PrintF("%s\n", hints_file);
  std::ifstream file(hints_file);
  CHECK_WITH_MSG(file.good(), "Can't read log file");

  std::unordered_map<std::string, i::Builtin> name2id;
  for (i::Builtin i = i::Builtins::kFirst; i <= i::Builtins::kLast; ++i) {
    std::string name = i::Builtins::name(i);
    name2id.emplace(name, i);
    builtin_size_.push_back(size->at(static_cast<uint32_t>(i)));
  }

  for (std::string line; std::getline(file, line);) {
    std::string token;
    std::istringstream line_stream(line);
    if (!std::getline(line_stream, token, ',')) continue;
    if (token == kBuiltinCallMarker) {
      // Any line starting with kBlockHintMarker is a basic block branch hint.
      // The format is:
      //   literal kBuiltinCallMarker , caller , callee , caller freq , callee
      //   freq
      std::string caller_name;
      CHECK(std::getline(line_stream, caller_name, ','));
      // PrintF("%s\n", line_stream.str().c_str());
      // CHECK(std::getline(line_stream, token, ','));
      // PrintF("caller name: %s\n", caller_name.c_str());
      // PrintF("Token: %s\n", token.c_str());
      // PrintF("111\n");
      i::Builtin caller_id = name2id[caller_name];

      std::string callee_name;
      CHECK(std::getline(line_stream, callee_name, ','));
      // PrintF("%s\n", line_stream.str().c_str());
      // CHECK(std::getline(line_stream, token, ','));
      // PrintF("callee name: %s\n", callee_name.c_str());
      // PrintF("Token: %s\n", token.c_str());
      // PrintF("222\n");
      i::Builtin callee_id = name2id[callee_name];

      char* end = nullptr;
      errno = 0;
      CHECK(std::getline(line_stream, token, ','));
      int32_t caller_freq =
          static_cast<int32_t>(strtoul(token.c_str(), &end, 0));
      CHECK(errno == 0 && end != token.c_str());
      // PrintF("%s\n", line_stream.str().c_str());

      // PrintF("333\n");

      CHECK(std::getline(line_stream, token, ','));
      int32_t callee_freq =
          static_cast<int32_t>(strtoul(token.c_str(), &end, 0));
      CHECK(errno == 0 && end != token.c_str());
      // std::getline(line_stream, token, ',');
      CHECK(line_stream.eof());

      Freq freq = std::make_pair(caller_freq, callee_freq);
      if (call_graph_.count(caller_id) == 0) {
        call_graph_.emplace();
      }
      if (call_graph_[caller_id].count(callee_id) == 0) {
        call_graph_[caller_id].emplace();
      }
      call_graph_[caller_id][callee_id] = freq;

      CHECK(line_stream.eof());
    } else if (token == kBuiltinDensityMarker) {
      // Any line starting with kBuiltinDensityMarker is a function hash record.
      // As defined by V8FileLogger::BuiltinHashEvent, the format is:
      //   literal kBuiltinDensityMarker , builtin_name , density
      std::string builtin_name;
      CHECK(std::getline(line_stream, builtin_name, ','));
      std::getline(line_stream, token, ',');
      // PrintF("444\n");
      CHECK(line_stream.eof());
      char* end = nullptr;
      int density = static_cast<int>(strtol(token.c_str(), &end, 0));
      CHECK(errno == 0 && end != token.c_str());

      i::Builtin builtin_id = name2id[builtin_name];
      builtin_density_.emplace(builtin_id, density);
    }
  }
}

std::vector<i::Builtin> BuiltinsSorter::SortBuiltins(
    const char* hints_file, std::vector<uint32_t>* size) {
  InitializeCallGraph(hints_file, size);

  // Step 1: initialization
  InitializeClusters();

  // Step 2: Merge best predecessors
  MergeBestPredecessors();

  // Step 3: Sort clusters again
  std::vector<uint32_t> order_cluster = SortClusters();

  std::unordered_map<i::Builtin, bool> builtin_sorted;
  std::vector<i::Builtin> builtin_order;

  // For tier0 builtins
  for (i::Builtin i = i::Builtins::kFirst; i <= i::Builtins::kLastTier0; ++i) {
    AddBuiltinIfNotExist(i, builtin_order, builtin_sorted);
  }

  // For functions in the sorted cluster from step 3
  for (uint64_t i = 0; i < order_cluster.size(); i++) {
    Cluster* cls = clusters_[order_cluster[i]];
    PrintF("--------------------\n");
    PrintF("It's cluster: %lu, density: %u, size: %u\n", i, cls->density_,
           cls->size_);
    for (uint64_t j = 0; j < cls->targets_.size(); j++) {
      i::Builtin builtin = cls->targets_[j];
      PrintF("Builtin: %s, density is %d, size is %d\n",
             i::Builtins::name(builtin), builtin_density_[builtin],
             builtin_size_[static_cast<uint32_t>(builtin)]);
      AddBuiltinIfNotExist(builtin, builtin_order, builtin_sorted);
    }
    // PrintF("--------------------\n");
  }

  // For the redundant builtins
  for (i::Builtin i = i::Builtins::kFirst; i <= i::Builtins::kLast; ++i) {
    AddBuiltinIfNotExist(i, builtin_order, builtin_sorted);
  }

  return builtin_order;
}

}  // namespace internal
}  // namespace v8
