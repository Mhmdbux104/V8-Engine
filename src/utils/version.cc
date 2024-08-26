// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/utils/version.h"

#include <sstream>

#include "include/v8-version-string.h"
#include "include/v8-version.h"
#include "src/base/strings.h"

// Define SONAME to have the build system put a specific SONAME into the
// shared library instead the generic SONAME generated from the V8 version
// number. This define is mainly used by the build system script.
#define SONAME ""

namespace v8 {
namespace internal {

std::vector<int> initParts() {
  std::vector<int> result;
  char sep = '.';
  std::string token;
  std::stringstream vs(V8_VERSION_STRING);
  while (std::getline(vs, token, sep)) {
    result.push_back(std::stoi(token));
  }
  return result;
}

[[clang::always_destroy]] std::vector<int> Version::parts_ = initParts();
const char* Version::embedder_ = V8_EMBEDDER_STRING;
bool Version::candidate_ = (V8_IS_CANDIDATE_VERSION != 0);
const char* Version::soname_ = SONAME;
const char* Version::version_string_ = V8_VERSION_STRING;

// Calculate the V8 version string.
void Version::GetString(base::Vector<char> str) {
  const char* candidate = IsCandidate() ? " (candidate)" : "";
  base::SNPrintF(str, "%s%s%s", version_string_, GetEmbedder(), candidate);
}

// Calculate the SONAME for the V8 shared library.
void Version::GetSONAME(base::Vector<char> str) {
  if (soname_ == nullptr || *soname_ == '\0') {
    // Generate generic SONAME if no specific SONAME is defined.
    const char* candidate = IsCandidate() ? "-candidate" : "";
    SNPrintF(str, "libv8-%s%s%s.so", version_string_, GetEmbedder(), candidate);
  } else {
    // Use specific SONAME.
    SNPrintF(str, "%s", soname_);
  }
}

#undef SONAME

}  // namespace internal
}  // namespace v8
