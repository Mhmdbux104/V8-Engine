// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.


#include <iostream>
#include <set>


#include "src/flags/flags.h"


namespace v8::internal {

// Define {v8_flags}, declared in flags.h.
FlagValues v8_flags;

class FlagProcessor {
 public:
  void ProcessImplications() {
#define FLAG_MODE_TRACK_IMPLICATIONS
#include "src/flags/flag-definitions.h"  // NOLINT(build/include)
#undef FLAG_MODE_TRACK_IMPLICATIONS
  }

  void PrintImplications() {
    for(auto impl : implications_) {
      std::cout << impl << std::endl;
    }
  }

private:
  template <class T>
  void TrackImplication(bool premise, const char* premise_name,
                        T conclusion, const char* conclusion_name) {

    std::ostringstream impl;
    impl << (premise ? "" : "!") << premise_name  <<  " -> " << (conclusion ? "" : "!") << conclusion_name;
    implications_.insert(impl.str());
  }

  std::set<std::string> implications_;
};



}


int main(int argc, char** argv) {
  v8::internal::FlagProcessor processor;
  processor.ProcessImplications();
  processor.PrintImplications();
  return 0;
}