// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TEST_CCTEST_SETUP_ISOLATE_FOR_TESTS_H_
#define V8_TEST_CCTEST_SETUP_ISOLATE_FOR_TESTS_H_

#include "include/v8.h"
#include "src/common/globals.h"
#include "src/init/setup-isolate.h"
#include "src/utils/vector.h"

namespace v8 {
namespace internal {

// A convenience struct to simplify management of the blobs required to
// deserialize an isolate.
struct StartupBlobs {
  Vector<const byte> startup;
  Vector<const byte> read_only;

  void Dispose() {
    startup.Dispose();
    read_only.Dispose();
  }
};

class SetupIsolateDelegateForTests : public SetupIsolateDelegate {
 public:
  SetupIsolateDelegateForTests(
      bool create_heap_objects,
      std::function<void(Isolate*)> setup_builtins_callback = nullptr)
      : SetupIsolateDelegate(create_heap_objects),
        setup_builtins_callback_(setup_builtins_callback) {}
  ~SetupIsolateDelegateForTests() override = default;

  void SetupBuiltins(Isolate* isolate) override;

  bool SetupHeap(Heap* heap) override;

 private:
  // Custom logic to be invoked during SetupBuiltins.
  std::function<void(Isolate*)> setup_builtins_callback_;
};

// TestSerializer is used for testing isolate serialization.
class TestSerializer {
 public:
  static v8::Isolate* NewIsolateInitialized(
      std::function<void(Isolate*)> setup_builtins_callback = nullptr);

  static v8::Isolate* NewIsolateFromBlob(const StartupBlobs& blobs);

  // Wraps v8::Isolate::New, but with a test isolate under the hood.
  // Allows flexibility to bootstrap with or without snapshot even when
  // the production Isolate class has one or the other behavior baked in.
  static v8::Isolate* NewIsolate(
      const v8::Isolate::CreateParams& params,
      std::function<void(Isolate*)> setup_builtins_callback = nullptr);

 private:
  // Creates an Isolate instance configured for testing.
  static v8::Isolate* NewIsolate(
      bool with_serializer, bool generate_heap,
      std::function<void(Isolate*)> setup_builtins_callback = nullptr);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_TEST_CCTEST_SETUP_ISOLATE_FOR_TESTS_H_
