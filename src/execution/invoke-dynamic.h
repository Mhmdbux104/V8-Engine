// Copyright 2014 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
#ifndef V8_EXECUTION_INVOKE_DYNAMIC_H_
#define V8_EXECUTION_INVOKE_DYNAMIC_H_

#include <string>

#if defined WIN32 || defined _WIN32
#define DYNAMIC_LOAD_WIN
#elif defined(__APPLE__) && defined(__MACH__)
#define DYNAMIC_LOAD_MAC
#else
#define DYNAMIC_LOAD_LINUX
#endif

#define INVOKE_FUNCTION_NAME "invoke"

typedef int (*InvokeFunctionType)(const char*);

namespace v8 {
namespace internal {

class DynamicFunction {
 public:
  int initialize(const char* filepath);
  int invoke(const char* params);

 public:
  DynamicFunction();
  ~DynamicFunction();

 private:
  int  loadLibrary();
  void releaseLibary();
  int  getFunctionAddr();

 private:
  std::string file_path_;
  void* library_handle_;
  InvokeFunctionType invoke_function_;
};

}  // namespace internal
}  // namespace v8

#endif  // V8_EXECUTION_INVOKE_DYNAMIC_H_
