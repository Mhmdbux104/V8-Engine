// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "./fuzztest/internal/domains/one_of_impl.h"
#include "test/unittests/fuzztest.h"

template <typename BaseDomain, typename RecursiveDomain>
class RecursionOfImpl
    : public fuzztest::internal::OneOfImpl<BaseDomain, RecursiveDomain> {

  struct RecursionScope {
    explicit RecursionScope(RecursionOfImpl* parent) : parent_(parent) {
      ++parent_->recursion_depth_;
      std::cerr << "----> rec " << " " << parent_->recursion_depth_ << std::endl;
    }
    ~RecursionScope() {
      std::cerr << "<---- rec " << " " << parent_->recursion_depth_ << std::endl;
      --parent_->recursion_depth_;
    }
    RecursionOfImpl* parent_;
  };

 public:
  using base = fuzztest::internal::OneOfImpl<BaseDomain, RecursiveDomain>;
  using typename base::corpus_type;

  explicit RecursionOfImpl(const uint32_t& max_depth, BaseDomain base_domain,
                           RecursiveDomain recursive_domain)
      : base(base_domain, recursive_domain), max_depth_(max_depth) {
         std::cerr << "gggggggggggggggggggggggggggggggggggggggggggggggggggggggg"  << std::endl;
         std::cerr << "gggggggggggggggggggggggggggggggggggggggggggggggggggggggg"  << std::endl;
         std::cerr << "gggggggggggggggggggggggggggggggggggggggggggggggggggggggg"  << std::endl;
         std::cerr << "gggggggggggggggggggggggggggggggggggggggggggggggggggggggg"  << std::endl;
         std::cerr << "gggggggggggggggggggggggggggggggggggggggggggggggggggggggg"  << std::endl;
      }

  corpus_type Init(absl::BitGenRef prng) {
         std::cerr << "ooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooo"  << std::endl;
    RecursionScope scope(this);
    int index = recursion_depth_ > max_depth_ ? 0 : 1;
    return fuzztest::internal::Switch<base::kNumDomains>(index, [&](auto I) {
      return corpus_type(std::in_place_index<I>,
                         std::get<I>(this->domains_).Init(prng));
    });
  }

  void Mutate(corpus_type& val, absl::BitGenRef prng, bool only_shrink) {
         std::cerr << "ooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooo"  << std::endl;
    RecursionScope scope(this);
    fuzztest::internal::Switch<base::kNumDomains>(val.index(), [&](auto I) {
      auto& domain = std::get<I>(this->domains_);
      domain.Mutate(std::get<I>(val), prng, only_shrink);
    });
  }

 private:
  uint32_t max_depth_;
  uint32_t recursion_depth_ = 0;
};

template <int&... ExplicitArgumentBarrier, typename BaseDomain,
          typename RecursiveDomain>
auto RecursionOf(const uint32_t& max_depth, BaseDomain base_domain,
                 RecursiveDomain recursive_domain) {
  return RecursionOfImpl<BaseDomain, RecursiveDomain>(
      max_depth, std::move(base_domain), std::move(recursive_domain));
}

namespace {
using namespace fuzztest;

// ----------------------------------------------------------------------------
// Example 1 - tree structure
namespace example1 {

struct Node {
  Node* left;
  Node* right;
  int value;

  void print(const int depth = 0) {
    for (int i = 0; i < depth; i++) {
      std::cout << " ";
    }
    std::cout << "-> " << value << std::endl;
    if (left != nullptr) left->print(depth + 1);
    if (right != nullptr) right->print(depth + 1);
  }
};

auto ArbitaryNode(bool complete = false, int limit = 0) {
  DomainBuilder builder;
  auto null_domain = Just<Node*>(nullptr);
  auto recursive_domain = builder.Get<Node*>("node");

  Domain<Node*> choice_domain = RecursionOf(limit, null_domain, OneOf(complete ? recursive_domain : OneOf(null_domain, recursive_domain)));

  //if (limit) {
  //  std::cerr << "limit " << limit << std::endl;
  //  choice_domain = RecursionOf(limit, null_domain, choice_domain);
 // }
  auto struct_domain =
      StructOf<Node>(choice_domain, choice_domain, InRange(0, 9));
  auto node_ptr_domain =
      Map([](const Node&& val) { return new Node(val); }, struct_domain);
  builder.Set<Node*>("node", node_ptr_domain);
  return std::move(builder).Finalize<Node*>("node");
}

void FuzzTree(Node* node) {
  std::cout << "************************************************" << std::endl;
  if (node != nullptr) node->print();
}

V8_FUZZ_TEST(IncompleteWithoutLimit, FuzzTree).WithDomains(ArbitaryNode());

V8_FUZZ_TEST(IncompleteWithLimit, FuzzTree).WithDomains(ArbitaryNode(false, 8));
V8_FUZZ_TEST(CompleteWithLimit, FuzzTree).WithDomains(ArbitaryNode(true, 8));

}  // namespace example1

// ----------------------------------------------------------------------------
// Example 2 - linked list
namespace example2 {

struct Node {
  Node* next = nullptr;
  int size() { return next == nullptr ? 1 : next->size() + 1; }
};

auto ArbitaryNode() {
  DomainBuilder builder;
  Domain<Node*> null_domain = Just<Node*>(nullptr);
  auto recursive_domain = builder.Get<Node*>("node");
  // auto choice_domain = RecursionHelper(4, null_domain, recursive_domain);
  auto choice_domain = OneOf(null_domain, recursive_domain);
  auto node_ptr_domain =
      Map([](Node* in) { return new Node{in}; }, choice_domain);

  builder.Set<Node*>("node", node_ptr_domain);
  return std::move(builder).Finalize<Node*>("node");
}

void FuzzList(Node* node) {
  std::cout << "************************************************" << std::endl;
  std::cout << node->size() << std::endl;
}

V8_FUZZ_TEST(Examples, FuzzList).WithDomains(ArbitaryNode());

}  // namespace example2

// ----------------------------------------------------------------------------
// Example 3 - recursive domains only - lots of recursive options
namespace example3 {

#define R(num) \
  Map([](const int& n) { return n + num; }, builder.Get<int>("num"))

auto ArbitrarySum() {
  DomainBuilder builder;
  Domain<int> base_domain = Just<int>(1);

  // auto choice_domain = RecursionHelper(32, base_domain, recursive_domain);
  auto choice_domain =
      OneOf(base_domain, R(1), R(2), R(3), R(4), R(5), R(5), R(6), R(7), R(8),
            R(9), R(1), R(2), R(3), R(4), R(5), R(5), R(6), R(7), R(8), R(9));
  builder.Set<int>("num", choice_domain);
  return std::move(builder).Finalize<int>("num");
}

void FuzzNumbers(int number) {
  std::cout << "************************************************" << std::endl;
  std::cerr << number << std::endl;
}

V8_FUZZ_TEST(Examples, FuzzNumbers).WithDomains(ArbitrarySum());

}  // namespace example3
}  // namespace