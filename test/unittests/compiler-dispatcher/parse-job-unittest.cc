// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <memory>

#include "include/v8.h"
#include "src/api.h"
#include "src/compiler-dispatcher/compiler-dispatcher-job.h"
#include "src/compiler-dispatcher/compiler-dispatcher-tracer.h"
#include "src/compiler-dispatcher/parse-job.h"
#include "src/flags.h"
#include "src/isolate-inl.h"
#include "src/parsing/parse-info.h"
#include "src/v8.h"
#include "test/unittests/test-helpers.h"
#include "test/unittests/test-utils.h"
#include "testing/gtest/include/gtest/gtest.h"

namespace v8 {
namespace internal {

class ParseJobTest : public TestWithContext {
 public:
  ParseJobTest() : tracer_(i_isolate()) {}
  ~ParseJobTest() override {}

  CompilerDispatcherTracer* tracer() { return &tracer_; }

  static void SetUpTestCase() {
    CHECK_NULL(save_flags_);
    save_flags_ = new SaveFlags();
    FLAG_stress_fullcodegen = false;
    TestWithContext::SetUpTestCase();
  }

  static void TearDownTestCase() {
    TestWithContext::TearDownTestCase();
    CHECK_NOT_NULL(save_flags_);
    delete save_flags_;
    save_flags_ = nullptr;
  }

  static ParseJob::Status GetStatus(ParseJob* job) { return job->status(); }

  static ParseJob::Status GetStatus(const std::unique_ptr<ParseJob>& job) {
    return GetStatus(job.get());
  }

 private:
  CompilerDispatcherTracer tracer_;
  static SaveFlags* save_flags_;

  DISALLOW_COPY_AND_ASSIGN(ParseJobTest);
};

SaveFlags* ParseJobTest::save_flags_ = nullptr;

namespace {

const char test_script[] = "(x) { x*x; }";

}  // namespace

#define ASSERT_JOB_STATUS(STATUS, JOB) ASSERT_EQ(STATUS, GetStatus(JOB))

TEST_F(ParseJobTest, Construct) {
  std::unique_ptr<test::FinishCallback> callback(new test::FinishCallback());
  std::unique_ptr<test::ScriptResource> resource(
      new test::ScriptResource(test_script, strlen(test_script)));
  std::unique_ptr<ParseJob> job(
      new ParseJob(tracer(), FLAG_stack_size,
                   test::CreateSource(i_isolate(), resource.get()), 0,
                   static_cast<int>(resource->length()), SLOPPY, 1, false,
                   false, false, i_isolate()->heap()->HashSeed(),
                   i_isolate()->allocator(), ScriptCompiler::kNoCompileOptions,
                   i_isolate()->ast_string_constants(), callback.get()));
}

TEST_F(ParseJobTest, StateTransitions) {
  std::unique_ptr<test::FinishCallback> callback(new test::FinishCallback());
  std::unique_ptr<test::ScriptResource> resource(
      new test::ScriptResource(test_script, strlen(test_script)));
  std::unique_ptr<ParseJob> job(
      new ParseJob(tracer(), FLAG_stack_size,
                   test::CreateSource(i_isolate(), resource.get()), 0,
                   static_cast<int>(resource->length()), SLOPPY, 1, false,
                   false, false, i_isolate()->heap()->HashSeed(),
                   i_isolate()->allocator(), ScriptCompiler::kNoCompileOptions,
                   i_isolate()->ast_string_constants(), callback.get()));
  ASSERT_JOB_STATUS(ParseJob::Status::kReadyToParse, job);
  job->StepNextOnBackgroundThread();
  ASSERT_FALSE(job->IsFailed());
  ASSERT_JOB_STATUS(ParseJob::Status::kDone, job);
  ASSERT_TRUE(callback->result() != nullptr);
}

}  // namespace internal
}  // namespace v8
