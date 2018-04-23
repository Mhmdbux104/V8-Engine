// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-serialization.h"

#include <map>
#include <vector>

#include "include/v8.h"
#include "src/assembler-inl.h"
#include "src/code-stubs.h"
#include "src/external-reference-table.h"
#include "src/objects-inl.h"
#include "src/objects.h"
#include "src/snapshot/code-serializer.h"
#include "src/snapshot/serializer-common.h"
#include "src/utils.h"
#include "src/version.h"
#include "src/wasm/module-compiler.h"
#include "src/wasm/module-decoder.h"
#include "src/wasm/wasm-code-manager.h"
#include "src/wasm/wasm-module.h"
#include "src/wasm/wasm-objects-inl.h"
#include "src/wasm/wasm-objects.h"
#include "src/wasm/wasm-result.h"

namespace v8 {
namespace internal {
namespace wasm {

namespace {

// Start from 1 so an encoded stub id is not confused with an encoded builtin.
constexpr int kFirstStubId = 1;

// A WASM bundle contains two items; wire bytes, and compiled bytes.
enum ItemIds { kWasmWireBytesItemId, kWasmNativeModuleItemId };

constexpr uint32_t kWasmBundleType = v8::ValueSerializer::kWasmBundleType;
constexpr uint32_t kWasmVersionSizeInBytes =
    v8::ValueSerializer::kWasmVersionSizeInBytes;

void GetVersion(Isolate* isolate, uint8_t* version) {
  v8::ValueSerializer::BundleVersion(reinterpret_cast<v8::Isolate*>(isolate),
                                     kWasmBundleType, version);
}

bool IsSupportedVersion(Isolate* isolate, MemorySpan<const uint8_t> version) {
  if (version.size() != kWasmVersionSizeInBytes) return false;
  uint8_t current_version[kWasmVersionSizeInBytes];
  GetVersion(isolate, current_version);
  return memcmp(version.data(), current_version, kWasmVersionSizeInBytes) == 0;
}

// On Intel, call sites are encoded as a displacement. For linking and for
// serialization/deserialization, we want to store/retrieve a tag (the function
// index). On Intel, that means accessing the raw displacement. Everywhere else,
// that simply means accessing the target address.
void SetWasmCalleeTag(RelocInfo* rinfo, uint32_t tag) {
#if V8_TARGET_ARCH_X64 || V8_TARGET_ARCH_IA32
  *(reinterpret_cast<uint32_t*>(rinfo->target_address_address())) = tag;
#else
  Address addr = static_cast<Address>(tag);
  if (rinfo->rmode() == RelocInfo::EXTERNAL_REFERENCE) {
    rinfo->set_target_external_reference(addr, SKIP_ICACHE_FLUSH);
  } else {
    rinfo->set_target_address(addr, SKIP_WRITE_BARRIER, SKIP_ICACHE_FLUSH);
  }
#endif
}

uint32_t GetWasmCalleeTag(RelocInfo* rinfo) {
#if V8_TARGET_ARCH_X64 || V8_TARGET_ARCH_IA32
  return *(reinterpret_cast<uint32_t*>(rinfo->target_address_address()));
#else
  Address addr = rinfo->rmode() == RelocInfo::EXTERNAL_REFERENCE
                     ? rinfo->target_external_reference()
                     : rinfo->target_address();
  return static_cast<uint32_t>(addr);
#endif
}

// A ValueSerializer::Delegate implementation over a full-size buffer.
class SerializerDelegate : public v8::ValueSerializer::Delegate {
 public:
  SerializerDelegate(uint8_t* data, size_t size)
      : data_(data), size_(size), buffer_(nullptr), buffer_size_(0) {}

  // ValueSerializer::Delegate implementation.

  void ThrowDataCloneError(v8::Local<v8::String> message) override {
    UNREACHABLE();
  }

  bool StartBundle(uint32_t bundle_type,
                   MemorySpan<const uint8_t> version) override {
    DCHECK_EQ(kWasmBundleType, bundle_type);
    return version.size() != 0 && WriteBytes(version.data(), version.size());
  }

  bool StartItem(uint64_t item_id, size_t item_size,
                 v8::ValueSerializer::VersionPredicate predicate) override {
    DCHECK_IMPLIES(item_id == kWasmWireBytesItemId,
                   predicate == v8::ValueSerializer::VersionPredicate::kAlways);
    DCHECK_IMPLIES(
        item_id == kWasmNativeModuleItemId,
        predicate == v8::ValueSerializer::VersionPredicate::kIfVersionEquals);
    return item_size != 0 && WriteBytes(&item_size, sizeof(item_size));
  }

  MemorySpan<uint8_t> NextItemBuffer(size_t min_size) override {
    DCHECK_GE(size_, min_size);
    DCHECK_EQ(buffer_, nullptr);
    buffer_ = data_;
    buffer_size_ = size_ >= min_size ? min_size : 0;
    return MemorySpan<uint8_t>(buffer_, buffer_size_);
  }

  void ReleaseItemBuffer() override {
    DCHECK_NE(buffer_, nullptr);
    data_ = buffer_ + buffer_size_;
    size_ -= buffer_size_;
    buffer_ = nullptr;
    buffer_size_ = 0;
  }

  void EndItem() override {}

  bool EndBundle() override {
    return size_ == 0 &&                             // data entirely written
           buffer_ == nullptr && buffer_size_ == 0;  // buffer released
  }

 private:
  bool WriteBytes(const void* data, size_t size) {
    if (size > size_) return false;
    memcpy(data_, data, size);
    data_ += size;
    size_ -= size;
    return true;
  }

  uint8_t* data_;
  size_t size_;
  uint8_t* buffer_;
  size_t buffer_size_;
};

// Writer class to handle details of writing data using a serializer delegate.
class Writer {
 public:
  explicit Writer(v8::ValueSerializer::Delegate* delegate)
      : delegate_(delegate), bytes_written_(0) {}

  template <typename T>
  void Write(const T& value) {
    WriteBytes(reinterpret_cast<const uint8_t*>(&value), sizeof(T));
    if (FLAG_wasm_trace_serialization) {
      OFStream os(stdout);
      os << "wrote: " << (size_t)value << " sized: " << sizeof(T) << std::endl;
    }
  }

  void WriteVector(const Vector<const uint8_t> data) {
    WriteBytes(data.start(), data.size());
    if (FLAG_wasm_trace_serialization) {
      OFStream os(stdout);
      os << "wrote vector of " << data.size() << " elements" << std::endl;
    }
  }

  void Align(size_t alignment) {
    DCHECK_LE(alignment, kPointerSize);
    if (bytes_written_ % alignment) {
      size_t padding = alignment - bytes_written_ % alignment;
      uint8_t padding_bytes[kPointerSize] = {0};
      WriteBytes(padding_bytes, padding);
      if (FLAG_wasm_trace_serialization) {
        OFStream os(stdout);
        os << "wrote padding, sized: " << padding << std::endl;
      }
    }
  }

  size_t bytes_written() const { return bytes_written_; }

 private:
  void WriteBytes(const uint8_t* data, size_t size) {
    size_t to_write = size;
    while (to_write > 0) {
      if (buffer_.size() == 0) {
        MemorySpan<uint8_t> item_data = delegate_->NextItemBuffer(to_write);
        buffer_ = {item_data.data(), item_data.size()};
        if (buffer_.start() == nullptr) return;  // Out of space.
      }
      size_t to_copy = std::min(to_write, buffer_.size());
      memcpy(buffer_.start(), data, to_copy);
      to_write -= to_copy;
      data += to_copy;
      buffer_ = buffer_ + to_copy;
      if (buffer_.size() == 0) {
        delegate_->ReleaseItemBuffer();
      }
    }
    bytes_written_ += size;
  }

  v8::ValueSerializer::Delegate* delegate_;
  Vector<uint8_t> buffer_;
  size_t bytes_written_;
};

// A ValueDeserializer::Delegate implementation over a full-size buffer.
class DeserializerDelegate : public v8::ValueDeserializer::Delegate {
 public:
  DeserializerDelegate(const uint8_t* data, size_t size)
      : data_(data), size_(size), buffer_(nullptr), buffer_size_(0) {}

  // ValueDeserializer::Delegate implementation.

  MemorySpan<const uint8_t> OpenBundle(uint32_t bundle_type) override {
    DCHECK_EQ(kWasmBundleType, bundle_type);
    if (size_ < kWasmVersionSizeInBytes) return {nullptr, 0};
    const uint8_t* version = data_;
    data_ += kWasmVersionSizeInBytes;
    size_ -= kWasmVersionSizeInBytes;
    return {version, kWasmVersionSizeInBytes};
  }

  v8::Maybe<size_t> OpenItem(uint64_t item_id) override {
    size_t item_size;
    if (ReadBytes(&item_size, sizeof(item_size))) return Just(item_size);
    return v8::Nothing<size_t>();
  }

  MemorySpan<const uint8_t> NextItemBuffer() override {
    // Just return the whole buffer.
    buffer_ = data_;
    buffer_size_ = size_;
    data_ = nullptr;
    size_ = 0;
    return MemorySpan<const uint8_t>(buffer_, buffer_size_);
  }

  void ReleaseItemBuffer() override {
    buffer_ = nullptr;
    buffer_size_ = 0;
  }

  void CloseItem() override {
    DCHECK_EQ(0, size_);   // data entirely read
    DCHECK_NULL(buffer_);  // buffer released
    DCHECK_EQ(0, buffer_size_);
  }

  void CloseBundle() override {}

 private:
  bool ReadBytes(void* data, size_t size) {
    if (size > size_) return false;
    memcpy(data, data_, size);
    data_ += size;
    size_ -= size;
    return true;
  }

  const uint8_t* data_;
  size_t size_;
  const uint8_t* buffer_;
  size_t buffer_size_;
};

// Reader class to handle details of reading data using a deserializer delegate.
class Reader {
 public:
  explicit Reader(v8::ValueDeserializer::Delegate* delegate)
      : delegate_(delegate), bytes_read_(0) {}

  template <typename T>
  T Read() {
    T value;
    ReadBytes(reinterpret_cast<uint8_t*>(&value), sizeof(T));
    if (FLAG_wasm_trace_serialization) {
      OFStream os(stdout);
      os << "read: " << (size_t)value << " sized: " << sizeof(T) << std::endl;
    }
    return value;
  }

  void ReadVector(Vector<uint8_t> data) {
    ReadBytes(data.start(), data.size());
    if (FLAG_wasm_trace_serialization) {
      OFStream os(stdout);
      os << "read vector of " << data.size() << " elements" << std::endl;
    }
  }

  void Align(size_t alignment) {
    DCHECK_LE(alignment, kPointerSize);
    if (bytes_read_ % alignment) {
      size_t padding = alignment - bytes_read_ % alignment;
      uint8_t padding_bytes[kPointerSize];
      ReadBytes(padding_bytes, padding);
      if (FLAG_wasm_trace_serialization) {
        OFStream os(stdout);
        os << "read padding, sized: " << padding << std::endl;
      }
    }
  }

  size_t bytes_read() const { return bytes_read_; }

 private:
  void ReadBytes(uint8_t* data, size_t size) {
    size_t to_read = size;
    while (to_read > 0) {
      if (buffer_.size() == 0) {
        MemorySpan<const uint8_t> item_data = delegate_->NextItemBuffer();
        buffer_ = {item_data.data(), item_data.size()};
        if (buffer_.start() == nullptr) return;  // Out of data.
      }
      size_t to_copy = std::min(to_read, buffer_.size());
      memcpy(data, buffer_.start(), to_copy);
      to_read -= to_copy;
      data += to_copy;
      buffer_ = buffer_ + to_copy;
      if (buffer_.size() == 0) {
        delegate_->ReleaseItemBuffer();
      }
    }
    bytes_read_ += size;
  }

  v8::ValueDeserializer::Delegate* delegate_;
  Vector<const uint8_t> buffer_;
  size_t bytes_read_;
};

}  // namespace

class V8_EXPORT_PRIVATE NativeModuleSerializer {
 public:
  NativeModuleSerializer() = delete;
  NativeModuleSerializer(Isolate*, const NativeModule*);
  size_t Measure() const;
  bool Write(v8::ValueSerializer::Delegate* delegate);

 private:
  static constexpr size_t kHeaderSize =
      sizeof(uint32_t) +  // native_module_->FunctionCount()
      sizeof(uint32_t);   // native_module_->num_imported_functions()

  static constexpr size_t kCodeHeaderSize =
      sizeof(size_t) +         // offset of constant pool
      sizeof(size_t) +         // offset of safepoint table
      sizeof(size_t) +         // offset of handler table
      sizeof(uint32_t) +       // stack slots
      sizeof(size_t) +         // code size
      sizeof(size_t) +         // reloc size
      sizeof(size_t) +         // source positions size
      sizeof(size_t) +         // protected instructions size
      sizeof(WasmCode::Tier);  // tier

  size_t MeasureCode(const WasmCode*) const;
  size_t MeasureCopiedStubs() const;

  void WriteHeader(Writer* writer);
  void WriteCopiedStubs(Writer* writer);
  void WriteCode(const WasmCode*, Writer* writer);
  uint32_t EncodeBuiltinOrStub(Address);

  Isolate* const isolate_;
  const NativeModule* const native_module_;

  // wasm and copied stubs reverse lookup
  std::map<Address, uint32_t> wasm_targets_lookup_;
  // immovable builtins and runtime entries lookup
  std::map<Address, uint32_t> reference_table_lookup_;
  std::map<Address, uint32_t> stub_lookup_;
  std::map<Address, uint32_t> builtin_lookup_;
};

NativeModuleSerializer::NativeModuleSerializer(Isolate* isolate,
                                               const NativeModule* module)
    : isolate_(isolate), native_module_(module) {
  DCHECK_NOT_NULL(isolate_);
  DCHECK_NOT_NULL(native_module_);
  // TODO(mtrofin): persist the export wrappers. Ideally, we'd only persist
  // the unique ones, i.e. the cache.
  ExternalReferenceTable* table = isolate_->heap()->external_reference_table();
  for (uint32_t i = 0; i < table->size(); ++i) {
    Address addr = table->address(i);
    reference_table_lookup_.insert(std::make_pair(addr, i));
  }
  // defer populating the stub_lookup_ to when we write the stubs
  for (auto pair : native_module_->trampolines_) {
    v8::internal::Code* code = Code::GetCodeFromTargetAddress(pair.first);
    int builtin_index = code->builtin_index();
    if (builtin_index >= 0) {
      uint32_t tag = static_cast<uint32_t>(builtin_index);
      builtin_lookup_.insert(std::make_pair(pair.second, tag));
    }
  }
}

void NativeModuleSerializer::WriteHeader(Writer* writer) {
  writer->Write(native_module_->FunctionCount());
  writer->Write(native_module_->num_imported_functions());
}

size_t NativeModuleSerializer::MeasureCode(const WasmCode* code) const {
  return code->instructions().size() +            // code
         code->reloc_info().size() +              // reloc info
         code->source_positions().size() +        // source pos.
         code->protected_instructions().size() *  // protected inst.
             sizeof(trap_handler::ProtectedInstructionData);
}

size_t NativeModuleSerializer::MeasureCopiedStubs() const {
  size_t ret = sizeof(uint32_t);  // number of stubs
  for (auto pair : native_module_->trampolines_) {
    v8::internal::Code* code = Code::GetCodeFromTargetAddress(pair.first);
    int builtin_index = code->builtin_index();
    if (builtin_index < 0) ret += sizeof(uint32_t);
  }
  return ret;
}

size_t NativeModuleSerializer::Measure() const {
  size_t ret = kHeaderSize + MeasureCopiedStubs();
  uint32_t total_fns = native_module_->FunctionCount();
  uint32_t first_wasm_fn = native_module_->num_imported_functions();
  for (uint32_t i = first_wasm_fn; i < total_fns; ++i) {
    ret += kCodeHeaderSize;
    ret = RoundUp(ret, kPointerSize);  // code must be aligned.
    ret += MeasureCode(native_module_->GetCode(i));
  }
  return ret;
}

void NativeModuleSerializer::WriteCopiedStubs(Writer* writer) {
  // We buffer all the stubs together, because they are very likely
  // few and small. Each stub is buffered like a WasmCode would,
  // and in addition prefaced by its stub key. The whole section is prefaced
  // by the number of stubs.
  size_t buff_size = MeasureCopiedStubs();
  writer->Write(
      static_cast<uint32_t>((buff_size - sizeof(uint32_t)) / sizeof(uint32_t)));
  uint32_t stub_id = kFirstStubId;

  for (auto pair : native_module_->trampolines_) {
    v8::internal::Code* code = Code::GetCodeFromTargetAddress(pair.first);
    int builtin_index = code->builtin_index();
    if (builtin_index < 0) {
      stub_lookup_.insert(std::make_pair(pair.second, stub_id));
      writer->Write(code->stub_key());
      ++stub_id;
    }
  }
}

void NativeModuleSerializer::WriteCode(const WasmCode* code, Writer* writer) {
  // Write the code header.
  writer->Write(code->constant_pool_offset());
  writer->Write(code->safepoint_table_offset());
  writer->Write(code->handler_table_offset());
  writer->Write(code->stack_slots());
  writer->Write(code->instructions().size());
  writer->Write(code->reloc_info().size());
  writer->Write(code->source_positions().size());
  writer->Write(code->protected_instructions().size());
  writer->Write(code->tier());
  writer->Align(kPointerSize);

  // Copy the code and relocate it.
  std::vector<uint8_t> relocated_code(
      code->instructions().start(),
      code->instructions().start() + code->instructions().size());
  int mask = RelocInfo::ModeMask(RelocInfo::CODE_TARGET) |
             RelocInfo::ModeMask(RelocInfo::WASM_CALL) |
             RelocInfo::ModeMask(RelocInfo::RUNTIME_ENTRY) |
             RelocInfo::ModeMask(RelocInfo::EXTERNAL_REFERENCE);
  RelocIterator orig_iter(code->instructions(), code->reloc_info(),
                          code->constant_pool(), mask);
  for (RelocIterator iter({relocated_code.data(), code->instructions().size()},
                          code->reloc_info(),
                          reinterpret_cast<Address>(relocated_code.data()) +
                              code->constant_pool_offset(),
                          mask);
       !iter.done(); iter.next(), orig_iter.next()) {
    RelocInfo::Mode mode = orig_iter.rinfo()->rmode();
    switch (mode) {
      case RelocInfo::CODE_TARGET: {
        Address orig_target = orig_iter.rinfo()->target_address();
        uint32_t tag = EncodeBuiltinOrStub(orig_target);
        SetWasmCalleeTag(iter.rinfo(), tag);
      } break;
      case RelocInfo::WASM_CALL: {
        Address orig_target = orig_iter.rinfo()->wasm_call_address();
        uint32_t tag = wasm_targets_lookup_[orig_target];
        SetWasmCalleeTag(iter.rinfo(), tag);
      } break;
      case RelocInfo::RUNTIME_ENTRY: {
        Address orig_target = orig_iter.rinfo()->target_address();
        auto ref_iter = reference_table_lookup_.find(orig_target);
        DCHECK(ref_iter != reference_table_lookup_.end());
        uint32_t tag = ref_iter->second;
        SetWasmCalleeTag(iter.rinfo(), tag);
      } break;
      case RelocInfo::EXTERNAL_REFERENCE: {
        Address orig_target = orig_iter.rinfo()->target_external_reference();
        auto ref_iter = reference_table_lookup_.find(orig_target);
        DCHECK(ref_iter != reference_table_lookup_.end());
        uint32_t tag = ref_iter->second;
        SetWasmCalleeTag(iter.rinfo(), tag);
      } break;
      default:
        UNREACHABLE();
    }
  }

  // Write the relocated code.
  writer->WriteVector({relocated_code.data(), relocated_code.size()});

  writer->WriteVector(code->reloc_info());
  writer->WriteVector(code->source_positions());
  writer->WriteVector(
      {reinterpret_cast<const uint8_t*>(code->protected_instructions().data()),
       sizeof(trap_handler::ProtectedInstructionData) *
           code->protected_instructions().size()});
}

uint32_t NativeModuleSerializer::EncodeBuiltinOrStub(Address address) {
  auto builtin_iter = builtin_lookup_.find(address);
  uint32_t tag = 0;
  if (builtin_iter != builtin_lookup_.end()) {
    uint32_t id = builtin_iter->second;
    DCHECK_LT(id, std::numeric_limits<uint16_t>::max());
    tag = id << 16;
  } else {
    auto stub_iter = stub_lookup_.find(address);
    DCHECK(stub_iter != stub_lookup_.end());
    uint32_t id = stub_iter->second;
    DCHECK_LT(id, std::numeric_limits<uint16_t>::max());
    tag = id & 0x0000FFFF;
  }
  return tag;
}

bool NativeModuleSerializer::Write(v8::ValueSerializer::Delegate* delegate) {
  Writer writer(delegate);
  WriteHeader(&writer);
  WriteCopiedStubs(&writer);

  uint32_t total_fns = native_module_->FunctionCount();
  uint32_t first_wasm_fn = native_module_->num_imported_functions();
  for (uint32_t i = first_wasm_fn; i < total_fns; ++i) {
    const WasmCode* code = native_module_->GetCode(i);
    WriteCode(code, &writer);
  }

  return writer.bytes_written() == Measure();
}

// This legacy function only writes the compiled module bytes. Wire bytes are
// serialized separately.
std::pair<std::unique_ptr<const uint8_t[]>, size_t> SerializeNativeModule(
    Isolate* isolate, Handle<WasmCompiledModule> compiled_module) {
  NativeModule* native_module = compiled_module->GetNativeModule();
  NativeModuleSerializer serializer(isolate, native_module);
  size_t measured_size = serializer.Measure();
  size_t buffer_size =
      kWasmVersionSizeInBytes + sizeof(measured_size) + measured_size;
  std::unique_ptr<uint8_t[]> buffer(new uint8_t[buffer_size]);
  SerializerDelegate delegate(buffer.get(), buffer_size);

  uint8_t current_version[kWasmVersionSizeInBytes];
  GetVersion(isolate, current_version);
  if (!delegate.StartBundle(kWasmBundleType,
                            {current_version, kWasmVersionSizeInBytes})) {
    return {};
  }

  if (!delegate.StartItem(
          kWasmNativeModuleItemId, measured_size,
          v8::ValueSerializer::VersionPredicate::kIfVersionEquals)) {
    return {};
  }

  if (!serializer.Write(&delegate)) return {};

  delegate.EndItem();
  if (!delegate.EndBundle()) return {};

  return {std::move(buffer), buffer_size};
}

// This function delegates to the embedder and serializes wire bytes and
// compiled bytes as a single bundle.
bool SerializeNativeModule(Isolate* isolate,
                           Handle<WasmCompiledModule> compiled_module,
                           v8::ValueSerializer::Delegate* delegate) {
  uint8_t current_version[kWasmVersionSizeInBytes];
  GetVersion(isolate, current_version);
  if (!delegate->StartBundle(kWasmBundleType,
                             {current_version, kWasmVersionSizeInBytes})) {
    return false;
  }

  // Write wire bytes.
  {
    Handle<String> module_bytes(compiled_module->shared()->module_bytes());
    int wire_size = module_bytes->length();
    std::vector<uint8_t> wire_bytes(wire_size, 0);
    String::WriteToFlat(*module_bytes, wire_bytes.data(), 0, wire_size);

    if (!delegate->StartItem(kWasmWireBytesItemId, wire_size,
                             v8::ValueSerializer::VersionPredicate::kAlways)) {
      return false;
    }

    Writer writer(delegate);
    writer.WriteVector({wire_bytes.data(), wire_bytes.size()});

    delegate->EndItem();
  }
  // Write compiled bytes.
  {
    NativeModule* native_module = compiled_module->GetNativeModule();
    NativeModuleSerializer serializer(isolate, native_module);
    size_t measured_size = serializer.Measure();

    if (!delegate->StartItem(
            kWasmNativeModuleItemId, measured_size,
            v8::ValueSerializer::VersionPredicate::kIfVersionEquals)) {
      return false;
    }

    if (!serializer.Write(delegate)) return false;

    delegate->EndItem();
  }

  if (!delegate->EndBundle()) return false;

  return true;
}

class V8_EXPORT_PRIVATE NativeModuleDeserializer {
 public:
  NativeModuleDeserializer() = delete;
  NativeModuleDeserializer(Isolate*, NativeModule*);
  bool Read(Reader* reader);

 private:
  bool ReadHeader(Reader* reader);
  bool ReadCode(uint32_t fn_index, Reader* reader);
  bool ReadStubs(Reader* reader);
  Address GetTrampolineOrStubFromTag(uint32_t tag);

  Isolate* const isolate_;
  NativeModule* const native_module_;
  std::vector<Address> stubs_;
};

NativeModuleDeserializer::NativeModuleDeserializer(Isolate* isolate,
                                                   NativeModule* native_module)
    : isolate_(isolate), native_module_(native_module) {
  DCHECK_NOT_NULL(isolate_);
  DCHECK_NOT_NULL(native_module_);
}

bool NativeModuleDeserializer::ReadHeader(Reader* reader) {
  size_t functions = reader->Read<uint32_t>();
  size_t imports = reader->Read<uint32_t>();
  return functions == native_module_->FunctionCount() &&
         imports == native_module_->num_imported_functions();
}

bool NativeModuleDeserializer::ReadStubs(Reader* reader) {
  size_t num_stubs = reader->Read<uint32_t>();
  stubs_.reserve(num_stubs);
  for (size_t i = 0; i < num_stubs; ++i) {
    uint32_t key = reader->Read<uint32_t>();
    v8::internal::Code* stub =
        *(v8::internal::CodeStub::GetCode(isolate_, key).ToHandleChecked());
    stubs_.push_back(native_module_->GetLocalAddressFor(handle(stub)));
  }
  return true;
}

bool NativeModuleDeserializer::ReadCode(uint32_t fn_index, Reader* reader) {
  size_t constant_pool_offset = reader->Read<size_t>();
  size_t safepoint_table_offset = reader->Read<size_t>();
  size_t handler_table_offset = reader->Read<size_t>();
  uint32_t stack_slot_count = reader->Read<uint32_t>();
  size_t code_size = reader->Read<size_t>();
  size_t reloc_size = reader->Read<size_t>();
  size_t source_pos_size = reader->Read<size_t>();
  size_t protected_instructions_size = reader->Read<size_t>();
  WasmCode::Tier tier = reader->Read<WasmCode::Tier>();
  reader->Align(kPointerSize);

  std::shared_ptr<ProtectedInstructions> protected_instructions(
      new ProtectedInstructions(protected_instructions_size));
  DCHECK_EQ(protected_instructions_size, protected_instructions->size());

  std::unique_ptr<uint8_t[]> code;
  if (code_size > 0) {
    code.reset(new uint8_t[code_size]);
    reader->ReadVector({code.get(), code_size});
  }
  std::unique_ptr<uint8_t[]> reloc_info;
  if (reloc_size > 0) {
    reloc_info.reset(new uint8_t[reloc_size]);
    reader->ReadVector({reloc_info.get(), reloc_size});
  }
  std::unique_ptr<uint8_t[]> source_pos;
  if (source_pos_size > 0) {
    source_pos.reset(new uint8_t[source_pos_size]);
    reader->ReadVector({source_pos.get(), source_pos_size});
  }
  WasmCode* wasm_code = native_module_->AddOwnedCode(
      Vector<uint8_t>(code.get(), code_size), std::move(reloc_info), reloc_size,
      std::move(source_pos), source_pos_size, Just(fn_index),
      WasmCode::kFunction, constant_pool_offset, stack_slot_count,
      safepoint_table_offset, handler_table_offset, protected_instructions,
      tier, WasmCode::kNoFlushICache);
  native_module_->code_table_[fn_index] = wasm_code;

  // now relocate the code
  int mask = RelocInfo::ModeMask(RelocInfo::EMBEDDED_OBJECT) |
             RelocInfo::ModeMask(RelocInfo::CODE_TARGET) |
             RelocInfo::ModeMask(RelocInfo::RUNTIME_ENTRY) |
             RelocInfo::ModeMask(RelocInfo::EXTERNAL_REFERENCE);
  for (RelocIterator iter(wasm_code->instructions(), wasm_code->reloc_info(),
                          wasm_code->constant_pool(), mask);
       !iter.done(); iter.next()) {
    RelocInfo::Mode mode = iter.rinfo()->rmode();
    switch (mode) {
      case RelocInfo::EMBEDDED_OBJECT: {
        // We only expect {undefined}. We check for that when we add code.
        iter.rinfo()->set_target_object(isolate_->heap()->undefined_value(),
                                        SKIP_WRITE_BARRIER, SKIP_ICACHE_FLUSH);
        break;
      }
      case RelocInfo::CODE_TARGET: {
        uint32_t tag = GetWasmCalleeTag(iter.rinfo());
        Address target = GetTrampolineOrStubFromTag(tag);
        iter.rinfo()->set_target_address(target, SKIP_WRITE_BARRIER,
                                         SKIP_ICACHE_FLUSH);
        break;
      }
      case RelocInfo::RUNTIME_ENTRY: {
        uint32_t tag = GetWasmCalleeTag(iter.rinfo());
        Address address =
            isolate_->heap()->external_reference_table()->address(tag);
        iter.rinfo()->set_target_runtime_entry(address, SKIP_WRITE_BARRIER,
                                               SKIP_ICACHE_FLUSH);
        break;
      }
      case RelocInfo::EXTERNAL_REFERENCE: {
        uint32_t tag = GetWasmCalleeTag(iter.rinfo());
        Address address =
            isolate_->heap()->external_reference_table()->address(tag);
        iter.rinfo()->set_target_external_reference(address, SKIP_ICACHE_FLUSH);
        break;
      }
      default:
        UNREACHABLE();
    }
  }
  // Flush the i-cache here instead of in AddOwnedCode, to include the changes
  // made while iterating over the RelocInfo above.
  Assembler::FlushICache(wasm_code->instructions().start(),
                         wasm_code->instructions().size());

  if (protected_instructions_size > 0) {
    reader->ReadVector(
        {reinterpret_cast<uint8_t*>(protected_instructions->data()),
         sizeof(trap_handler::ProtectedInstructionData) *
             protected_instructions->size()});
  }
  return true;
}

Address NativeModuleDeserializer::GetTrampolineOrStubFromTag(uint32_t tag) {
  if ((tag & 0x0000FFFF) == 0) {
    int builtin_id = static_cast<int>(tag >> 16);
    v8::internal::Code* builtin = isolate_->builtins()->builtin(builtin_id);
    return native_module_->GetLocalAddressFor(handle(builtin));
  } else {
    DCHECK_EQ(tag & 0xFFFF0000, 0);
    return stubs_[tag - kFirstStubId];
  }
}

bool NativeModuleDeserializer::Read(Reader* reader) {
  if (!ReadHeader(reader)) return false;
  if (!ReadStubs(reader)) return false;
  uint32_t total_fns = native_module_->FunctionCount();
  uint32_t first_wasm_fn = native_module_->num_imported_functions();
  for (uint32_t i = first_wasm_fn; i < total_fns; ++i) {
    if (!ReadCode(i, reader)) return false;
  }
  return true;
}

namespace {

// Helper function that uses wire bytes to reconstitute the module, and a
// deserializer delegate to read the compiled bytes.
MaybeHandle<WasmCompiledModule> DeserialzeCompiledBytes(
    Isolate* isolate, v8::ValueDeserializer::Delegate* delegate,
    Vector<const byte> wire_bytes) {
  ModuleResult decode_result =
      SyncDecodeWasmModule(isolate, wire_bytes.start(), wire_bytes.end(), false,
                           i::wasm::kWasmOrigin);
  if (!decode_result.ok()) return {};
  CHECK_NOT_NULL(decode_result.val);
  Handle<String> module_bytes =
      isolate->factory()
          ->NewStringFromOneByte(
              {wire_bytes.start(), static_cast<size_t>(wire_bytes.length())},
              TENURED)
          .ToHandleChecked();
  DCHECK(module_bytes->IsSeqOneByteString());
  // The {module_wrapper} will take ownership of the {WasmModule} object,
  // and it will be destroyed when the GC reclaims the wrapper object.
  Handle<WasmModuleWrapper> module_wrapper =
      WasmModuleWrapper::From(isolate, decode_result.val.release());
  Handle<Script> script = CreateWasmScript(isolate, wire_bytes);
  Handle<WasmSharedModuleData> shared = WasmSharedModuleData::New(
      isolate, module_wrapper, Handle<SeqOneByteString>::cast(module_bytes),
      script, Handle<ByteArray>::null());
  int export_wrappers_size =
      static_cast<int>(shared->module()->num_exported_functions);
  Handle<FixedArray> export_wrappers = isolate->factory()->NewFixedArray(
      static_cast<int>(export_wrappers_size), TENURED);

  Handle<WasmCompiledModule> compiled_module =
      WasmCompiledModule::New(isolate, shared->module(), export_wrappers,
                              trap_handler::IsTrapHandlerEnabled());
  compiled_module->set_shared(*shared);
  script->set_wasm_compiled_module(*compiled_module);
  NativeModuleDeserializer deserializer(isolate,
                                        compiled_module->GetNativeModule());

  // Use the delegate to deserialize the compiled bytes.
  v8::Maybe<size_t> item_size = delegate->OpenItem(kWasmNativeModuleItemId);
  if (item_size.IsNothing()) return {};

  Reader reader(delegate);
  if (!deserializer.Read(&reader)) return {};
  delegate->CloseItem();

  // TODO(6792): Wrappers below might be cloned using {Factory::CopyCode}. This
  // requires unlocking the code space here. This should be moved into the
  // allocator eventually.
  CodeSpaceMemoryModificationScope modification_scope(isolate->heap());
  CompileJsToWasmWrappers(isolate, compiled_module, isolate->counters());
  WasmCompiledModule::ReinitializeAfterDeserialization(isolate,
                                                       compiled_module);
  return compiled_module;
}

}  // namespace

MaybeHandle<WasmCompiledModule> DeserializeNativeModule(
    Isolate* isolate, v8::ValueDeserializer::Delegate* delegate) {
  if (!IsWasmCodegenAllowed(isolate, isolate->native_context())) {
    return {};
  }
  v8::MemorySpan<const uint8_t> version = delegate->OpenBundle(kWasmBundleType);
  if (!IsSupportedVersion(isolate, version)) {
    return {};
  }
  v8::Maybe<size_t> wire_bytes_size = delegate->OpenItem(kWasmWireBytesItemId);
  if (wire_bytes_size.IsNothing()) return {};

  std::vector<uint8_t> wire_bytes(wire_bytes_size.FromJust(), 0);
  Reader reader(delegate);
  reader.ReadVector({wire_bytes.data(), wire_bytes_size.FromJust()});
  delegate->CloseItem();

  MaybeHandle<WasmCompiledModule> result = DeserialzeCompiledBytes(
      isolate, delegate, {wire_bytes.data(), wire_bytes_size.FromJust()});

  delegate->CloseBundle();
  return result;
}

MaybeHandle<WasmCompiledModule> DeserializeNativeModule(
    Isolate* isolate, Vector<const uint8_t> data,
    Vector<const uint8_t> wire_bytes) {
  if (!IsWasmCodegenAllowed(isolate, isolate->native_context())) {
    return {};
  }
  DeserializerDelegate delegate(data.start(), data.size());
  v8::MemorySpan<const uint8_t> version = delegate.OpenBundle(kWasmBundleType);
  if (!IsSupportedVersion(isolate, version)) {
    return {};
  }

  MaybeHandle<WasmCompiledModule> result =
      DeserialzeCompiledBytes(isolate, &delegate, wire_bytes);

  delegate.CloseBundle();
  return result;
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
