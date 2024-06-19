// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "src/base/utils/random-number-generator.h"
#include "src/base/vector.h"

// ----------------------------------------------------------------------------
// Small graph example with one compound and two leave nodes.

class Node {
 public:
  virtual const std::string to_string() const = 0;
};

// <name> = <val>;
class Variable : public Node {
 public:
  Variable(std::string name, int val) : name(name), val(val) {}

  const std::string to_string() const {
    std::stringstream s;
    s << name << " = " << val << "; ";
    return s.str();
  }

  std::string name;
  int val;
};

// <c> = <a> + <b>;
class Add : public Node {
 public:
  Add(std::string a, std::string b, std::string c) : a(a), b(b), c(c) {}

  const std::string to_string() const {
    std::stringstream s;
    s << c << " = " << a << " + " << b << "; ";
    return s.str();
  }

  std::string a;
  std::string b;
  std::string c;
};

// { <node>; <node>; ... }
class Scope : public Node {
 public:
  Scope(std::vector<Node*> nodes) : nodes(nodes) {}

  const std::string to_string() const {
    std::stringstream s;
    s << "{ ";
    for (auto node : nodes) {
      s << node->to_string();
    }
    s << "}; ";
    return s.str();
  }

  std::vector<Node*> nodes;
};

// ----------------------------------------------------------------------------
// C/P of DataRange from v8/src/wasm/fuzzing/random-module-generation.cc

class DataRange {
  // data_ is used for general random values for fuzzing.
  v8::base::Vector<const uint8_t> data_;
  // The RNG is used for generating random values (i32.consts etc.) for which
  // the quality of the input is less important.
  v8::base::RandomNumberGenerator rng_;

 public:
  explicit DataRange(v8::base::Vector<const uint8_t> data, int64_t seed = -1)
      : data_(data), rng_(seed == -1 ? get<int64_t>() : seed) {}
  DataRange(const DataRange&) = delete;
  DataRange& operator=(const DataRange&) = delete;

  // Don't accidentally pass DataRange by value. This will reuse bytes and might
  // lead to OOM because the end might not be reached.
  // Define move constructor and move assignment, disallow copy constructor and
  // copy assignment (below).
  DataRange(DataRange&& other) V8_NOEXCEPT : data_(other.data_),
                                             rng_(other.rng_) {
    other.data_ = {};
  }
  DataRange& operator=(DataRange&& other) V8_NOEXCEPT {
    data_ = other.data_;
    rng_ = other.rng_;
    other.data_ = {};
    return *this;
  }

  size_t size() const { return data_.size(); }

  DataRange split() {
    // As we might split many times, only use 2 bytes if the data size is large.
    uint16_t random_choice = data_.size() > std::numeric_limits<uint8_t>::max()
                                 ? get<uint16_t>()
                                 : get<uint8_t>();
    uint16_t num_bytes = random_choice % std::max(size_t{1}, data_.size());
    int64_t new_seed = rng_.initial_seed() ^ rng_.NextInt64();
    DataRange split(data_.SubVector(0, num_bytes), new_seed);
    data_ += num_bytes;
    return split;
  }

  template <typename T, size_t max_bytes = sizeof(T)>
  T getPseudoRandom() {
    static_assert(!std::is_same<T, bool>::value, "bool needs special handling");
    static_assert(max_bytes <= sizeof(T));
    // Special handling for signed integers: Calling getPseudoRandom<int32_t, 1>
    // () should be equal to getPseudoRandom<int8_t>(). (The NextBytes() below
    // does not achieve that due to depending on endianness and either never
    // generating negative values or filling in the highest significant bits
    // which would be unexpected).
    if constexpr (std::is_integral_v<T> && std::is_signed_v<T>) {
      switch (max_bytes) {
        case 1:
          return static_cast<int8_t>(getPseudoRandom<uint8_t>());
        case 2:
          return static_cast<int16_t>(getPseudoRandom<uint16_t>());
        case 4:
          return static_cast<int32_t>(getPseudoRandom<uint32_t>());
        default:
          return static_cast<T>(
              getPseudoRandom<std::make_unsigned_t<T>, max_bytes>());
      }
    }

    T result{};
    rng_.NextBytes(&result, max_bytes);
    return result;
  }

  template <typename T>
  T get() {
    // Bool needs special handling (see template specialization below).
    static_assert(!std::is_same<T, bool>::value, "bool needs special handling");

    // We want to support the case where we have less than sizeof(T) bytes
    // remaining in the slice. We'll just use what we have, so we get a bit of
    // randomness when there are still some bytes left. If size == 0, get<T>()
    // returns the type's value-initialized value.
    const size_t num_bytes = std::min(sizeof(T), data_.size());
    T result{};
    memcpy(&result, data_.begin(), num_bytes);
    data_ += num_bytes;
    return result;
  }
};

// Explicit specialization must be defined outside of class body.
template <>
bool DataRange::get() {
  // The general implementation above is not instantiable for bool, as that
  // would cause undefinied behaviour when memcpy'ing random bytes to the
  // bool. This can result in different observable side effects when invoking
  // get<bool> between debug and release version, which eventually makes the
  // code output different as well as raising various unrecoverable errors on
  // runtime.
  // Hence we specialize get<bool> to consume a full byte and use the least
  // significant bit only (0 == false, 1 == true).
  return get<uint8_t>() % 2;
}

// ----------------------------------------------------------------------------
// Fuzzer

std::string get_or_create_variable_name(DataRange* module_range,
                              std::vector<std::string>& known_vars) {
  if (known_vars.empty() ||
      (known_vars.size() < 5 && module_range->get<bool>())) {
    known_vars.emplace_back(
        std::string("v" + std::to_string(known_vars.size())));
  }
  uint8_t index = module_range->get<uint8_t>() % known_vars.size();
  return known_vars[index];
}

std::string get_variable_name(DataRange* module_range,
                              std::vector<std::string>& known_vars) {
  uint8_t index = module_range->get<uint8_t>() % known_vars.size();
  return known_vars[index];
}

Node* create_scope(DataRange* module_range, int max_depth, int n_nodes,
                   std::vector<std::string> known_vars) {
  // std::cout << "n_nodes " << n_nodes << " max_depth " << max_depth << " known_vars " << known_vars.size() << std::endl;
  std::vector<Node*> nodes;
  for (int i = 0; i < n_nodes; i++) {
    uint8_t node_type = module_range->get<uint8_t>() % 5;
    switch (node_type) {
      case 0: 
      case 1: {
        std::string name = get_or_create_variable_name(module_range, known_vars);
        nodes.emplace_back(
            new Variable(name, module_range->getPseudoRandom<int8_t>()));
        break;
      }
      case 2:
      case 3: {
        if (known_vars.empty()) break;
        std::string a = get_variable_name(module_range, known_vars);
        std::string b = get_variable_name(module_range, known_vars);
        std::string c = get_or_create_variable_name(module_range, known_vars);
        nodes.emplace_back(new Add(a, b, c));
        break;
      }
      case 4: {
        if (max_depth <= 0) break;
        uint8_t n_sub_nodes = module_range->get<uint8_t>() % 5;
        nodes.emplace_back(
            create_scope(module_range, max_depth - 1, n_sub_nodes, known_vars));
        break;
      }
    }
  }
  return new Scope(nodes);
}

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
  v8::base::Vector<const uint8_t> vec = {data, size};
  DataRange module_range(vec);
  int n_nodes = module_range.get<uint8_t>() % 20;
  int max_depth = module_range.get<uint8_t>() % 4;

  std::vector<std::string> known_vars;

  Node* root = create_scope(&module_range, max_depth, n_nodes, known_vars);
  std::cout << root->to_string() << std::endl;

  return 0;
}


int main(int argc, char** argv) {
  uint8_t* data = (unsigned char *) "chqbAsdflVGREWEGkskejkdjclskRTREhtewigjdslkjglksjdlgkWEGWEGsdlgksjdlgkjsSSWREGRHjglskdjglskdUIIUIjlksjgdguvhxvFKLAsdfgwgsdgSDFSDFWEFssdg";
  v8::base::Vector<const uint8_t> vec = {data, 128};
  DataRange module_range(vec);

  uint8_t input[32];
  for (int i=0; i< 32; i++) {
    input[i] = module_range.get<uint8_t>();
  }

  LLVMFuzzerTestOneInput(input, 32);

  for (int i=0; i< 32; i++) {
    input[i] = module_range.get<uint8_t>();
  }

  LLVMFuzzerTestOneInput(input, 32);

  for (int i=0; i< 32; i++) {
    input[i] = module_range.get<uint8_t>();
  }

  LLVMFuzzerTestOneInput(input, 32);
}