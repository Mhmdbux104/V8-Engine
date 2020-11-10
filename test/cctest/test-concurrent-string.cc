// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/api/api.h"
#include "src/base/platform/semaphore.h"
#include "src/handles/handles-inl.h"
#include "src/handles/local-handles-inl.h"
#include "src/handles/persistent-handles.h"
#include "src/heap/heap.h"
#include "src/heap/local-heap-inl.h"
#include "src/heap/local-heap.h"
#include "test/cctest/cctest.h"
#include "test/cctest/heap/heap-utils.h"

namespace v8 {
namespace internal {

namespace {

// TODO(solanes): CHANGE ALL THE NAMES

// Adapted from cctest/test-api.cc, and
// test/cctest/heap/test-external-string-tracker.cc
// TODO(solanes): DEDUP this class?
class TestOneByteResource : public v8::String::ExternalOneByteStringResource {
 public:
  explicit TestOneByteResource(const char* data, int* counter = nullptr,
                               size_t offset = 0)
      : orig_data_(data),
        data_(data + offset),
        length_(strlen(data) - offset),
        counter_(counter) {}

  ~TestOneByteResource() override {
    i::DeleteArray(orig_data_);
    if (counter_ != nullptr) ++*counter_;
  }

  const char* data() const override { return data_; }

  size_t length() const override { return length_; }

 private:
  const char* orig_data_;
  const char* data_;
  size_t length_;
  int* counter_;
};

// Adapted from cctest/test-api.cc, same, but for two byte strings
class TestResource : public v8::String::ExternalStringResource {
 public:
  explicit TestResource(uint16_t* data, int* counter = nullptr,
                        bool owning_data = true)
      : data_(data), length_(0), counter_(counter), owning_data_(owning_data) {
    while (data[length_]) ++length_;
  }

  ~TestResource() override {
    if (owning_data_) i::DeleteArray(data_);
    if (counter_ != nullptr) ++*counter_;
  }

  const uint16_t* data() const override { return data_; }

  size_t length() const override { return length_; }

 private:
  uint16_t* data_;
  size_t length_;
  int* counter_;
  bool owning_data_;
};

// TODO(solanes): Copied from js-heap-broker. De-duplicate
// String to double helper without heap allocation.
base::Optional<double> StringToDouble(Handle<String> object) {
  const int kMaxLengthForDoubleConversion = 23;
  String string = *object;
  int length = string.length();
  if (length <= kMaxLengthForDoubleConversion) {
    const int flags = ALLOW_HEX | ALLOW_OCTAL | ALLOW_BINARY;
    uc16 buffer[kMaxLengthForDoubleConversion];
    {
      // TODO(solanes): Only acquire for bg thread?
      Isolate* isolate = nullptr;
      const bool got_isolate = GetIsolateFromHeapObject(*object, &isolate);
      if (got_isolate) {
        isolate->string_access()->LockShared();
      }
      String::WriteToFlat(*object, buffer, 0, length);
      if (got_isolate) {
        isolate->string_access()->UnlockShared();
      }
    }
    Vector<const uc16> v(buffer, length);
    return StringToDouble(v, flags);
  }
  return base::nullopt;
}

class ConcurrentStringThread final : public v8::base::Thread {
 public:
  ConcurrentStringThread(Heap* heap, Handle<String> str,
                         std::unique_ptr<PersistentHandles> ph,
                         base::Semaphore* sema_started, int length,
                         uint16_t first_char)
      : v8::base::Thread(base::Thread::Options("ThreadWithLocalHeap")),
        heap_(heap),
        str_(str),
        ph_(std::move(ph)),
        sema_started_(sema_started),
        length_(length),
        first_char_(first_char) {}

  void Run() override {
    LocalHeap local_heap(heap_, ThreadKind::kBackground, std::move(ph_));
    UnparkedScope unparked_scope(&local_heap);
    LocalHandleScope scope(&local_heap);

    sema_started_->Signal();
    CHECK_EQ(str_->synchronized_length(), length_);
    CHECK_EQ(str_->Get(0), first_char_);
    // We don't care about the value, just that it is thread-safe.
    CHECK(StringToDouble(str_).has_value());
  }

 private:
  Heap* heap_;
  Handle<String> str_;
  std::unique_ptr<PersistentHandles> ph_;
  base::Semaphore* sema_started_;
  int length_;
  uint16_t first_char_;
};

// Inspect a one byte string, while the main thread externalizes it.
TEST(InspectOneByteExternalizing) {
  heap::EnsureFlagLocalHeapsEnabled();
  CcTest::InitializeVM();
  Isolate* isolate = CcTest::i_isolate();

  std::unique_ptr<PersistentHandles> ph = isolate->NewPersistentHandles();

  auto factory = isolate->factory();
  HandleScope handle_scope(isolate);

  // Crate an internalized one-byte string.
  const char* raw_string = "one_byte";
  Handle<String> one_byte_string =
      factory->NewStringFromAsciiChecked(raw_string);
  one_byte_string = factory->InternalizeString(one_byte_string);
  CHECK(one_byte_string->IsOneByteRepresentation());
  CHECK(!one_byte_string->IsExternalString());
  CHECK(one_byte_string->IsInternalizedString());

  Handle<String> persistent_string = ph->NewHandle(one_byte_string);

  base::Semaphore sema_started(0);

  std::unique_ptr<ConcurrentStringThread> thread(new ConcurrentStringThread(
      isolate->heap(), persistent_string, std::move(ph), &sema_started,
      one_byte_string->length(), one_byte_string->Get(0)));
  CHECK(thread->Start());

  sema_started.Wait();

  // Externalize it to a one-byte external string.
  // We need to use StrDup in this case since the TestOneByteResource will get
  // ownership of raw_string otherwise.
  CHECK(one_byte_string->MakeExternal(
      new TestOneByteResource(i::StrDup(raw_string))));
  CHECK(one_byte_string->IsExternalOneByteString());
  CHECK(one_byte_string->IsInternalizedString());

  thread->Join();
}

// Inspect a one byte string, while the main thread externalizes it into a two
// bytes string.
TEST(InspectOneIntoTwoByteExternalizing) {
  heap::EnsureFlagLocalHeapsEnabled();
  CcTest::InitializeVM();
  Isolate* isolate = CcTest::i_isolate();

  std::unique_ptr<PersistentHandles> ph = isolate->NewPersistentHandles();

  auto factory = isolate->factory();
  HandleScope handle_scope(isolate);

  // Crate an internalized one-byte string.
  const char* raw_string = "two_bytes";
  Handle<String> one_byte_string =
      factory->NewStringFromAsciiChecked(raw_string);
  one_byte_string = factory->InternalizeString(one_byte_string);
  CHECK(one_byte_string->IsOneByteRepresentation());
  CHECK(!one_byte_string->IsExternalString());
  CHECK(one_byte_string->IsInternalizedString());

  Handle<String> persistent_string = ph->NewHandle(one_byte_string);

  base::Semaphore sema_started(0);

  std::unique_ptr<ConcurrentStringThread> thread(new ConcurrentStringThread(
      isolate->heap(), persistent_string, std::move(ph), &sema_started,
      one_byte_string->length(), one_byte_string->Get(0)));
  CHECK(thread->Start());

  sema_started.Wait();

  // Externalize it to a twp-bytes external string.
  CHECK(one_byte_string->MakeExternal(
      new TestResource(AsciiToTwoByteString(raw_string))));
  CHECK(one_byte_string->IsExternalTwoByteString());
  CHECK(one_byte_string->IsInternalizedString());

  thread->Join();
}

// Inspect a two byte string, while the main thread externalizes it.
TEST(InspectTwoByteExternalizing) {
  heap::EnsureFlagLocalHeapsEnabled();
  CcTest::InitializeVM();
  Isolate* isolate = CcTest::i_isolate();

  std::unique_ptr<PersistentHandles> ph = isolate->NewPersistentHandles();

  auto factory = isolate->factory();
  HandleScope handle_scope(isolate);

  // Crate an internalized two-byte string.
  // TODO(solanes): Get rid of raw_string?
  const char* raw_string = "two_bytes";
  // TODO(solanes): Is this the best way to create a two byte string from chars?
  const int kLength = 9;
  const uc16 two_byte_array[kLength] = {'t', 'w', 'o', '_', 'b',
                                        'y', 't', 'e', 's'};
  Handle<String> two_bytes_string;
  {
    Handle<SeqTwoByteString> raw =
        factory->NewRawTwoByteString(kLength).ToHandleChecked();
    DisallowHeapAllocation no_gc;
    CopyChars(raw->GetChars(no_gc), two_byte_array, kLength);
    two_bytes_string = raw;
  }
  two_bytes_string = factory->InternalizeString(two_bytes_string);
  CHECK(two_bytes_string->IsTwoByteRepresentation());
  CHECK(!two_bytes_string->IsExternalString());
  CHECK(two_bytes_string->IsInternalizedString());

  Handle<String> persistent_string = ph->NewHandle(two_bytes_string);

  base::Semaphore sema_started(0);

  std::unique_ptr<ConcurrentStringThread> thread(new ConcurrentStringThread(
      isolate->heap(), persistent_string, std::move(ph), &sema_started,
      two_bytes_string->length(), two_bytes_string->Get(0)));
  CHECK(thread->Start());

  sema_started.Wait();

  // Externalize it to a twp-bytes external string.
  CHECK(two_bytes_string->MakeExternal(
      new TestResource(AsciiToTwoByteString(raw_string))));
  CHECK(two_bytes_string->IsExternalTwoByteString());
  CHECK(two_bytes_string->IsInternalizedString());

  thread->Join();
}

}  // anonymous namespace

}  // namespace internal
}  // namespace v8
