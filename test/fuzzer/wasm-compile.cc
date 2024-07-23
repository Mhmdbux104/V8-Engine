// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/base/vector.h"
#include "src/wasm/fuzzing/random-module-generation.h"
#include "src/zone/zone.h"
#include "test/fuzzer/fuzzer-support.h"
#include "test/fuzzer/wasm-fuzzer-common.h"
#include "test/unittests/fuzztest.h"
#include "./fuzztest/internal/domains/one_of_impl.h"

namespace v8::internal::wasm::fuzzing {

class WasmCompileMVPFuzzer : public WasmExecutionFuzzer {
  bool GenerateModule(Isolate* isolate, Zone* zone,
                      base::Vector<const uint8_t> data,
                      const std::shared_ptr<Generatooor>& gen,
                      ZoneBuffer* buffer) override {
    base::Vector<const uint8_t> wire_bytes =
        GenerateRandomWasmModule<WasmModuleGenerationOptions::kMVP>(zone, data,
                                                                    gen);
    buffer->write(wire_bytes.data(), wire_bytes.size());
    // Without SIMD expressions we are always able to produce a valid module.
    return true;
  }
};

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size,
                                      const std::shared_ptr<Generatooor>& gen) {
  constexpr bool require_valid = true;
  WasmCompileMVPFuzzer().FuzzWasmModule({data, size}, gen, require_valid);
  return 0;
}

template <typename T>
fuzztest::Domain<std::shared_ptr<T>> NonNullSharedPtrOf(
    fuzztest::Domain<T>&& constructor_domain) {
  return fuzztest::ReversibleMap(
      [](T&& arg) { return std::make_shared<T>(std::move(arg)); },
      [](std::shared_ptr<T> ptr) -> std::optional<std::tuple<T>> {
        return std::optional{std::tuple{*ptr}};
      },
      std::move(constructor_domain));
}

auto ArbitraryValueTypeGeneratooor() {
  return fuzztest::StructOf<ValueTypeGeneratooor>(
      fuzztest::Arbitrary<bool>(), fuzztest::Arbitrary<uint8_t>());
}

auto ArbitraryBodyGenGeneratooor() {
  return fuzztest::StructOf<BodyGenGeneratooor>();
}

auto ArbitraryFunctionSigGeneratooor(bool for_exception = false) {
  // constexpr int kMaxParameters = 15;
  auto params = fuzztest::VectorOf(NonNullSharedPtrOf<ValueTypeGeneratooor>(
                                       ArbitraryValueTypeGeneratooor()))
                    .WithMinSize(0)
                    .WithMaxSize(15);
  // constexpr int kMaxReturns = 15;
  auto returns = fuzztest::VectorOf(NonNullSharedPtrOf<ValueTypeGeneratooor>(
                                        ArbitraryValueTypeGeneratooor()))
                     .WithMinSize(0)
                     .WithMaxSize(15);
  if (for_exception) {
    returns = returns.WithSize(0);
  }
  return fuzztest::StructOf<FunctionSigGeneratooor>(params, returns);
}

auto ArbitraryExceptionGeneratooor() {
  return fuzztest::StructOf<ExceptionGeneratooor>(
      NonNullSharedPtrOf<FunctionSigGeneratooor>(
          ArbitraryFunctionSigGeneratooor(true)));
}

auto ArbitraryExceptionGeneratooors() {
  // kMaxExceptions = 4
  return fuzztest::VectorOf(NonNullSharedPtrOf<ExceptionGeneratooor>(
                                ArbitraryExceptionGeneratooor()))
      .WithMinSize(1)
      .WithMaxSize(4);
}

auto ArbitraryFunctionSigGeneratooors(int num_functions) {
  return fuzztest::VectorOf(NonNullSharedPtrOf<FunctionSigGeneratooor>(
                                ArbitraryFunctionSigGeneratooor(false)))
      .WithSize(num_functions);
}

auto ArbitraryBodyGenGeneratooors(int num_functions) {
  return fuzztest::VectorOf(NonNullSharedPtrOf<BodyGenGeneratooor>(
                                ArbitraryBodyGenGeneratooor()))
      .WithSize(num_functions);
}

auto ArbitraryGeneratooorWith(int num_functions) {
  // One sig less for fixed main function.
  return fuzztest::StructOf<Generatooor>(
      ArbitraryFunctionSigGeneratooors(num_functions - 1),
      ArbitraryBodyGenGeneratooors(num_functions),
      ArbitraryExceptionGeneratooors(), fuzztest::Just(num_functions));
}

auto ArbitraryGeneratooor() {
  // constexpr int kMaxFunctions = 4; includes fixed main function,
  // i.e. up to 3 random functions
  return fuzztest::FlatMap(ArbitraryGeneratooorWith, fuzztest::InRange(1, 4));
}

class WasmCompile {
 public:
  WasmCompile() {
    int argc = 0;
    char* argv = (char*)"";
    char** argv_ptr = &argv;
    v8_fuzzer::FuzzerSupport::InitializeFuzzerSupport(&argc, &argv_ptr);
  }
  void Fuzz(const std::string& input, const std::shared_ptr<Generatooor>& gen) {
    CHECK_EQ(0, LLVMFuzzerTestOneInput((unsigned char*)input.c_str(),
                                       input.size(), gen));
  }
};
/*
V8_FUZZ_TEST_F(WasmCompile, Fuzz)
    .WithDomains(fuzztest::String(),
                 NonNullSharedPtrOf<Generatooor>(ArbitraryGeneratooor()));
*/


//-----------------------------------------------------------------------------------------------------------


template <typename... Inner>
class RecursionHelperImpl
    : public fuzztest::internal::OneOfImpl<Inner...> {

  struct RecursionScope {
    explicit RecursionScope(RecursionHelperImpl* helper) : helper_(helper) {
      ++helper_->recursion_depth_;
    }
    ~RecursionScope() {
      --helper_->recursion_depth_;
    }
    RecursionHelperImpl* helper_;
  };

 public:
  using base = fuzztest::internal::OneOfImpl<Inner...>;
  using typename base::corpus_type;

  explicit RecursionHelperImpl(const uint32_t& max_depth, Inner... domains) : base(domains...), max_depth_(max_depth) {}

  corpus_type Init(absl::BitGenRef prng) {
         std::cerr << "ooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooo"  << std::endl;
    RecursionScope scope(this);
    if (recursion_depth_ > max_depth_) {
      return fuzztest::internal::Switch<base::kNumDomains>(
        0, [&](auto I) {
          return corpus_type(std::in_place_index<I>,
                             std::get<I>(this->domains_).Init(prng));
        });
    }
    return base::Init(prng);
  }

  void Mutate(corpus_type& val, absl::BitGenRef prng, bool only_shrink) {
         std::cerr << "ooooooooooooooooooooooooooooooooooooooooooooooooooooooooooooo"  << std::endl;
    RecursionScope scope(this);
    base::Mutate(val, prng, only_shrink);
  }
private:
  uint32_t max_depth_;
  uint32_t recursion_depth_ = 0;
};

template <int&... ExplicitArgumentBarrier, typename Inner1, typename Inner2>
auto RecursionHelper(const uint32_t& max_depth, Inner1 base_domain, Inner2 recursive_domain) {
  return RecursionHelperImpl<Inner1, Inner2>(max_depth, std::move(base_domain), std::move(recursive_domain));
}

struct Node {
  std::shared_ptr<Node> left;
  std::shared_ptr<Node> right;
  int value;

  void print(const int depth = 0) {
    for (int i = 0; i < depth; i++) {
      std::cerr << " ";
    }
    std::cerr << "-> " << value << std::endl;
    if (left != nullptr) left->print(depth + 1);
    if (right != nullptr) right->print(depth + 1);
  }
};

auto ArbitaryNode() {
  fuzztest::DomainBuilder builder;
  fuzztest::Domain<std::shared_ptr<Node>> null_domain = fuzztest::Just<std::shared_ptr<Node>>(nullptr);
  auto recursive_domain = builder.Get<std::shared_ptr<Node>>("node");
  auto choice_domain = RecursionHelper(4, null_domain, recursive_domain);

  builder.Set<std::shared_ptr<Node>>("node", NonNullSharedPtrOf<Node>(
      fuzztest::StructOf<Node>(choice_domain,
                               choice_domain,
                               fuzztest::Arbitrary<int>())));
  return std::move(builder).Finalize<std::shared_ptr<Node>>("node");
}


void Fuzz2(std::shared_ptr<Node> root) {
  std::cerr << "******************************************************" << std::endl;
  root->print();
}

V8_FUZZ_TEST(Meh, Fuzz2).WithDomains(ArbitaryNode());

struct Node2 {
  Node2* next = nullptr;
  int num() {
    if (next == nullptr) return 0;
    return next->num() + 1;
  }
};

auto ArbitaryNode2() {
  fuzztest::DomainBuilder builder;
  fuzztest::Domain<Node2*> null_domain = fuzztest::Just<Node2*>(nullptr);
  auto recursive_domain = builder.Get<Node2*>("node");
  auto choice_domain = RecursionHelper(4, null_domain, recursive_domain);

  builder.Set<Node2*>("node", fuzztest::Map([](Node2* in) { return new Node2{in}; }, choice_domain));
  return std::move(builder).Finalize<Node2*>("node");
}

void Fuzz3(Node2* root) {
  std::cerr << "******************************************************" << std::endl;
  std::cerr << "--- " << root->num() << std::endl;
}

V8_FUZZ_TEST(Meh, Fuzz3).WithDomains(ArbitaryNode2());

auto ArbitrarySum() {
  fuzztest::DomainBuilder builder;
  fuzztest::Domain<int> base_domain = fuzztest::Just<int>(0);
  auto recursive_domain = fuzztest::Map(
    [](int num){ return num + 1; }, builder.Get<int>("num"));
  auto choice_domain = RecursionHelper(32, base_domain, recursive_domain);

  builder.Set<int>("num", choice_domain);
  return std::move(builder).Finalize<int>("num");
}

void Fuzz4(int number) {
  std::cerr << "**************************************************************************" << std::endl;
  std::cerr << number << std::endl;
}

V8_FUZZ_TEST(Meh, Fuzz4).WithDomains(ArbitrarySum());

auto VeryArbitrarySum() {
  auto s1 = ArbitrarySum();
  return fuzztest::Map(
    [](std::pair<int, int> nums){ return nums.first + nums.second; }, fuzztest::PairOf(s1, s1));
}

void Fuzz5(int number) {
  std::cerr << "**************************************************************************" << std::endl;
  std::cerr << number << std::endl;
}

V8_FUZZ_TEST(Meh, Fuzz5).WithDomains(VeryArbitrarySum());

}  // namespace v8::internal::wasm::fuzzing
