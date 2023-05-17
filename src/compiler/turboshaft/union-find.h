// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_TURBOSHAFT_UNION_FIND_H_
#define V8_COMPILER_TURBOSHAFT_UNION_FIND_H_

#include <iostream>
#include <tuple>

#include "src/zone/zone-containers.h"
#include "src/zone/zone.h"

namespace v8::internal::compiler::turboshaft {

struct NoData {};

template <class Data>
static constexpr Data NoMergeFun(Data a, Data b) {
  return a;
}

template <class Data = NoData, typename MergeFun = decltype(NoMergeFun<Data>)>
class UnionFind {
 public:
  struct Set {
    Set* parent;
    int rank;
    Data data;
  };

  explicit UnionFind(Zone* zone, MergeFun& merge_fun = NoMergeFun)
      : sets_(zone), merge_fun_(merge_fun) {}

  Set* MakeSet(Data data = {}) {
    sets_.push_back({nullptr, 0, data});
    Set* res = sets_.back().parent = &sets_.back();
    return res;
  }

  void Union(Set* a, Set* b) {
    a = Find(a);
    b = Find(b);
    if (a == b) return;
    if (a->rank > b->rank) {
      b->parent = a;
      a->data = merge_fun_(a->data, b->data);
    } else if (a->rank == b->rank) {
      b->parent = a;
      a->data = merge_fun_(a->data, b->data);
      a->rank++;
    } else {
      DCHECK_LT(a->rank, b->rank);
      a->parent = b;
      b->data = merge_fun_(a->data, b->data);
    }
  }

  Set* Find(Set* s) {
    while (s != s->parent) {
      std::tie(s, s->parent) = std::make_tuple(s->parent, s->parent->parent);
    }
    return s;
  }

 private:
  ZoneDeque<Set> sets_;
  MergeFun& merge_fun_;
};

}  // namespace v8::internal::compiler::turboshaft

#endif  // V8_COMPILER_TURBOSHAFT_UNION_FIND_H_
