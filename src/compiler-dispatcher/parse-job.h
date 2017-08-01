// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_COMPILER_DISPATCHER_PARSE_JOB_H_
#define V8_COMPILER_DISPATCHER_PARSE_JOB_H_

#include <memory>

#include "include/v8.h"
#include "src/base/macros.h"
#include "src/compiler-dispatcher/compiler-dispatcher-job.h"
#include "src/globals.h"

namespace v8 {
namespace internal {

class AstValueFactory;
class AstStringConstants;
class CompilerDispatcherTracer;
class ParseInfo;
class Parser;
class UnicodeCache;
class Utf16CharacterStream;

class V8_EXPORT_PRIVATE ParseJobFinishCallback {
 public:
  virtual ~ParseJobFinishCallback() {}
  virtual void ParseFinished(std::unique_ptr<ParseInfo> parse_info) = 0;
};

class V8_EXPORT_PRIVATE ParseJob : public CompilerDispatcherJob {
 public:
  enum class Status {
    kReadyToParse,
    kDone,
    kFailed,
  };

  // TODO(wiktorg) document it better once I know how it relates to whole stuff
  // Creates a ParseJob which is ready to parse a top-level function.
  ParseJob(CompilerDispatcherTracer* tracer, size_t max_stack_size,
           Handle<String> source, int start_position, int end_position,
           LanguageMode language_mode, int function_literal_id, bool native,
           bool module, bool is_named_expression, uint32_t hash_seed,
           AccountingAllocator* zone_allocator, int compiler_hints,
           const AstStringConstants* ast_string_constants,
           ParseJobFinishCallback* finish_callback);

  ~ParseJob() override;

  Type type() const override { return kParse; }

  bool IsFinished() override {
    return status() == Status::kDone || status() == Status::kFailed;
  }

  bool IsFailed() override { return status() == Status::kFailed; }

  // Return true if the next step can be run on any thread, that is when both
  // StepNextOnMainThread and StepNextOnBackgroundThread could be used for the
  // next step.
  bool CanStepNextOnAnyThread() override {
    return status() == Status::kReadyToParse;
  }

  // Step the job forward by one state on the main thread.
  void StepNextOnMainThread(Isolate* isolate) override;

  // Step the job forward by one state on a background thread.
  void StepNextOnBackgroundThread() override;

  // Free all resources.
  void ResetOnMainThread(Isolate* isolate) override;

  // Estimate how long the next step will take using the tracer.
  double EstimateRuntimeOfNextStepInMs() const override;

  void ShortPrintOnMainThread() override;

 private:
  friend class CompilerDispatcherTest;
  friend class ParseJobTest;

  Status status() const { return status_; }

  Status status_;
  CompilerDispatcherTracer* tracer_;
  Handle<String> source_;   // Global handle.
  Handle<String> wrapper_;  // Global handle.
  std::unique_ptr<v8::String::ExternalStringResourceBase> source_wrapper_;
  size_t max_stack_size_;
  ParseJobFinishCallback* finish_callback_;

  std::unique_ptr<ParseInfo> parse_info_;
  std::unique_ptr<UnicodeCache> unicode_cache_;
  std::unique_ptr<Utf16CharacterStream> character_stream_;
  std::unique_ptr<Parser> parser_;

  bool trace_compiler_dispatcher_jobs_;

  // Transition from kReadyToParse to kDone.
  void Parse();

  DISALLOW_COPY_AND_ASSIGN(ParseJob);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_COMPILER_DISPATCHER_PARSE_JOB_H_
