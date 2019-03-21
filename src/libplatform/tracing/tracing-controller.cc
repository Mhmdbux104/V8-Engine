// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "include/libplatform/v8-tracing.h"

#include "src/base/atomicops.h"
#include "src/base/platform/mutex.h"
#include "src/base/platform/platform.h"
#include "src/base/platform/time.h"
#include "src/libplatform/default-worker-threads-task-runner.h"

#ifdef V8_USE_PERFETTO
#include "base/trace_event/common/trace_event_common.h"
#include "perfetto/base/task_runner.h"
#include "perfetto/trace/chrome/chrome_trace_event.pbzero.h"
#include "perfetto/trace/trace_packet.pbzero.h"
#include "perfetto/tracing/core/consumer.h"
#include "perfetto/tracing/core/data_source_config.h"
#include "perfetto/tracing/core/data_source_descriptor.h"
#include "perfetto/tracing/core/producer.h"
#include "perfetto/tracing/core/shared_memory.h"
#include "perfetto/tracing/core/trace_config.h"
#include "perfetto/tracing/core/trace_packet.h"
#include "perfetto/tracing/core/trace_writer.h"
#include "perfetto/tracing/core/tracing_service.h"
#endif  // V8_USE_PERFETTO

namespace v8 {
namespace platform {
namespace tracing {

#ifdef V8_USE_PERFETTO
namespace {

// Perfetto requires a shared memory implementation for multi-process embedders
// but V8 is single process. We implement it here simply with valloc/free.
class PerfettoShmem : public ::perfetto::SharedMemory {
 public:
  explicit PerfettoShmem(size_t size) : size_(size) {
    // Use valloc to get page-aligned memory. Some perfetto internals rely on
    // that for madvise()-ing unused memory.
    start_ = valloc(size);
  }

  ~PerfettoShmem() override { free(start_); }

  void* start() const override { return start_; }
  size_t size() const override { return size_; }

 private:
  void* start_;
  size_t size_;
};

class PerfettoShmemFactory : public ::perfetto::SharedMemory::Factory {
 public:
  ~PerfettoShmemFactory() override = default;
  std::unique_ptr<::perfetto::SharedMemory> CreateSharedMemory(
      size_t size) override {
    return base::make_unique<PerfettoShmem>(size);
  }
};

class TracingTask : public Task {
 public:
  explicit TracingTask(std::function<void()> f) : f_(std::move(f)) {}

  void Run() override { f_(); }

 private:
  std::function<void()> f_;
};

class PerfettoTaskRunner : public ::perfetto::base::TaskRunner {
 public:
  static double DefaultTimeFunction() {
    return base::TimeTicks::HighResolutionNow().ToInternalValue() /
           static_cast<double>(base::Time::kMicrosecondsPerSecond);
  }

  PerfettoTaskRunner() : runner_(1, DefaultTimeFunction) {}
  ~PerfettoTaskRunner() override {}

  void PostTask(std::function<void()> f) override {
    runner_.PostTask(base::make_unique<TracingTask>(std::move(f)));
  }

  void PostDelayedTask(std::function<void()> f, uint32_t delay_ms) override {
    double delay_in_seconds = delay_ms / 1000.0;
    runner_.PostDelayedTask(base::make_unique<TracingTask>(std::move(f)),
                            delay_in_seconds);
  }

  void AddFileDescriptorWatch(int fd, std::function<void()>) override {}

  void RemoveFileDescriptorWatch(int fd) override {}

  // TODO(petermarshall): We don't know the thread that runner_ will use.
  bool RunsTasksOnCurrentThread() const override { return true; }

  void FinishImmediateTasks() {
    base::Semaphore semaphore(0);
    // PostTask has guaranteed ordering so this will be the last task executed.
    runner_.PostTask(
        base::make_unique<TracingTask>([&semaphore] { semaphore.Signal(); }));

    semaphore.Wait();
  }

  void FinishImmediateTasksAndTerminate() {
    FinishImmediateTasks();
    runner_.Terminate();
  }

 private:
  DefaultWorkerThreadsTaskRunner runner_;
};

class PerfettoProducer : public ::perfetto::Producer {
 public:
  std::unique_ptr<::perfetto::TracingService::ProducerEndpoint> svc_endpoint;
  uint32_t target_buffer = 0;

 private:
  // TODO(petermarshall): Fix ordering/cycle mess between Producer and Service.
  void OnConnect() override;

  void OnDisconnect() override {
    base::OS::Print("V8 producer disconnected\n");
  }

  void OnTracingSetup() override {
    base::OS::Print("V8 producer OnTracingSetup(), registering data source\n");
  }

  void SetupDataSource(::perfetto::DataSourceInstanceID,
                       const ::perfetto::DataSourceConfig&) override {}

  void StartDataSource(::perfetto::DataSourceInstanceID,
                       const ::perfetto::DataSourceConfig& cfg) override {
    target_buffer = cfg.target_buffer();
    PERFETTO_ILOG("v8 perfetto producer: starting tracing for data source: %s",
                  cfg.name().c_str());
  }

  void StopDataSource(::perfetto::DataSourceInstanceID) override {}

  void Flush(::perfetto::FlushRequestID,
             const ::perfetto::DataSourceInstanceID*, size_t) override {}
};

class PerfettoConsumer : public ::perfetto::Consumer {
 public:
  std::unique_ptr<::perfetto::TracingService::ConsumerEndpoint> svc_endpoint;

 private:
  void OnConnect() override { base::OS::Print("V8 consumer connected\n"); }
  void OnDisconnect() override {
    base::OS::Print("V8 consumer disconnected\n");
  }
  void OnTracingDisabled() override {
    base::OS::Print("V8 consumer trace disabled");
  }

  // Note: this callback will never be seen because in EnableTracing we set
  // write_into_file=true. That flag essentially tells the service to directly
  // write into the passed file descriptor, instead of returning the trace
  // contents via IPC (which is what this method does).
  void OnTraceData(std::vector<::perfetto::TracePacket> packets,
                   bool has_more) override {
    base::OS::Print("V8 consumer packets %zu %d\n", packets.size(), has_more);
  }

  void OnDetach(bool success) override {
    base::OS::Print("V8 consumer OnDetach\n");
  }

  void OnAttach(bool success, const ::perfetto::TraceConfig&) override {
    base::OS::Print("V8 consumer OnAttach\n");
  }

  void OnTraceStats(bool success, const ::perfetto::TraceStats&) override {
    base::OS::Print("V8 consumer OnTraceStats\n");
  }
};

class PerfettoTracingContext {
 public:
  static PerfettoTracingContext* GetInstance() {
    static PerfettoTracingContext* instance = new PerfettoTracingContext();
    return instance;
  }

  void SetUp(std::unique_ptr<::perfetto::TracingService> service,
             std::unique_ptr<PerfettoProducer> producer,
             std::unique_ptr<PerfettoConsumer> consumer) {
    service_ = std::move(service);
    producer_ = std::move(producer);
    consumer_ = std::move(consumer);
  }

  // Blocks and finishes all existing AddTraceEvent tasks. Stops the tracing
  // thread.
  void TearDown() {
    // Finish all of the tasks such as existing AddTraceEvent calls. These
    // require the data structures below to work properly, so keep them alive
    // until the tasks are done. Then turn off recording so that new trace
    // events are ignored and we can tear down the data structures.
    task_runner_->FinishImmediateTasks();
    set_recording(false);

    PerfettoConsumer* consumer = consumer_.release();
    PerfettoProducer* producer = producer_.release();
    ::perfetto::TracingService* service = service_.release();

    task_runner_->PostTask([consumer, producer, service, this] {
      // Causes each thread-local writer to be destructed which will trigger a
      // final Flush() on each writer as well.
      writers_to_finalize_.clear();

      consumer->~PerfettoConsumer();
      // TODO(petermarshall): Destroying the producer on the task runner thread
      // causes thread checker issues because the owned SharedMemoryArbiterImpl
      // was created on the main thread (see crbug.com/935550).
      producer->~PerfettoProducer();
      service->~TracingService();
    });

    // Finish the above task, and any callbacks that were triggered.
    task_runner_->FinishImmediateTasksAndTerminate();
    task_runner_.reset();
  }

  ~PerfettoTracingContext() { base::Thread::DeleteThreadLocalKey(tls_writer_); }

  ::perfetto::TraceWriter* GetOrCreateTLSWriter() {
    if (base::Thread::HasThreadLocal(tls_writer_))
      return static_cast<::perfetto::TraceWriter*>(
          base::Thread::GetExistingThreadLocal(tls_writer_));

    std::unique_ptr<::perfetto::TraceWriter> tw =
        producer_->svc_endpoint->CreateTraceWriter(producer_->target_buffer);

    ::perfetto::TraceWriter* writer = tw.get();
    // TODO(petermarshall): This finalization mechanism doesn't really work,
    // because if the thread has already died, we can't call the destructor of
    // the TraceWriter which is stored in the TLS of that thread.
    writers_to_finalize_.push_back(std::move(tw));

    // TODO(petermarshall): Use posix TLS per-thread destructors? V8's platform
    // doesn't seem to have them.
    base::Thread::SetThreadLocal(tls_writer_, writer);
    return writer;
  }

  PerfettoTaskRunner* task_runner() {
    // |task_runner_| will be nullptr after TearDown() is called but before
    // SetUp() is called. We intialize it lazily here because SetUp() is called
    // within a posted task and thus needs the task runner.
    if (!task_runner_) {
      task_runner_ = base::make_unique<PerfettoTaskRunner>();
    }
    return task_runner_.get();
  }
  PerfettoProducer* producer() const { return producer_.get(); }
  PerfettoConsumer* consumer() const { return consumer_.get(); }
  ::perfetto::TracingService* service() const { return service_.get(); }

  // TODO(petermarshall): relaxed?
  void set_recording(bool recording) { recording_.store(recording); }

  bool recording() { return recording_.load(); }

 private:
  PerfettoTracingContext()
      : task_runner_(base::make_unique<PerfettoTaskRunner>()),
        tls_writer_(base::Thread::CreateThreadLocalKey()) {}

  std::unique_ptr<::perfetto::TracingService> service_;
  std::unique_ptr<PerfettoProducer> producer_;
  std::unique_ptr<PerfettoConsumer> consumer_;
  std::unique_ptr<PerfettoTaskRunner> task_runner_;
  base::Thread::LocalStorageKey tls_writer_;
  std::vector<std::unique_ptr<::perfetto::TraceWriter>> writers_to_finalize_;
  std::atomic_bool recording_{false};
};

void PerfettoProducer::OnConnect() {
  base::OS::Print("V8 producer OnConnect()\n");
  ::perfetto::DataSourceDescriptor ds_desc;
  ds_desc.set_name("v8.trace_events");
  PerfettoTracingContext::GetInstance()->task_runner()->PostTask(
      [this, ds_desc] {
        svc_endpoint->RegisterDataSource(ds_desc);
        PerfettoTracingContext::GetInstance()->set_recording(true);
      });
}

}  // namespace

#endif  // V8_USE_PERFETTO

static const size_t kMaxCategoryGroups = 200;

// Parallel arrays g_category_groups and g_category_group_enabled are separate
// so that a pointer to a member of g_category_group_enabled can be easily
// converted to an index into g_category_groups. This allows macros to deal
// only with char enabled pointers from g_category_group_enabled, and we can
// convert internally to determine the category name from the char enabled
// pointer.
const char* g_category_groups[kMaxCategoryGroups] = {
    "toplevel",
    "tracing categories exhausted; must increase kMaxCategoryGroups",
    "__metadata"};

// The enabled flag is char instead of bool so that the API can be used from C.
unsigned char g_category_group_enabled[kMaxCategoryGroups] = {0};
// Indexes here have to match the g_category_groups array indexes above.
const int g_category_categories_exhausted = 1;
// Metadata category not used in V8.
// const int g_category_metadata = 2;
const int g_num_builtin_categories = 3;

// Skip default categories.
v8::base::AtomicWord g_category_index = g_num_builtin_categories;

TracingController::TracingController() = default;

TracingController::~TracingController() {
  StopTracing();

  {
    // Free memory for category group names allocated via strdup.
    base::MutexGuard lock(mutex_.get());
    for (size_t i = g_category_index - 1; i >= g_num_builtin_categories; --i) {
      const char* group = g_category_groups[i];
      g_category_groups[i] = nullptr;
      free(const_cast<char*>(group));
    }
    g_category_index = g_num_builtin_categories;
  }
}

void TracingController::Initialize(TraceBuffer* trace_buffer) {
  trace_buffer_.reset(trace_buffer);
  mutex_.reset(new base::Mutex());
}

int64_t TracingController::CurrentTimestampMicroseconds() {
  return base::TimeTicks::HighResolutionNow().ToInternalValue();
}

int64_t TracingController::CurrentCpuTimestampMicroseconds() {
  return base::ThreadTicks::Now().ToInternalValue();
}

uint64_t TracingController::AddTraceEvent(
    char phase, const uint8_t* category_enabled_flag, const char* name,
    const char* scope, uint64_t id, uint64_t bind_id, int num_args,
    const char** arg_names, const uint8_t* arg_types,
    const uint64_t* arg_values,
    std::unique_ptr<v8::ConvertableToTraceFormat>* arg_convertables,
    unsigned int flags) {
  int64_t now_us = CurrentTimestampMicroseconds();
  int64_t cpu_now_us = CurrentCpuTimestampMicroseconds();

#ifdef V8_USE_PERFETTO
  PerfettoTracingContext* ctx = PerfettoTracingContext::GetInstance();
  if (ctx->recording()) {
    auto* writer = ctx->GetOrCreateTLSWriter();
    // TODO(petermarshall): We shouldn't start one packet for each event.
    // We should try to bundle them together in one bundle.
    auto packet = writer->NewTracePacket();
    auto* trace_event_bundle = packet->set_chrome_events();
    auto* trace_event = trace_event_bundle->add_trace_events();

    trace_event->set_name(name);
    trace_event->set_timestamp(now_us);
    // TODO(petermarshall): Deal with instant (X) vs B/E events. Need to return
    // a handle that can be used to edit the event in
    // UpdateTraceEventDuration().
    trace_event->set_phase(phase);
    trace_event->set_thread_id(base::OS::GetCurrentThreadId());
    trace_event->set_duration(0);
    trace_event->set_thread_duration(0);
    if (scope) trace_event->set_scope(scope);
    trace_event->set_id(id);
    trace_event->set_flags(flags);
    if (category_enabled_flag) {
      const char* category_group_name =
          GetCategoryGroupName(category_enabled_flag);
      DCHECK_NOT_NULL(category_group_name);
      trace_event->set_category_group_name(category_group_name);
    }
    trace_event->set_process_id(base::OS::GetCurrentProcessId());
    trace_event->set_thread_timestamp(cpu_now_us);
    trace_event->set_bind_id(bind_id);

    for (int i = 0; i < num_args; i++) {
      auto* arg = trace_event->add_args();
      // TODO(petermarshall): Set name_index instead if need be.
      arg->set_name(arg_names[i]);

      TraceObject::ArgValue arg_value;
      arg_value.as_uint = arg_values[i];
      uint8_t type = arg_types[i];
      switch (type) {
        case TRACE_VALUE_TYPE_CONVERTABLE: {
          // TODO(petermarshall): Support AppendToProto for Convertables.
          std::string json_value;
          arg_convertables[i]->AppendAsTraceFormat(&json_value);
          arg->set_json_value(json_value.c_str());
          break;
        }
        case TRACE_VALUE_TYPE_BOOL:
          arg->set_bool_value(arg_value.as_bool);
          break;
        case TRACE_VALUE_TYPE_UINT:
          arg->set_uint_value(arg_value.as_uint);
          break;
        case TRACE_VALUE_TYPE_INT:
          arg->set_int_value(arg_value.as_int);
          break;
        case TRACE_VALUE_TYPE_DOUBLE:
          arg->set_double_value(arg_value.as_double);
          break;
        case TRACE_VALUE_TYPE_POINTER:
          // CHECK_EQ(arg_value.as_uint, arg_value.as_pointer);
          printf("Pointer: as uint=%zu as pointer=%p\n", arg_value.as_uint,
                 arg_value.as_pointer);
          arg->set_pointer_value(arg_value.as_uint);
          break;
        // TODO(petermarshall): Treat copy strings specially.
        case TRACE_VALUE_TYPE_COPY_STRING:
        case TRACE_VALUE_TYPE_STRING:
          arg->set_string_value(arg_value.as_string);
          break;
        default:
          UNREACHABLE();
      }
    }

    // TODO(petermarshall): Set all other args
    packet->Finalize();

    // TODO(petermarshall): this should happen in PerfettoProducer::Flush(), not
    // on every event.
    // writer->Flush();
  }     // ctx->recording()
#endif  // V8_USE_PERFETTO

  uint64_t handle = 0;
  if (recording_.load(std::memory_order_acquire)) {
    TraceObject* trace_object = trace_buffer_->AddTraceEvent(&handle);
    if (trace_object) {
      {
        base::MutexGuard lock(mutex_.get());
        trace_object->Initialize(phase, category_enabled_flag, name, scope, id,
                                 bind_id, num_args, arg_names, arg_types,
                                 arg_values, arg_convertables, flags, now_us,
                                 cpu_now_us);
      }
    }
  }
  return handle;
}

uint64_t TracingController::AddTraceEventWithTimestamp(
    char phase, const uint8_t* category_enabled_flag, const char* name,
    const char* scope, uint64_t id, uint64_t bind_id, int num_args,
    const char** arg_names, const uint8_t* arg_types,
    const uint64_t* arg_values,
    std::unique_ptr<v8::ConvertableToTraceFormat>* arg_convertables,
    unsigned int flags, int64_t timestamp) {
  uint64_t handle = 0;
  if (recording_.load(std::memory_order_acquire)) {
    TraceObject* trace_object = trace_buffer_->AddTraceEvent(&handle);
    if (trace_object) {
      {
        base::MutexGuard lock(mutex_.get());
        trace_object->Initialize(phase, category_enabled_flag, name, scope, id,
                                 bind_id, num_args, arg_names, arg_types,
                                 arg_values, arg_convertables, flags, timestamp,
                                 CurrentCpuTimestampMicroseconds());
      }
    }
  }
  return handle;
}

void TracingController::UpdateTraceEventDuration(
    const uint8_t* category_enabled_flag, const char* name, uint64_t handle) {
  int64_t now_us = CurrentTimestampMicroseconds();
  int64_t cpu_now_us = CurrentCpuTimestampMicroseconds();

#ifdef V8_USE_PERFETTO
  // TODO(petermarshall): Should we still record the end of unfinished events
  // when tracing has stopped?
  PerfettoTracingContext* ctx = PerfettoTracingContext::GetInstance();
  if (ctx->recording()) {
    // TODO(petermarshall): We shouldn't start one packet for each event. We
    // should try to bundle them together in one bundle.
    auto* writer = ctx->GetOrCreateTLSWriter();

    auto packet = writer->NewTracePacket();
    auto* trace_event_bundle = packet->set_chrome_events();
    auto* trace_event = trace_event_bundle->add_trace_events();

    // TODO(petermarshall): Ask oysteine@ how we deal with duration (X) vs
    // B/E events.
    trace_event->set_phase('E');
    if (category_enabled_flag) {
      const char* category_group_name =
          GetCategoryGroupName(category_enabled_flag);
      DCHECK_NOT_NULL(category_group_name);
      trace_event->set_category_group_name(category_group_name);
    }
    trace_event->set_name(name);
    trace_event->set_timestamp(now_us);
    trace_event->set_thread_timestamp(cpu_now_us);

    // TODO(petermarshall): set all other args

    // TODO(petermarshall): this should happen in
    // PerfettoProducer::Flush(), not on every event.
    packet->Finalize();
    // writer->Flush();
  }
#endif  // V8_USE_PERFETTO

  TraceObject* trace_object = trace_buffer_->GetEventByHandle(handle);
  if (!trace_object) return;
  trace_object->UpdateDuration(now_us, cpu_now_us);
}

const char* TracingController::GetCategoryGroupName(
    const uint8_t* category_group_enabled) {
  // Calculate the index of the category group by finding
  // category_group_enabled in g_category_group_enabled array.
  uintptr_t category_begin =
      reinterpret_cast<uintptr_t>(g_category_group_enabled);
  uintptr_t category_ptr = reinterpret_cast<uintptr_t>(category_group_enabled);
  // Check for out of bounds category pointers.
  DCHECK(category_ptr >= category_begin &&
         category_ptr < reinterpret_cast<uintptr_t>(g_category_group_enabled +
                                                    kMaxCategoryGroups));
  uintptr_t category_index =
      (category_ptr - category_begin) / sizeof(g_category_group_enabled[0]);
  return g_category_groups[category_index];
}

void TracingController::StartTracing(TraceConfig* trace_config) {
#ifdef V8_USE_PERFETTO
  base::OS::Print("TracingController::StartTracing\n");
  PerfettoTracingContext* ctx = PerfettoTracingContext::GetInstance();
  ctx->task_runner()->PostTask([ctx] {
    std::unique_ptr<::perfetto::SharedMemory::Factory> shmem_factory =
        base::make_unique<PerfettoShmemFactory>();
    base::OS::Print("TracingController::StartTracing CreateInstance\n");
    ctx->SetUp(::perfetto::TracingService::CreateInstance(
                   std::move(shmem_factory), ctx->task_runner()),
               base::make_unique<PerfettoProducer>(),
               base::make_unique<PerfettoConsumer>());
    base::OS::Print("TracingController::StartTracing CreateInstance done\n");

    // TODO(petermarshall): We can't just short-circuit the producer and
    // service while in-process, because that ends up with the producer invoking
    // the service on arbitrary threads (normally the service would receive IPCs
    // on the same thread). We need a fake IPC layer that turns all method
    // invocations into PostTask on the thread where the service lives.
    ctx->producer()->svc_endpoint = ctx->service()->ConnectProducer(
        ctx->producer(), 0, "v8.perfetto-producer");
    base::OS::Print("TracingController::StartTracing ConnectProducer done\n");
  });

  ctx->task_runner()->PostTask([ctx] {
    // Same here.
    ctx->consumer()->svc_endpoint =
        ctx->service()->ConnectConsumer(ctx->consumer(), 0);
    base::OS::Print("TracingController::StartTracing ConnectConsumer done\n");
  });

  // We need to wait for the OnConnected() callbacks of the producer and
  // consumer to be called.
  ctx->task_runner()->PostTask([ctx] {
    ::perfetto::TraceConfig trace_config;

    // Enable long tracing mode with continuous draining into file.
    trace_config.set_write_into_file(true);
    trace_config.set_file_write_period_ms(10);

    trace_config.add_buffers()->set_size_kb(4096);
    auto* ds_config = trace_config.add_data_sources()->mutable_config();
    ds_config->set_name("v8.trace_events");

    // Here you could set all the params from |trace_config|.

    ::perfetto::base::ScopedFile fd(
        open("v8_trace.proto", O_RDWR | O_CREAT | O_TRUNC, 0644));
    base::OS::Print("TracingController::StartTracing EnableTracing\n");
    ctx->consumer()->svc_endpoint->EnableTracing(trace_config, std::move(fd));
    base::OS::Print("TracingController::StartTracing EnableTracing done\n");
  });

  // TODO(petermarshall): Should we block here?
  while (!ctx->recording()) {
  }
#endif  // V8_USE_PERFETTO

  trace_config_.reset(trace_config);
  std::unordered_set<v8::TracingController::TraceStateObserver*> observers_copy;
  {
    base::MutexGuard lock(mutex_.get());
    recording_.store(true, std::memory_order_release);
    UpdateCategoryGroupEnabledFlags();
    observers_copy = observers_;
  }
  for (auto o : observers_copy) {
    o->OnTraceEnabled();
  }
}

void TracingController::StopTracing() {
  bool expected = true;
  if (!recording_.compare_exchange_strong(expected, false)) {
    return;
  }
  DCHECK(trace_buffer_);
  UpdateCategoryGroupEnabledFlags();
  std::unordered_set<v8::TracingController::TraceStateObserver*> observers_copy;
  {
    base::MutexGuard lock(mutex_.get());
    observers_copy = observers_;
  }
  for (auto o : observers_copy) {
    o->OnTraceDisabled();
  }

#ifdef V8_USE_PERFETTO
  PerfettoTracingContext::GetInstance()->TearDown();
#endif  // V8_USE_PERFETTO

  {
    base::MutexGuard lock(mutex_.get());
    trace_buffer_->Flush();
  }
}

void TracingController::UpdateCategoryGroupEnabledFlag(size_t category_index) {
  unsigned char enabled_flag = 0;
  const char* category_group = g_category_groups[category_index];
  if (recording_.load(std::memory_order_acquire) &&
      trace_config_->IsCategoryGroupEnabled(category_group)) {
    enabled_flag |= ENABLED_FOR_RECORDING;
  }

  // TODO(fmeawad): EventCallback and ETW modes are not yet supported in V8.
  // TODO(primiano): this is a temporary workaround for catapult:#2341,
  // to guarantee that metadata events are always added even if the category
  // filter is "-*". See crbug.com/618054 for more details and long-term fix.
  if (recording_.load(std::memory_order_acquire) &&
      !strcmp(category_group, "__metadata")) {
    enabled_flag |= ENABLED_FOR_RECORDING;
  }

  base::Relaxed_Store(reinterpret_cast<base::Atomic8*>(
                          g_category_group_enabled + category_index),
                      enabled_flag);
}

void TracingController::UpdateCategoryGroupEnabledFlags() {
  size_t category_index = base::Acquire_Load(&g_category_index);
  for (size_t i = 0; i < category_index; i++) UpdateCategoryGroupEnabledFlag(i);
}

const uint8_t* TracingController::GetCategoryGroupEnabled(
    const char* category_group) {
  // Check that category group does not contain double quote
  DCHECK(!strchr(category_group, '"'));

  // The g_category_groups is append only, avoid using a lock for the fast path.
  size_t category_index = base::Acquire_Load(&g_category_index);

  // Search for pre-existing category group.
  for (size_t i = 0; i < category_index; ++i) {
    if (strcmp(g_category_groups[i], category_group) == 0) {
      return &g_category_group_enabled[i];
    }
  }

  // Slow path. Grab the lock.
  base::MutexGuard lock(mutex_.get());

  // Check the list again with lock in hand.
  unsigned char* category_group_enabled = nullptr;
  category_index = base::Acquire_Load(&g_category_index);
  for (size_t i = 0; i < category_index; ++i) {
    if (strcmp(g_category_groups[i], category_group) == 0) {
      return &g_category_group_enabled[i];
    }
  }

  // Create a new category group.
  // Check that there is a slot for the new category_group.
  DCHECK(category_index < kMaxCategoryGroups);
  if (category_index < kMaxCategoryGroups) {
    // Don't hold on to the category_group pointer, so that we can create
    // category groups with strings not known at compile time (this is
    // required by SetWatchEvent).
    const char* new_group = strdup(category_group);
    g_category_groups[category_index] = new_group;
    DCHECK(!g_category_group_enabled[category_index]);
    // Note that if both included and excluded patterns in the
    // TraceConfig are empty, we exclude nothing,
    // thereby enabling this category group.
    UpdateCategoryGroupEnabledFlag(category_index);
    category_group_enabled = &g_category_group_enabled[category_index];
    // Update the max index now.
    base::Release_Store(&g_category_index, category_index + 1);
  } else {
    category_group_enabled =
        &g_category_group_enabled[g_category_categories_exhausted];
  }
  return category_group_enabled;
}

void TracingController::AddTraceStateObserver(
    v8::TracingController::TraceStateObserver* observer) {
  {
    base::MutexGuard lock(mutex_.get());
    observers_.insert(observer);
    if (!recording_.load(std::memory_order_acquire)) return;
  }
  // Fire the observer if recording is already in progress.
  observer->OnTraceEnabled();
}

void TracingController::RemoveTraceStateObserver(
    v8::TracingController::TraceStateObserver* observer) {
  base::MutexGuard lock(mutex_.get());
  DCHECK(observers_.find(observer) != observers_.end());
  observers_.erase(observer);
}

}  // namespace tracing
}  // namespace platform
}  // namespace v8
