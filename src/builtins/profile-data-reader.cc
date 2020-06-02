// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/builtins/profile-data-reader.h"

#include <fstream>
#include <iostream>
#include <unordered_map>

#include "src/base/lazy-instance.h"
#include "src/flags/flags.h"

namespace v8 {
namespace internal {

namespace {

base::LeakyObject<std::unordered_map<std::string, std::vector<uint32_t>>> data;
bool initialized = false;

void EnsureInitProfileData() {
  if (initialized) return;
  initialized = true;
  const char* filename = FLAG_turbo_profiling_log_file;
  if (filename == nullptr) return;
  std::ifstream file(filename);
  CHECK_WITH_MSG(file.good(), "Can't read log file");
  for (std::string line; std::getline(file, line);) {
    std::string token;
    std::istringstream line_stream(line);
    if (!std::getline(line_stream, token, ',')) continue;
    // Any line starting with "block," is a block usage count. There can be
    // other stuff in the log file, which is skipped.
    if (token != "block") continue;
    // As defined by Logger::BasicBlockCounterEvent, the format of each record
    // is: literal "block" , builtin_name , block_id , usage_count
    std::string builtin_name;
    CHECK(std::getline(line_stream, builtin_name, ','));
    CHECK(std::getline(line_stream, token, ','));
    char* end = nullptr;
    uint32_t id = static_cast<uint32_t>(strtoul(token.c_str(), &end, 0));
    CHECK(errno == 0 && end != token.c_str());
    std::getline(line_stream, token, ',');
    CHECK(line_stream.eof());
    uint32_t count = static_cast<uint32_t>(strtoul(token.c_str(), &end, 0));
    CHECK(errno == 0 && end != token.c_str());
    std::vector<uint32_t>& counters = (*data.get())[builtin_name];
    if (counters.size() <= id) {
      counters.resize(id + 1);
    }
    // We allow concatenating data from several Isolates, so we might see the
    // same block multiple times. Just sum them all.
    counters[id] += count;
  }
  if (data.get()->size() == 0) {
    std::cout << "No basic block counters were found in log file.\n"
                 "Did you build with v8_enable_builtins_profiling=true\n"
                 "and run with --turbo-profiling-log-builtins?\n";
  }
}

}  // namespace

const std::vector<uint32_t>* TryReadProfileData(const char* name) {
  EnsureInitProfileData();
  auto it = data.get()->find(name);
  return it == data.get()->end() ? nullptr : &it->second;
}

}  // namespace internal
}  // namespace v8
