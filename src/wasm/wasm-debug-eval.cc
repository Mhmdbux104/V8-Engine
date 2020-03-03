// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-debug-eval.h"

#include "src/api/api-inl.h"
#include "src/wasm/c-api.h"
#include "src/wasm/wasm-objects-inl.h"
#include "third_party/wasm-api/wasm.hh"

namespace v8 {
namespace internal {
namespace wasm {
namespace {
class WasmEvaluator {
 public:
  class Proxy {
   public:
    Proxy(WasmEvaluator* context, Handle<WasmInstanceObject> debuggee_instance,
          WasmInterpreter::FramePtr frame)
        : context_(*context),
          instance_(debuggee_instance),
          frame_(std::move(frame)) {}

    ::wasm::own<::wasm::Trap> getMemory(uint32_t offset, uint32_t size,
                                        uint32_t result) {
      // Check all overflows
      if (offset + size < size || offset + size < offset ||
          result + size < result || result + size < size ||
          result + size > context_.heap_->data_size() ||
          offset + size > instance_->memory_size())
        return ::wasm::Trap::make(
            context_.store_.get(),
            ::wasm::Message::make(
                std::string("Illegal access to out-of-bounds memory")));

      std::cerr << "PROXY: Reading " << size << " bytes from offset " << offset
                << " into " << result << "\n";
      for (uint32_t x = 0; x < size; ++x) {
        std::cerr << "Read "
                  << static_cast<int>(*(instance_->memory_start() + offset + x))
                  << " from memory\n";
        context_.heap_->data()[result + x] =
            *(instance_->memory_start() + offset + x);
      }
      return {};
    }

   private:
    WasmEvaluator& context_;
    Handle<WasmInstanceObject> instance_;
    WasmInterpreter::FramePtr frame_;
  };

  static std::unique_ptr<WasmEvaluator> Create(
      v8::Isolate*, internal::Vector<const byte> snippet,
      Maybe<std::string>* error_message = nullptr);

  Maybe<std::string> evaluate(Handle<WasmInstanceObject> debuggee_instance,
                              WasmInterpreter::FramePtr frame,
                              Maybe<std::string>* error_message = nullptr);

  void dumpHeap();

  ~WasmEvaluator() {}

 private:
  WasmEvaluator() = default;

  static ::wasm::own<::wasm::Trap> logCallback(void* proxy,
                                               const ::wasm::Val args[],
                                               ::wasm::Val results[]) {
    uint32_t flag = args[0].i32();
    uint32_t value = args[1].i32();
    std::array<std::string, 2> flags = {{"Slice()", "Slice++"}};
    std::cerr << (flag < flags.size() ? flags.at(flag) : "flag#") << flag
              << ": " << value << "\n";
    return {};
  }

  static ::wasm::own<::wasm::Trap> getMemoryCallback(void* proxy,
                                                     const ::wasm::Val args[],
                                                     ::wasm::Val results[]) {
    uint32_t offset = args[0].i32();
    uint32_t size = args[1].i32();
    uint32_t result = args[2].i32();
    return static_cast<Proxy*>(proxy)->getMemory(offset, size, result);
  }

  ::wasm::own<::wasm::Store> store_;
  ::wasm::own<::wasm::Memory> heap_;
  ::wasm::own<::wasm::Module> module_;
  ::wasm::own<::wasm::FuncType> getMemoryType_;
  ::wasm::own<::wasm::FuncType> logType_;
};

static std::string nameToString(const ::wasm::Name& name) {
  return {name.get(), name.size()};
}

struct ExportInfo {
  ExportInfo(const ::wasm::Module& module, const ::wasm::Instance& instance)
      : exports_(instance.exports()), export_info_(module.exports()) {
    for (size_t i = 0; i < export_info_.size(); ++i) {
      auto name = nameToString(export_info_[i]->name());
      std::cerr << "Export: " << name << "\n";
      auto insert = export_map_.insert({name, i});
      DCHECK_WITH_MSG(insert.second, "Duplicate global names not implemented");
      (void)insert;
    }
  }

  int32_t dataEnd() {
    auto index = export_map_.find("__data_end");
    if (index != export_map_.end()) {
      auto& e = exports_[index->second];
      if (e->kind() == ::wasm::EXTERN_GLOBAL && e->global())
        return e->global()->get().i32();
    }
    return -1;
  }

  int32_t heapBase() {
    auto index = export_map_.find("__heap_base");
    if (index != export_map_.end()) {
      auto& e = exports_[index->second];
      if (e->kind() == ::wasm::EXTERN_GLOBAL && e->global())
        return e->global()->get().i32();
    }
    return -1;
  }

  ::wasm::Func* entryPoint() {
    auto index = export_map_.find("wasm_format");
    if (index != export_map_.end()) {
      auto& e = exports_[index->second];
      if (e->kind() == ::wasm::EXTERN_FUNC && e->func()) return e->func();
    }
    return nullptr;
  }

 private:
  ::wasm::ownvec<::wasm::Extern> exports_;
  ::wasm::ownvec<::wasm::ExportType> export_info_;
  std::map<std::string, size_t> export_map_;
};

Maybe<std::string> WasmEvaluator::evaluate(
    Handle<WasmInstanceObject> debuggee_instance,
    WasmInterpreter::FramePtr frame, Maybe<std::string>* error_message) {
  Proxy proxy(this, debuggee_instance, std::move(frame));
  std::map<std::string, ::wasm::own<::wasm::Func>> proxyFunctions;

  auto make_error = [error_message](const std::string& message) {
    if (error_message) {
      *error_message = Just<std::string>(message);
    }
    return Nothing<std::string>();
  };

  if (!(proxyFunctions["__debug"] = ::wasm::Func::make(
            store_.get(), logType_.get(), WasmEvaluator::logCallback, &proxy)))
    return make_error("Can't make getMemory func");

  if (!(proxyFunctions["__getMemory"] =
            ::wasm::Func::make(store_.get(), getMemoryType_.get(),
                               WasmEvaluator::getMemoryCallback, &proxy)))
    return make_error("Can't make getMemory func");

  std::vector<::wasm::Extern*> imports;
  auto module_imports = module_->imports();
  for (auto& import : base::make_iterator_range(
           module_imports.get(),
           module_imports.get() + module_imports.size())) {
    switch (import->type()->kind()) {
      case ::wasm::EXTERN_MEMORY:
        imports.push_back(heap_.get());
        break;
      case ::wasm::EXTERN_FUNC: {
        auto name = nameToString(import->name());
        auto F = proxyFunctions.find(name);
        if (F == proxyFunctions.end())
          return make_error("Unhandled import '" + name + "'");
        imports.push_back(F->second.get());
        break;
      }
      default:
        return make_error("Unhandled import");
    }
  }

  ::wasm::own<::wasm::Trap> trap;
  auto instance = ::wasm::Instance::make(store_.get(), module_.get(),
                                         imports.data(), &trap);
  if (!instance) return make_error(trap->message().get());
  ExportInfo exports(*module_, *instance);
  auto entry_point = exports.entryPoint();
  if (!entry_point) return make_error("No entry point");

  // FIXME Put result into the c++ heap instead of the stack?
  // int32_t result_start = exports.dataEnd();
  // if (result_start < 0) return make_error("No exported data_end");
  // if (static_cast<uint32_t>(result_start) > heap_->data_size())
  //  return make_error("data_end is out of bounds");

  // FIXME use a sensible or configurable max size here.
  int32_t result_start = exports.heapBase();
  if (static_cast<uint32_t>(result_start) > heap_->data_size())
    return make_error("heap_start is out of bounds");
  if (result_start < 0)
    return make_error("No exported or insufficient heap_base");
  int32_t max_len =
      std::min(4096, static_cast<int32_t>(heap_->data_size() - result_start));
  ::wasm::Val args[] = {::wasm::Val::i32(result_start),
                        ::wasm::Val::i32(max_len)};
  ::wasm::Val results[1];
  if (auto trap = entry_point->call(args, results)) {
    auto trace = trap->trace();
    for (auto& frame :
         base::make_iterator_range(trace.get(), trace.get() + trace.size()))
      std::cerr << "Function #" << frame->func_index() << "+"
                << frame->func_offset() << "\n";
    return make_error(std::string("Evaluation failed: ") +
                      trap->message().get());
  }

  std::string result;
  result.reserve(max_len);
  char* result_begin = heap_->data() + result_start;
  char* result_end = result_begin + std::min(static_cast<size_t>(max_len),
                                             heap_->data_size() - result_start);
  for (char c : base::make_iterator_range(result_begin, result_end)) {
    if (c == 0) break;
    result.push_back(c);
  }
  if (error_message) {
    *error_message = Nothing<std::string>();
  }
  return Just<std::string>(result);
}

void WasmEvaluator::dumpHeap() {
  std::cerr << "memory dump:\n";
  for (byte_t *b = heap_->data(), *e = heap_->data() + heap_->data_size();
       b != e; ++b) {
    byte_t c = *b;
    if (c != 0) {
      std::cerr << (b - heap_->data()) << ": ";
      if (c >= 33 && c < 127)
        std::cerr << c;
      else
        std::cerr << "0x" << std::hex << static_cast<int>(c);
      std::cerr << std::dec << "\n";
    }
  }
}

struct RemoteStore : public ::wasm::StoreImpl {
  explicit RemoteStore(v8::Isolate* isolate) { this->isolate_ = isolate; }
  static auto create(v8::Isolate* isolate) {
    return make_own(reinterpret_cast<::wasm::Store*>(new (std::nothrow)
                                                         RemoteStore(isolate)));
  }
  ~RemoteStore() {}
};

static const ::wasm::MemoryType* findMemoryImport(
    const ::wasm::ownvec<::wasm::ImportType>& imports) {
  for (auto& i : base::make_iterator_range(imports.get(),
                                           imports.get() + imports.size())) {
    if (i->type()->kind() != ::wasm::EXTERN_MEMORY) continue;
    return i->type()->memory();
  }
  return nullptr;
}

/*static*/
std::unique_ptr<WasmEvaluator> WasmEvaluator::Create(
    v8::Isolate* isolate, i::Vector<const byte> snippet,
    Maybe<std::string>* error_message) {
  auto make_error = [error_message](const std::string& message) {
    if (error_message) {
      *error_message = Just<std::string>(message);
    }
    return nullptr;
  };

  std::unique_ptr<WasmEvaluator> eval(new WasmEvaluator());
  eval->store_ = RemoteStore::create(isolate);
  if (!eval->store_) return make_error("Failed to create store");

  eval->getMemoryType_ =
      ::wasm::FuncType::make(::wasm::ownvec<::wasm::ValType>::make(
          ::wasm::ValType::make(::wasm::I32),
          ::wasm::ValType::make(::wasm::I32),
          ::wasm::ValType::make(::wasm::I32)));
  if (!eval->getMemoryType_)
    return make_error("Failed to allocate function type for getMemory");

  eval->logType_ = ::wasm::FuncType::make(
      ::wasm::ownvec<::wasm::ValType>::make<::wasm::own<::wasm::ValType>,
                                            ::wasm::own<::wasm::ValType>>(
          ::wasm::ValType::make(::wasm::I32),
          ::wasm::ValType::make(::wasm::I32)));
  if (!eval->logType_)
    return make_error("Failed to allocate function type for getMemory");

  //::wasm::own<::wasm::Trap> trap;
  auto snippet_vec = ::wasm::vec<byte_t>::make_uninitialized(snippet.size());
  std::copy(snippet.begin(), snippet.end(), snippet_vec.get());
  eval->module_ =
      ::wasm::Module::make(eval->store_.get(), snippet_vec /*, &trap*/);
  if (!eval->module_)
    return make_error(
        "Compiling the module failed" /*std::string(trap->message().get())*/);

  auto imports = eval->module_->imports();
  auto memory_import = findMemoryImport(imports);
  if (!memory_import) return make_error("No memory import found in module");

  auto mem_type = ::wasm::MemoryType::make(memory_import->limits());
  eval->heap_ = ::wasm::Memory::make(eval->store_.get(), mem_type.get());
  if (!eval->heap_) return make_error("Failed to create linear memory");
  return eval;
}
}  // namespace

MaybeHandle<String> DebugEvaluate(internal::Vector<const byte> snippet,
                                  Handle<WasmInstanceObject> debuggee_instance,
                                  WasmInterpreter::FramePtr frame,
                                  Maybe<std::string>* error_message) {
  // i::FLAG_expose_gc = true;
  // i::FLAG_experimental_wasm_anyref = true;
  // i::FLAG_experimental_wasm_bigint = true;
  // i::FLAG_experimental_wasm_mv = true;
  auto* api_isolate =
      reinterpret_cast<v8::Isolate*>(debuggee_instance->GetIsolate());

  auto eval = WasmEvaluator::Create(api_isolate, snippet, error_message);
  if (!eval) return {};

  auto result =
      eval.get()->evaluate(debuggee_instance, std::move(frame), error_message);
  if (result.IsNothing()) return {};

  auto repr = v8::String::NewFromUtf8(api_isolate, result.ToChecked().c_str(),
                                      v8::NewStringType::kNormal);
  if (repr.IsEmpty()) {
    if (error_message) {
      *error_message = Just<std::string>("Expression produced no result");
    }
    return {};
  }
  return Utils::OpenHandle(*repr.ToLocalChecked());
}
}  // namespace wasm
}  // namespace internal
}  // namespace v8
