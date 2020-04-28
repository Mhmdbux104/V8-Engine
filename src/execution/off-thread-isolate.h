// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_EXECUTION_OFF_THREAD_ISOLATE_H_
#define V8_EXECUTION_OFF_THREAD_ISOLATE_H_

#include "src/base/logging.h"
#include "src/execution/thread-id.h"
#include "src/handles/handles.h"
#include "src/handles/maybe-handles.h"
#include "src/heap/off-thread-factory.h"
#include "src/heap/off-thread-heap.h"

namespace v8 {
namespace internal {

class Isolate;
class OffThreadLogger;
class OffThreadTransferHandleStorage;

class OffThreadTransferHandleBase {
 protected:
  explicit OffThreadTransferHandleBase(OffThreadTransferHandleStorage* storage)
      : storage_(storage) {}

  V8_EXPORT_PRIVATE Address* ToHandleLocation() const;

 private:
  OffThreadTransferHandleStorage* storage_;
};

// Helper class for transferring ownership of an off-thread allocated object's
// handler to the main thread. OffThreadTransferHandles should be created before
// the OffThreadIsolate is finished, and can be accessed as a Handle after the
// OffThreadIsolate is published.
template <typename T>
class OffThreadTransferHandle : public OffThreadTransferHandleBase {
 public:
  OffThreadTransferHandle() : OffThreadTransferHandleBase(nullptr) {}
  explicit OffThreadTransferHandle(OffThreadTransferHandleStorage* storage)
      : OffThreadTransferHandleBase(storage) {}

  Handle<T> ToHandle() const { return Handle<T>(ToHandleLocation()); }
};

template <typename T>
class OffThreadTransferMaybeHandle : public OffThreadTransferHandleBase {
 public:
  OffThreadTransferMaybeHandle() : OffThreadTransferHandleBase(nullptr) {}
  explicit OffThreadTransferMaybeHandle(OffThreadTransferHandleStorage* storage)
      : OffThreadTransferHandleBase(storage) {}

  MaybeHandle<T> ToHandle() const {
    Address* location = ToHandleLocation();
    return location ? Handle<T>(location) : MaybeHandle<T>();
  }
};

template <typename T, typename Enable = void>
struct OffThreadTransferTraits;

// HiddenOffThreadFactory parallels Isolate's HiddenFactory
class V8_EXPORT_PRIVATE HiddenOffThreadFactory : private OffThreadFactory {
 public:
  // Forward constructors.
  using OffThreadFactory::OffThreadFactory;
};

// And Isolate-like class that can be passed in to templated methods that need
// an isolate syntactically, but are usable off-thread.
//
// This class holds an OffThreadFactory, but is otherwise effectively a stub
// implementation of an Isolate. In particular, it doesn't allow throwing
// exceptions, and hard crashes if you try.
class V8_EXPORT_PRIVATE OffThreadIsolate final
    : private HiddenOffThreadFactory {
 public:
  using HandleScopeType = OffThreadHandleScope;

  template <typename... Args>
  using PublishFunction =
      void(typename OffThreadTransferTraits<
           typename std::decay<Args>::type>::MainThreadType...);

  template <typename... Args>
  using PublishFunctionArgTransferTuple =
      std::tuple<typename OffThreadTransferTraits<
          typename std::decay<Args>::type>::TransferType...>;

  explicit OffThreadIsolate(Isolate* isolate, Zone* zone);
  ~OffThreadIsolate();

  OffThreadHeap* heap() { return &heap_; }

  v8::internal::OffThreadFactory* factory() {
    // Upcast to the privately inherited base-class using c-style casts to avoid
    // undefined behavior (as static_cast cannot cast across private bases).
    // NOLINTNEXTLINE (google-readability-casting)
    return (
        v8::internal::OffThreadFactory*)this;  // NOLINT(readability/casting)
  }

  // This method finishes the use of the off-thread Isolate, and can be safely
  // called off-thread.
  void FinishOffThread();

  // This method publishes the off-thread Isolate to the main-thread Isolate,
  // moving all off-thread allocated objects to be visible to the GC, and fixing
  // up any other state (e.g. internalized strings). This method must be called
  // on the main thread.
  void Publish(Isolate* isolate);

  // Register a callback that will be called, with the Isolate, after Publish
  // completes. These callbacks will be called with the passed in arguments,
  // transferring them from off-thread to main-thread as defined by
  // OffThreadTransferTraits, in the order they are added.
  template <typename... Args>
  void AddOnPublishCallback(PublishFunction<Args...>* func, Args... args) {
    on_publish_callbacks_.push_back(PublishCallback::Make(this, func, args...));
  }

  bool has_pending_exception() const { return false; }

  template <typename T>
  Handle<T> Throw(Handle<Object> exception) {
    UNREACHABLE();
  }
  [[noreturn]] void FatalProcessOutOfHeapMemory(const char* location) {
    UNREACHABLE();
  }

  Address* NewHandle(Address object) {
    DCHECK_NOT_NULL(handle_zone_);
    Address* location =
        static_cast<Address*>(handle_zone_->New(sizeof(Address)));
    *location = object;
    return location;
  }

  template <typename T>
  OffThreadTransferHandle<T> TransferHandle(Handle<T> handle) {
    DCHECK_NOT_NULL(handle_zone_);
    if (handle.is_null()) {
      return OffThreadTransferHandle<T>();
    }
    return OffThreadTransferHandle<T>(AddTransferHandleStorage(handle));
  }

  template <typename T>
  OffThreadTransferMaybeHandle<T> TransferHandle(MaybeHandle<T> maybe_handle) {
    DCHECK_NOT_NULL(handle_zone_);
    Handle<T> handle;
    if (!maybe_handle.ToHandle(&handle)) {
      return OffThreadTransferMaybeHandle<T>();
    }
    return OffThreadTransferMaybeHandle<T>(AddTransferHandleStorage(handle));
  }

  int GetNextScriptId();
#if V8_SFI_HAS_UNIQUE_ID
  int GetNextUniqueSharedFunctionInfoId();
#endif  // V8_SFI_HAS_UNIQUE_ID

  bool is_collecting_type_profile();

  OffThreadLogger* logger() { return logger_.get(); }

  void PinToCurrentThread();
  ThreadId thread_id() { return thread_id_; }

 private:
  // The PublishCallback wraps a function and arguments to it, converting those
  // arguments into their transfer type (as defined by OffThreadTransferTraits),
  // all in a malloced tuple. The function, arguments tuple, and a deleter for
  // it, are all type-erased for storage, to avoid virtual call overheads and to
  // allow the callbacks objects to be stored by value.
  class PublishCallback {
   public:
    template <typename... Args>
    static PublishCallback Make(OffThreadIsolate* isolate,
                                PublishFunction<Args...>* func,
                                Args... args) noexcept {
      struct Data {
        PublishFunction<Args...>* func;
        PublishFunctionArgTransferTuple<Args...> tuple;
      };

      return PublishCallback(
          [](Isolate* isolate, void* p) {
            Data* data = reinterpret_cast<Data*>(p);

            CallPublishFunction<Args...>(
                isolate, data->func, data->tuple,
                std::make_index_sequence<sizeof...(Args)>());
          },
          [](void* p) { delete reinterpret_cast<Data*>(p); },
          new Data{
              func,
              PublishFunctionArgTransferTuple<Args...>(
                  OffThreadTransferTraits<typename std::decay<Args>::type>::
                      TransferFromOffThread(isolate, args)...)});
    }

    void call(Isolate* isolate) { func_(isolate, data_.get()); }

   private:
    PublishCallback(void (*func)(Isolate*, void*), void (*deleter)(void*),
                    void* data)
        : func_(func), data_(data, deleter) {}

    template <typename... Args, std::size_t... I>
    static void CallPublishFunction(
        Isolate* isolate, PublishFunction<Args...>* func,
        const PublishFunctionArgTransferTuple<Args...>& t,
        std::index_sequence<I...>) {
      func(OffThreadTransferTraits<typename std::decay<Args>::type>::
               TransferToMainThread(isolate, std::get<I>(t))...);
    }

    void (*func_)(Isolate*, void*);
    std::unique_ptr<void, void (*)(void*)> data_;
  };

  friend class v8::internal::OffThreadFactory;

  OffThreadTransferHandleStorage* AddTransferHandleStorage(HandleBase handle);

  OffThreadHeap heap_;

  // TODO(leszeks): Extract out the fields of the Isolate we want and store
  // those instead of the whole thing.
  Isolate* isolate_;

  std::unique_ptr<OffThreadLogger> logger_;
  ThreadId thread_id_;
  Zone* handle_zone_;
  std::unique_ptr<OffThreadTransferHandleStorage>
      off_thread_transfer_handles_head_;

  std::vector<PublishCallback> on_publish_callbacks_;
};

// This is a neat hack -- OffThreadIsolate* arguments get converted into
// Isolate* arguments, allowing the caller to mark where the Isolate* argument
// is with an OffThreadIsolate*.
template <>
struct OffThreadTransferTraits<OffThreadIsolate*> {
  using OffThreadType = OffThreadIsolate*;
  using TransferType = OffThreadIsolate*;
  using MainThreadType = Isolate*;
  static TransferType TransferFromOffThread(OffThreadIsolate* isolate,
                                            OffThreadType value) {
    DCHECK_EQ(isolate, value);
    return isolate;
  }
  static MainThreadType TransferToMainThread(Isolate* isolate, TransferType) {
    return isolate;
  }
};

// Off-thread Handles get converted to main-thread Handles via
// OffThreadTransferHandle.
template <typename T>
struct OffThreadTransferTraits<Handle<T>> {
  using OffThreadType = Handle<T>;
  using TransferType = OffThreadTransferHandle<T>;
  using MainThreadType = Handle<T>;
  static TransferType TransferFromOffThread(OffThreadIsolate* isolate,
                                            OffThreadType value) {
    return isolate->TransferHandle(value);
  }
  static MainThreadType TransferToMainThread(Isolate* isolate,
                                             TransferType value) {
    return value.ToHandle();
  }
};

template <typename T>
struct PrimitiveOffThreadTransferTraits {
  static_assert(std::is_same<T, typename std::decay<T>::type>::value,
                "OffThreadTransferTraits should be passed a decayed type (use "
                "std::decay)");
  using OffThreadType = T;
  using TransferType = T;
  using MainThreadType = T;
  static TransferType TransferFromOffThread(OffThreadIsolate* isolate,
                                            OffThreadType value) {
    return value;
  }
  static MainThreadType TransferToMainThread(Isolate* isolate,
                                             TransferType value) {
    return value;
  }
};

template <>
struct OffThreadTransferTraits<class UnoptimizedCompileFlags>
    : public PrimitiveOffThreadTransferTraits<UnoptimizedCompileFlags> {};
template <>
struct OffThreadTransferTraits<base::TimeDelta>
    : public PrimitiveOffThreadTransferTraits<base::TimeDelta> {};
template <typename T>
struct OffThreadTransferTraits<T*>
    : public PrimitiveOffThreadTransferTraits<T*> {};

template <typename... Args>
void CallOnMainThread(OffThreadIsolate* isolate,
                      OffThreadIsolate::PublishFunction<Args...>* func,
                      Args... args) noexcept {
  isolate->AddOnPublishCallback(func, args...);
}

template <typename... Args>
void CallOnMainThread(Isolate* isolate,
                      OffThreadIsolate::PublishFunction<Args...>* func,
                      Args... args) noexcept {
  func(args...);
}

}  // namespace internal
}  // namespace v8

#endif  // V8_EXECUTION_OFF_THREAD_ISOLATE_H_
