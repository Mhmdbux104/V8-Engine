// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <cstddef>
#include <optional>
#include <tuple>
#include <type_traits>
#include <variant>

#include "./fuzztest/internal/domains/domain_base.h"
#include "./fuzztest/internal/domains/serialization_helpers.h"
#include "./fuzztest/internal/meta.h"
#include "./fuzztest/internal/serialization.h"
#include "./fuzztest/internal/status.h"
#include "./fuzztest/internal/type_support.h"
#include "absl/random/bit_gen_ref.h"
#include "absl/random/distributions.h"
#include "test/unittests/fuzztest.h"

// ----------------------------------------------------------------------------
// A fork of the OneOfImpl code with some alterations in Init and Mutate.

namespace fuzztest::internal {

template <typename T>
class RecursionOfImpl
    : public domain_implementor::DomainBase<
          RecursionOfImpl<T>,
          value_type_t<std::tuple_element_t<0, std::tuple<T, T>>>,
          std::variant<corpus_type_t<T>, corpus_type_t<T>>> {
  struct RecursionScope {
    explicit RecursionScope(RecursionOfImpl* parent) : parent_(parent) {
      ++(*parent_->recursion_depth_);
    }
    ~RecursionScope() { --(*parent_->recursion_depth_); }
    RecursionOfImpl* parent_;
  };

 public:
  using typename RecursionOfImpl::DomainBase::corpus_type;
  using typename RecursionOfImpl::DomainBase::value_type;

  explicit RecursionOfImpl(const uint32_t& max_depth, T base_domain,
                           T recursive_domain)
      : domains_(std::make_tuple(std::move(base_domain),
                                 std::move(recursive_domain))),
        max_depth_(max_depth) {}

  // When the maximum recursion depth is reached, this switches to the base
  // case (index 0), otherwise just creates a recursive case (index 1).
  corpus_type Init(absl::BitGenRef prng) {
    RecursionScope scope(this);
    int index = *recursion_depth_ >= max_depth_ ? 0 : 1;
    return fuzztest::internal::Switch<kNumDomains>(index, [&](auto I) {
      return corpus_type(std::in_place_index<I>,
                         std::get<I>(domains_).Init(prng));
    });
  }

  // Mutation doesn't need to alter the choice, since the recursion depth
  // was already accounted for when the chosen corpus value was initialized.
  void Mutate(corpus_type& val, absl::BitGenRef prng, bool only_shrink) {
    RecursionScope scope(this);
    fuzztest::internal::Switch<kNumDomains>(val.index(), [&](auto I) {
      auto& domain = std::get<I>(domains_);
      domain.Mutate(std::get<I>(val), prng, only_shrink);
    });
  }

  // Same as OneOf.
  value_type GetValue(const corpus_type& v) const {
    return Switch<kNumDomains>(v.index(), [&](auto I) -> value_type {
      auto domain = std::get<I>(domains_);
      return domain.GetValue(std::get<I>(v));
    });
  }

  // Same as OneOf.
  std::optional<corpus_type> FromValue(const value_type& v) const {
    std::optional<corpus_type> res;
    const auto try_one_corpus = [&](auto I) {
      auto corpus_value = std::get<I>(domains_).FromValue(v);
      if (!corpus_value.has_value()) return false;

      const absl::Status valid =
          std::get<I>(domains_).ValidateCorpusValue(*corpus_value);
      if (!valid.ok()) return false;

      res.emplace(std::in_place_index<I>, *std::move(corpus_value));
      return true;
    };

    ApplyIndex<kNumDomains>([&](auto... I) {
      // Try them in order, break on first success.
      (try_one_corpus(I) || ...);
    });

    return res;
  }

  // Same as OneOf.
  auto GetPrinter() const { return OneOfPrinter<T, T>{domains_}; }

  // Same as OneOf.
  std::optional<corpus_type> ParseCorpus(const IRObject& obj) const {
    return ParseWithDomainVariant(domains_, obj);
  }

  // Same as OneOf.
  IRObject SerializeCorpus(const corpus_type& v) const {
    return SerializeWithDomainVariant(domains_, v);
  }

  // Same as OneOf.
  absl::Status ValidateCorpusValue(const corpus_type& corpus_value) const {
    return Switch<kNumDomains>(corpus_value.index(), [&](auto I) {
      const absl::Status s =
          std::get<I>(domains_).ValidateCorpusValue(std::get<I>(corpus_value));
      return Prefix(s, "Invalid value for OneOf() domain");
    });
  }

 private:
  static constexpr size_t kNumDomains = 2;
  std::tuple<T, T> domains_;
  uint32_t max_depth_;

  // Pointer to the stack depth, shared by all copy-constructed instances
  // of this domain.
  std::shared_ptr<uint32_t> recursion_depth_ = std::make_shared<uint32_t>(0);
};

}  // namespace fuzztest::internal

template <int&... ExplicitArgumentBarrier, typename T>
auto RecursionOf(const uint32_t& max_depth, T base_domain, T recursive_domain) {
  return fuzztest::internal::RecursionOfImpl<T>(
      max_depth, std::move(base_domain), std::move(recursive_domain));
}

// ----------------------------------------------------------------------------
// Examples
namespace {
using namespace fuzztest;

// ----------------------------------------------------------------------------
// Example 1 - binary tree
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
  Domain<Node*> null_domain = Just<Node*>(nullptr);
  Domain<Node*> recursive_domain = builder.Get<Node*>("node");

  // For complete binary trees, we just use the recursive domain exhaustively.
  Domain<Node*> choice_domain =
      complete ? recursive_domain : OneOf(null_domain, recursive_domain);

  if (limit) {
    choice_domain = RecursionOf(limit, null_domain, choice_domain);
  }

  auto struct_domain =
      StructOf<Node>(choice_domain, choice_domain, InRange(0, 9));
  auto node_ptr_domain =
      Map([](const Node& val) { return new Node(val); }, struct_domain);
  builder.Set<Node*>("node", node_ptr_domain);
  return std::move(builder).Finalize<Node*>("node");
}

void FuzzTree(Node* node) {
  std::cout << "************************************************" << std::endl;
  if (node != nullptr) node->print();
}

V8_FUZZ_TEST(IncompleteWithoutLimit, FuzzTree).WithDomains(ArbitaryNode());
V8_FUZZ_TEST(IncompleteWithLimit, FuzzTree).WithDomains(ArbitaryNode(false, 4));
V8_FUZZ_TEST(CompleteWithLimit, FuzzTree).WithDomains(ArbitaryNode(true, 4));

}  // namespace example1

// ----------------------------------------------------------------------------
// Example 2 - linked list - similar to above but simpler
namespace example2 {

struct Node {
  Node* next = nullptr;
  int size() { return next == nullptr ? 1 : next->size() + 1; }
};

auto ArbitaryNode(int limit = 0) {
  DomainBuilder builder;
  Domain<Node*> null_domain = Just<Node*>(nullptr);
  auto recursive_domain = builder.Get<Node*>("node");
  Domain<Node*> choice_domain = OneOf(null_domain, recursive_domain);

  if (limit) {
    choice_domain = RecursionOf(limit, null_domain, choice_domain);
  }

  auto node_ptr_domain =
      Map([](Node* in) { return new Node{in}; }, choice_domain);

  builder.Set<Node*>("node", node_ptr_domain);
  return std::move(builder).Finalize<Node*>("node");
}

void FuzzList(Node* node) {
  std::cout << "************************************************" << std::endl;
  std::cout << node->size() << std::endl;
}

V8_FUZZ_TEST(WithoutLimit, FuzzList).WithDomains(ArbitaryNode());
V8_FUZZ_TEST(WithLimit, FuzzList).WithDomains(ArbitaryNode(5));

}  // namespace example2

// ----------------------------------------------------------------------------
// Example 3 - recursive domains only - lots of recursive choices
namespace example3 {

#define R(num) \
  Map([](const int& n) { return n + num; }, builder.Get<int>("num"))

auto ArbitrarySum(int limit = 0) {
  DomainBuilder builder;
  Domain<int> base_domain = Just<int>(1);
  Domain<int> choice_domain =
      OneOf(base_domain, R(1), R(2), R(3), R(4), R(5), R(5), R(6), R(7), R(8),
            R(9), R(1), R(2), R(3), R(4), R(5), R(5), R(6), R(7), R(8), R(9));

  if (limit) {
    choice_domain = RecursionOf(limit, base_domain, choice_domain);
  }

  builder.Set<int>("num", choice_domain);
  return std::move(builder).Finalize<int>("num");
}

void FuzzNumbers(int number) {
  std::cout << "************************************************" << std::endl;
  std::cerr << number << std::endl;
}

V8_FUZZ_TEST(WithoutLimit, FuzzNumbers).WithDomains(ArbitrarySum());
V8_FUZZ_TEST(WithLimit, FuzzNumbers).WithDomains(ArbitrarySum(5));

}  // namespace example3
}  // namespace