#!/usr/bin/env python3

# Copyright 2023 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can
# be found in the LICENSE file.

import heapq
import os
import sys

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


class Cluster:

  def __init__(self):
    self.targets = []
    self.sample = 0
    self.size = 0

  def __init__(self, func, sa, si):
    self.targets = [func]
    self.sample = sa
    self.size = si


def funcBlockMap(file_path):
  function_map = {}
  block_map = {}
  f = open(file_path)
  caller_name = ""
  callee_name = ""
  block_id = "-1"
  line = f.readline()
  while line:
    if line.endswith(" call:\n"):
      if (caller_name != "" and block_map):
        function_map[caller_name] = block_map
      idx = line.find(" call:")
      caller_name = line[:idx]
      block_map = {}
    elif line.endswith(" block:\n"):
      idx = line.find(" block:")
      block_id = line[:idx]
    else:
      idx = line.find(" which id is ")
      if (idx == -1):
        print("error in line: ")
        print(line)
      callee_name = line[:idx]
      if (block_id not in block_map):
        block_map[block_id] = []
      block_map[block_id].append(callee_name)
    line = f.readline()
  if (caller_name != "" and block_map):
    function_map[caller_name] = block_map
  f.close()
  return function_map


def callCount(file_path, func_block_map):
  call_count = {}
  f = open(file_path)
  line = f.readline()
  while line:
    if line.startswith("block") and not line.startswith("block_hint"):
      splited = line.split()
      caller_name = splited[1]
      block_id = splited[2]
      bolck_count = splited[3]
      if caller_name not in call_count:
        call_count[caller_name] = {}
      if block_id == "0":
        call_count[caller_name]["callee_count"] = int(bolck_count)
      if caller_name in func_block_map and block_id in func_block_map[
          caller_name]:
        for func in func_block_map[caller_name][block_id]:
          if func in call_count[caller_name]:
            call_count[caller_name][func] += int(bolck_count)
          else:
            call_count[caller_name][func] = int(bolck_count)
    line = f.readline()
  f.close()
  return call_count


def getFuncSize(file_path):
  result = {}
  orgin_order = {}
  total_size = 0
  total_count = 0
  f = open(file_path)
  line = f.readline()
  while line:
    size_idx = line.find(" size is:")
    name_idx = line.find(" start at")
    func_name = line[:name_idx]
    func_size = int(line[size_idx + 10:])
    result[func_name] = func_size
    orgin_order[func_name] = total_count
    total_size += func_size
    total_count += 1
    line = f.readline()
  return result, orgin_order


def cmpf(e):
  return e[1]


def cleanGraph(call_count):
  for caller in list(call_count.keys()):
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


def print_builtins_order(name_order, index_order, output_file):
  try:
    with open(output_file, "w") as f:
      for i in range(len(name_order)):
        f.write("{} {}\n".format(name_order[i], index_order[i]))
  except IOError as e:
    print(f"Cannot read from {output_file}. {e.strerror}.")
    sys.exit(1)


def sorting_builtins(function_block_file, function_size_file, call_count_file,
                     output_file):
  if function_block_file == "" or function_size_file == "" or output_file == "":
    return
  sorted_funcs = []
  func_cluster_map = []
  clusters = []
  function_names = []
  func_block_map = funcBlockMap(function_block_file)
  call_count = callCount(call_count_file, func_block_map)
  function_size, index_map = getFuncSize(function_size_file)
  call_count = cleanGraph(call_count)

  i = 0
  for caller in call_count:
    clusters.append(
        Cluster(i, (call_count[caller]["callee_count"]) *
                function_size[caller] / 10000, function_size[caller]))
    func_cluster_map.append(i)
    sorted_funcs.append(i)
    function_names.append(caller)
    i += 1

  cluster_density = []
  for i in range(len(clusters)):
    density = clusters[i].sample / clusters[i].size
    cluster_density.append((i, density))
  ordered_func = sorted(cluster_density, key=cmpf, reverse=True)

  for i in ordered_func:
    func = function_names[i[0]]
    cluster = clusters[func_cluster_map[i[0]]]
    bestPred = -1
    bestProb = 0.0
    # could optimize data sturcture here to reduce complexity
    for j in range(len(function_names)):
      caller = function_names[j]
      if func in call_count[caller] and call_count[func]["callee_count"] != 0:
        if bestPred == -1 or call_count[caller][func] / call_count[func][
            "callee_count"] > bestProb:
          bestPred = j
          bestProb = call_count[caller][func] / call_count[func]["callee_count"]

    if bestProb < kMinArcProbability or bestPred == -1:
      continue

    predCluster = clusters[func_cluster_map[bestPred]]

    if predCluster == cluster:
      continue

    if predCluster.sample == 0 or predCluster.size == 0:
      continue

    if predCluster.size + cluster.size > kMaxClusterSize:
      continue

    new_density = (predCluster.sample + cluster.sample) / (
        predCluster.size + cluster.size)

    if predCluster.sample / predCluster.size > 8 * new_density:
      continue

    for k in cluster.targets:
      func_cluster_map[k] = bestPred
      predCluster.targets.append(k)
    predCluster.sample += cluster.sample
    predCluster.size += cluster.size
    cluster.size = 0
    cluster.sample = 0
    cluster.targets = []

  result = []
  for i in ordered_func:
    cur_cluster = clusters[func_cluster_map[i[0]]]
    if cur_cluster and cur_cluster.targets != [] and cur_cluster.targets[
        0] == i[0]:
      result.append(i)

  func_count = {}
  func_result = []
  index_result = []
  for func in tier0_functions:
    func_result.append(func)
    index_result.append(index_map[func])
    if func not in func_count:
      func_count[func] = 1
    else:
      os.abort()

  for i in result:
    for func in clusters[i[0]].targets:
      func_result.append(function_names[func])
      index_result.append(index_map[function_names[func]])
      if function_names[func] not in func_count:
        func_count[function_names[func]] = 1
      else:
        os.abort()

  origin_order = []
  for func in function_size:
    origin_order.append(func)
    if func not in func_result:
      func_result.append(func)
      index_result.append(index_map[func])
      if func not in func_count:
        func_count[func] = 1
      else:
        os.abort()

  print_builtins_order(func_result, index_result, output_file)

  origin_cost = getCallCost(origin_order, function_size, call_count)
  opt_cost = getCallCost(func_result, function_size, call_count)
  a = opt_cost / origin_cost
  print("Call distance reduction:", a)

  ori_count = pageCount(origin_order, function_size, call_count)
  opt_count = pageCount(func_result, function_size, call_count)
  b = opt_count / ori_count
  print("TLB pressure reduction:", b)
