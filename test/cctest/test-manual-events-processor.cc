// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/profiler/cpu-profiler.h"
#include "src/profiler/profile-generator-inl.h"
#include "test/cctest/cctest.h"

namespace v8 {
namespace internal {
namespace test_manual_events_processor {

TEST(StartStop) {
  i::Isolate* isolate = CcTest::i_isolate();
  CpuProfilesCollection profiles(isolate);
  ProfileGenerator generator(&profiles);
  std::unique_ptr<ProfilerEventsProcessor> processor(
      new ManualEventsProcessor(isolate, &generator));
  processor->Start();
  processor->StopSynchronously();

  CHECK_EQ(0, generator.code_map()->size());
}

TEST(StopBeforeStart) {
  i::Isolate* isolate = CcTest::i_isolate();
  CpuProfilesCollection profiles(isolate);
  ProfileGenerator generator(&profiles);
  std::unique_ptr<ProfilerEventsProcessor> processor(
      new ManualEventsProcessor(isolate, &generator));
  processor->StopSynchronously();

  CHECK_EQ(0, generator.code_map()->size());
}

TEST(CodeEventsLoggedToCodeMap) {
  i::Isolate* isolate = CcTest::i_isolate();
  CpuProfilesCollection profiles(isolate);
  ProfileGenerator generator(&profiles);
  std::unique_ptr<ProfilerEventsProcessor> processor(
      new ManualEventsProcessor(isolate, &generator));
  processor->Start();

  static const Address instruction_start = 0x00FF00FF;
  // CodeMap takes ownership of CodeEntry pointers.
  CodeEntry* code_entry =
      new CodeEntry(CodeEventListener::LogEventsAndTags::FUNCTION_TAG, "");
  CodeEntry* code_entry2 =
      new CodeEntry(CodeEventListener::LogEventsAndTags::FUNCTION_TAG, "");

  CodeEventsContainer event(CodeEventRecord::CODE_CREATION);
  CodeCreateEventRecord* rec = &event.CodeCreateEventRecord_;
  rec->instruction_start = instruction_start;
  rec->instruction_size = 128;
  rec->entry = code_entry;
  processor->CodeEventHandler(event);

  CodeEventsContainer event2(CodeEventRecord::CODE_CREATION);
  CodeCreateEventRecord* rec2 = &event2.CodeCreateEventRecord_;
  rec2->instruction_start = instruction_start + 128;
  rec2->instruction_size = 128;
  rec2->entry = code_entry2;
  processor->CodeEventHandler(event2);
  processor->StopSynchronously();

  CHECK_EQ(2, generator.code_map()->size());
  CHECK_EQ(code_entry, generator.code_map()->FindEntry(instruction_start));
  CHECK_EQ(code_entry2,
           generator.code_map()->FindEntry(instruction_start + 128));
}

}  // namespace test_manual_events_processor
}  // namespace internal
}  // namespace v8
