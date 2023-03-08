#!/usr/bin/env python3

# Copyright 2023 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can
# be found in the LICENSE file.

import heapq
import os
import sys
import subprocess
import platform
from pathlib import Path

# This script was used to generate the order of builtins. The inputs
# were the builtin size, call graph and basic block execution count.
# There are 3 steps in this sorting algorithm:
# 1. Initializing cluster and sorting:
#    A cluster represents a group of functions. At the beginning, each
#    function was in an individual cluster, and we sort these clusters
#    by their density (which means how frequently this function was invoked).
#
# 2. Merge the best predecessor:
#    After step 1, we will get lots of clusters which may contain only
#    one function. According to this order, we traversal each function
#    and merge cluster with some conditions, like:
#      1) The most income call frequency.
#      2) Income probability bigger than a threshold, like 0.1
#      3) Merged cluster size couldn't bigger than a threshold, like
#         1 mb.
#      4) Predecessor cluster density couldn't bigger than new merged
#         cluster than N times, N is 8 now.
#
# 3. Sorting clusters:
#    After step 2, we obtain lots of clusters which comprise several
#    functions. We will finally sort these clusters by their density.

tier0_functions = ["DeoptimizationEntry_Eager", \
    "DeoptimizationEntry_Lazy",\
    "RecordWriteSaveFP",\
    "RecordWriteIgnoreFP",\
    "EphemeronKeyBarrierSaveFP",\
    "EphemeronKeyBarrierIgnoreFP",\
    "AdaptorWithBuiltinExitFrame",\
    "BaselineOutOfLinePrologue",\
    "CallFunction_ReceiverIsNotNullOrUndefined",\
    "BaselineLeaveFrame",\
    "CallFunction_ReceiverIsNullOrUndefined", \
]

kMinArcProbability = 0.1
kMaxClusterSize = 1048576

BUILTIN_CALL_CHAIN_MARKER = "builtin_call_chain"
BUILTIN_SIZE_MARKER = "builtin_size"
BUILTIN_ORDER_MARKER = "builtin_order"


class Cluster:

  def __init__(self, id, func, sa, si):
    self.id = id
    self.targets = [func]
    self.sample = sa
    self.size = si

  def merge(self, other, builtin_cluster_map):
    for merged_func in other.targets:
      builtin_cluster_map[merged_func] = self.id
      self.targets.append(merged_func)
    self.sample += other.sample
    self.size += other.size
    other.size = 0
    other.sample = 0
    other.targets = []


def CallGraphMap(static_file_path):
  call_graph_map = {}
  try:
    with open(static_file_path, "r") as f:
      for line in f.readlines():
        fields = line.split('\t')
        if fields[0] == BUILTIN_CALL_CHAIN_MARKER:
          caller_name = fields[1]
          block_id = fields[2]
          callee_name = fields[3]
          callee_id = fields[4]
          if caller_name not in call_graph_map:
            call_graph_map[caller_name] = {}
          if block_id not in call_graph_map[caller_name]:
            call_graph_map[caller_name][block_id] = []
          call_graph_map[caller_name][block_id].append(callee_name)
  except IOError as e:
    print(f"Cannot read from {static_file_path}. {e.strerror}.")
    sys.exit(1)
  return call_graph_map


def CallCount(profiling_file_path, call_graph):
  call_count = {}
  try:
    with open(profiling_file_path, "r") as f:
      for line in f.readlines():
        fields = line.split('\t')
        if fields[0] == "block":
          caller_name = fields[1]
          block_id = fields[2]
          count = float(fields[3])
          if caller_name not in call_count:
            call_count[caller_name] = {}
          if block_id == "0":
            call_count[caller_name]["callee_count"] = count
          if caller_name in call_graph and block_id in call_graph[caller_name]:
            for callee_name in call_graph[caller_name][block_id]:
              if callee_name in call_count[caller_name]:
                call_count[caller_name][callee_name] += count
              else:
                call_count[caller_name][callee_name] = count
  except IOError as e:
    print(f"Cannot read from {static_file_path}. {e.strerror}.")
    sys.exit(1)
  return call_count


def BuiltinSizeAndIndex(static_file_path):
  builtin_size = {}
  orgin_index = {}
  total_count = 0
  try:
    with open(static_file_path, "r") as f:
      for line in f.readlines():
        fields = line.split('\t')
        if fields[0] == BUILTIN_SIZE_MARKER:
          name = fields[1]
          size = int(fields[2])
          builtin_size[name] = size
          orgin_index[name] = total_count
          total_count += 1
  except IOError as e:
    print(f"Cannot read from {static_file_path}. {e.strerror}.")
    sys.exit(1)
  return builtin_size, orgin_index


def cmpf(e):
  return e[1]


def CleanUpGraph(call_count):
  for caller in list(call_count.keys()):
    # Do not sort the handler and tier0 functions.
    if caller in tier0_functions or caller.endswith("Handler"):
      call_count.pop(caller)
      continue
    for callee in call_count[caller]:
      if callee in tier0_functions or callee.endswith("Handler"):
        call_count[caller][callee] = 0
  return call_count


def getCallCost(function_order, function_size, call_count):
  function_offset = []
  function_index = {}
  total_offset = 0
  for func in function_order:
    function_index[func] = len(function_offset)
    function_offset.append(total_offset)
    total_offset += function_size[func]

  total_cost = 0
  for caller in call_count:
    for callee in call_count[caller]:
      if callee == "callee_count":
        continue
      caller_offset = function_offset[function_index[caller]]
      callee_offset = function_offset[function_index[callee]]
      call_distance = 0
      if caller_offset > callee_offset:
        call_distance = caller_offset - callee_offset + function_size[caller]
      else:
        call_distance = callee_offset - caller_offset - function_size[caller]
      total_cost += call_distance * call_count[caller][callee]
  return total_cost


def pageCount(order, function_size, call_graph):
  page_size = 4096
  function_offset = []
  function_index = {}
  min_heap = []
  total_offset = 0
  total_functions = 0
  pages = {}
  for func in order:
    function_index[func] = len(function_offset)
    function_offset.append(total_offset)
    total_offset += function_size[func]

  for caller in call_graph:
    if "callee_count" in call_graph[caller]:
      heapq.heappush(min_heap,
                     (-1 * call_graph[caller]["callee_count"], caller))
    else:
      heapq.heappush(min_heap, (0, caller))
    total_functions += 1

  for i in range(0, int(0.8 * total_functions)):
    f_name = heapq.heappop(min_heap)[1]
    f_size = function_size[f_name]
    f_index = function_index[f_name]
    f_offset = function_offset[f_index]
    aligned_page = int(f_offset / page_size)
    while aligned_page <= int((f_offset + f_size) / page_size):
      if aligned_page not in pages:
        pages[aligned_page] = 1
      aligned_page += 1

  return len(pages)


def write_builtins_order_to_output(name_order, index_order, output_file):
  try:
    with open(output_file, "a") as f:
      for i in range(len(name_order)):
        f.write("{},{},{}\n".format(BUILTIN_ORDER_MARKER, name_order[i],
                                    index_order[name_order[i]]))
  except IOError as e:
    print(f"Cannot write from {output_file}. {e.strerror}.")
    sys.exit(1)


def findBestPredecessor(func, call_count, builtin_cluster_map, clusters):
  bestPred = ""
  bestProb = 0.0

  for caller in call_count:
    if func in call_count[caller] and call_count[func]["callee_count"] != 0:
      if bestPred == -1 or call_count[caller][func] / call_count[func][
          "callee_count"] > bestProb:
        bestPred = caller
        bestProb = call_count[caller][func] / call_count[func]["callee_count"]

    if bestProb < kMinArcProbability or bestPred == -1:
      continue

    predClusterId = builtin_cluster_map[bestPred]
    curClusterId = builtin_cluster_map[func]
    predCluster = clusters[predClusterId]
    curCluster = clusters[curClusterId]

    if predClusterId == curClusterId:
      continue
    if predCluster.sample == 0 or predCluster.size == 0:
      continue
    if predCluster.size + curCluster.size > kMaxClusterSize:
      continue

    new_density = (predCluster.sample + curCluster.sample) / (
        predCluster.size + curCluster.size)
    if predCluster.sample / predCluster.size > 8 * new_density:
      continue

  return bestPred


def appendBuiltinsWithoutProfiling(builtin_results, builtin_size):
  builtin_visited_ = {}
  for builtin in builtin_results:
    assert (builtin not in builtin_visited_)
    builtin_visited_[builtin] = True
  for builtin in builtin_size:
    if builtin not in builtin_visited_:
      builtin_results.append(builtin)
      builtin_visited_[builtin] = True
  return builtin_results


def run(cmd, **kwargs):
  print(f"# CMD: {cmd} {kwargs}")
  return subprocess.run(cmd, **kwargs, check=True)


def build_d8_and_run_mksnapshot(path, gn_args, cpu):
  if not path.exists():
    path.mkdir(parents=True, exist_ok=True)
  with (path / "args.gn").open("w") as f:
    f.write(gn_args)
  run(["gn", "gen", path])
  run(["autoninja", "-C", path, "d8"])
  run([
      path / "mksnapshot",
      "--turbo_instruction_scheduling",
      "--target_arch={}".format(cpu),
      "--target_os={}".format(platform.system()),
      "--embedded_src={}/gen/embedded_log_static_data.S".format(path),
      "--turbo_log_builtins_static_data={}/tools/builtins-pgo/builtins.staticdata"
      .format(path.parent.parent)
  ])
  return (
      path.parent.parent /
      f"tools/builtins-pgo/builtins.staticdata").absolute()


def generate_static_data(v8_target_cpu=""):
  tools_pgo_dir = Path(__file__).parent
  v8_path = tools_pgo_dir.parent.parent
  if v8_target_cpu == "":
    if platform.machine() == "aarch64":
      v8_target_cpu = "arm64"
    else:
      v8_target_cpu = "x64"

  gn_args = f"""\
  is_debug = false
  v8_target_cpu = "{v8_target_cpu}"
  """

  build_dir = v8_path / f"out/{v8_target_cpu}.release.generate_builtin_static_data"
  return build_d8_and_run_mksnapshot(build_dir, gn_args, v8_target_cpu)

def delete_static_data():
  # shall we delete static data after we run this script?
  pass


def sort_builtins(call_count_file, output_file, cpu = ""):
  static_file_path = generate_static_data(cpu)
  builtin_cluster_map = {}
  clusters = []
  call_graph = CallGraphMap(static_file_path)
  call_count = CallCount(call_count_file, call_graph)
  call_count = CleanUpGraph(call_count)
  builtin_size, index_map = BuiltinSizeAndIndex(static_file_path)

  # Step 1: Initializing cluster and sorting:
  i = 0
  for caller in call_count:
    clusters.append(
        Cluster(i, caller, (call_count[caller]["callee_count"]) *
                builtin_size[caller] / 10000, builtin_size[caller]))
    builtin_cluster_map[caller] = i
    i += 1

  cluster_density = []
  for c in clusters:
    density = c.sample / c.size
    cluster_density.append((c.targets[0], density))
  ordered_clusters = sorted(cluster_density, key=cmpf, reverse=True)

  # Step 2: Merge the best predecessor
  for oc in ordered_clusters:
    func = oc[0]
    curCluster = clusters[builtin_cluster_map[func]]

    bestPred = findBestPredecessor(func, call_count, builtin_cluster_map,
                                   clusters)

    if bestPred != "":
      predCluster = clusters[builtin_cluster_map[bestPred]]
      predCluster.merge(curCluster, builtin_cluster_map)

  # Step 3: Sorting clusters again
  cluster_density = []
  for c in clusters:
    if c.sample == 0 or c.size == 0:
      continue
    density = c.sample / c.size
    cluster_density.append((c.id, density))
  ordered_clusters = sorted(cluster_density, key=cmpf, reverse=True)

  # Get the results and fillup builtins which don't have profiling
  func_result = []
  for func in tier0_functions:
    func_result.append(func)

  for oc in ordered_clusters:
    curClusterId = oc[0]
    curCluster = clusters[curClusterId]
    for func in curCluster.targets:
      func_result.append(func)

  func_result = appendBuiltinsWithoutProfiling(func_result, builtin_size)

  # Calculate the benefits for call distance and TLB
  origin_order = []
  for func in builtin_size:
    origin_order.append(func)

  write_builtins_order_to_output(func_result, index_map, output_file)

  origin_cost = getCallCost(origin_order, builtin_size, call_count)
  opt_cost = getCallCost(func_result, builtin_size, call_count)
  a = opt_cost / origin_cost
  print("Call distance reduction:", a)

  ori_count = pageCount(origin_order, builtin_size, call_count)
  opt_count = pageCount(func_result, builtin_size, call_count)
  b = opt_count / ori_count
  print("TLB pressure reduction:", b)
