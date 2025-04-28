// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-import-wrapper-cache.h"

#include <vector>

#include "src/codegen/assembler-inl.h"
#include "src/codegen/flush-instruction-cache.h"
#include "src/common/code-memory-access-inl.h"
#include "src/compiler/wasm-compiler.h"
#include "src/wasm/compilation-environment-inl.h"
#include "src/wasm/function-compiler.h"
#include "src/wasm/std-object-sizes.h"
#include "src/wasm/wasm-code-manager.h"
#include "src/wasm/wasm-code-pointer-table-inl.h"
#include "src/wasm/wasm-engine.h"

namespace v8::internal::wasm {

WasmWrapperCodePointer::WasmWrapperCodePointer(Address addr,
                                               uint64_t signature_hash)
    : code_pointer_(
          GetProcessWideWasmCodePointerTable()->AllocateAndInitializeEntry(
              addr, signature_hash)) {}

WasmWrapperCodePointer::~WasmWrapperCodePointer() {
  if (code_) {
    WasmCode* wasm_code = code_.load();
    WasmCode::DecrementRefCount({&wasm_code, 1});
  }
  GetProcessWideWasmCodePointerTable()->FreeEntry(code_pointer_);
}

void WasmWrapperCodePointer::set_code(WasmCode* code) {
  code->DcheckRefCountIsOne();
  code_.store(code);
}

// WasmCode* WasmImportWrapperCache::ModificationScope::operator[](
//     const CacheKey& key) {
//   return cache_->entry_map_[key];
// }

// The wrapper cache is shared per-process; but it is initialized on demand, and
// this action is triggered by some isolate; so we use this isolate for error
// reporting and running GCs if required.
void WasmImportWrapperCache::LazyInitialize(Isolate* triggering_isolate) {
  base::MutexGuard lock(&mutex_);
  if (code_allocator_.get() != nullptr) return;  // Already initialized.
  // Most wrappers are small (200-300 bytes), most modules don't need many.
  // 32K is enough for ~100 wrappers.
  static constexpr size_t kInitialReservationSize = 1 << 15;
  // See {NewNativeModule} for reasoning.
  static constexpr int kAllocationRetries = 2;
  VirtualMemory code_space;
  for (int retries = 0;; ++retries) {
    code_space = GetWasmCodeManager()->TryAllocate(kInitialReservationSize);
    if (code_space.IsReserved()) break;
    if (retries == kAllocationRetries) {
      V8::FatalProcessOutOfMemory(
          triggering_isolate,
          "Failed to allocate code space for import wrappers");
      UNREACHABLE();
    }
    triggering_isolate->heap()->MemoryPressureNotification(
        MemoryPressureLevel::kCritical, true);
  }
  code_allocator_.reset(
      new WasmCodeAllocator(triggering_isolate->async_counters()));
  base::AddressRegion initial_region = code_space.region();
  code_allocator_->Init(std::move(code_space));
  code_allocator_->InitializeCodeRange(nullptr, initial_region);
}

WasmCode* WasmImportWrapperCache::ModificationScope::AddWrapper(
    const CacheKey& key, WasmCompilationResult result, WasmCode::Kind kind,
    uint64_t signature_hash) {
  cache_->mutex_.AssertHeld();
  // Equivalent of NativeModule::AddCode().
  const CodeDesc& desc = result.code_desc;
  base::Vector<uint8_t> code_space =
      cache_->code_allocator_->AllocateForWrapper(desc.instr_size);

  // Equivalent of NativeModule::AddCodeWithCodeSpace().
  base::Vector<uint8_t> reloc_info{
      desc.buffer + desc.buffer_size - desc.reloc_size,
      static_cast<size_t>(desc.reloc_size)};
  // Contrary to the NativeModule, we don't track code size here, because we
  // have no source to attribute it to.
  const int safepoint_table_offset =
      desc.safepoint_table_size == 0 ? 0 : desc.safepoint_table_offset;
  const int handler_table_offset = desc.handler_table_offset;
  const int constant_pool_offset = desc.constant_pool_offset;
  const int code_comments_offset = desc.code_comments_offset;
  const int instr_size = desc.instr_size;
  {
    WritableJitAllocation jit_allocation =
        ThreadIsolation::RegisterJitAllocation(
            reinterpret_cast<Address>(code_space.begin()), code_space.size(),
            ThreadIsolation::JitAllocationType::kWasmCode, true);
    jit_allocation.CopyCode(0, desc.buffer, desc.instr_size);

    intptr_t delta = code_space.begin() - desc.buffer;
    Address code_start = reinterpret_cast<Address>(code_space.begin());
    Address constant_pool_start = code_start + constant_pool_offset;
    for (WritableRelocIterator it(jit_allocation, code_space, reloc_info,
                                  constant_pool_start, RelocInfo::kApplyMask);
         !it.done(); it.next()) {
      // Wrappers should contain no direct calls to Wasm functions.
      DCHECK(!RelocInfo::IsWasmCall(it.rinfo()->rmode()));
      // Wrappers should not call builtins via a Wasm jump table.
      DCHECK(!RelocInfo::IsWasmStubCall(it.rinfo()->rmode()));
      it.rinfo()->apply(delta);
    }
  }
  FlushInstructionCache(code_space.begin(), code_space.size());
  const int frame_slot_count = result.frame_slot_count;
  const int ool_spill_count = result.ool_spill_count;
  constexpr bool frame_has_feedback_slot = false;
  WasmCode* code = new WasmCode{nullptr /* no NativeModule */,
                                kAnonymousFuncIndex,
                                code_space,
                                frame_slot_count,
                                ool_spill_count,
                                result.tagged_parameter_slots,
                                safepoint_table_offset,
                                handler_table_offset,
                                constant_pool_offset,
                                code_comments_offset,
                                instr_size,
                                result.protected_instructions_data.as_vector(),
                                reloc_info,
                                result.source_positions.as_vector(),
                                result.inlining_positions.as_vector(),
                                result.deopt_data.as_vector(),
                                kind,
                                ExecutionTier::kNone,
                                wasm::kNotForDebugging,
                                signature_hash,
                                frame_has_feedback_slot};

  code->Validate();
  // As an optimization, we assume that wrappers are allocated in increasing
  // memory locations.
  std::map<Address, WasmCode*>& codes = cache_->codes_;
  codes.emplace_hint(codes.end(), code->instruction_start(), code);
  return code;
}

void WasmImportWrapperCache::LogForIsolate(Isolate* isolate) {
  base::MutexGuard lock(&mutex_);
  for (const auto& entry : codes_) {
    entry.second->LogCode(isolate, "", -1);  // No source URL, no ScriptId.
  }
}

void WasmImportWrapperCache::Free(std::vector<WasmCode*>& wrappers) {
  base::MutexGuard lock(&mutex_);
  if (codes_.empty() || wrappers.empty()) return;
  // {WasmCodeAllocator::FreeCode()} wants code objects to be sorted.
  std::sort(wrappers.begin(), wrappers.end(), [](WasmCode* a, WasmCode* b) {
    return a->instruction_start() < b->instruction_start();
  });
  // Possible future optimization: if the size of {wrappers} is very small,
  // don't allocate the set, use linear scan instead.
  std::unordered_set<WasmCode*> fastset;
  for (WasmCode* wrapper : wrappers) {
    codes_.erase(wrapper->instruction_start());
  }
  // TODO(sroettger): avoid this loop on every free
  for (auto it = code_pointer_map_.begin(); it != code_pointer_map_.end();) {
    if (it->second.expired()) {
      it = code_pointer_map_.erase(it);
    } else {
      it++;
    }
  }
  code_allocator_->FreeCode(base::VectorOf(wrappers));
  for (WasmCode* wrapper : wrappers) {
    // TODO(407003348): Drop this check if it doesn't trigger in the wild.
    CHECK_EQ(wrapper->ref_count_bitfield_.load(std::memory_order_acquire),
             WasmCode::kIsDyingMask);
    delete wrapper;
  }
  // Make sure nobody tries to access stale pointers.
  wrappers.clear();
}

// TODO(sroettger): should this always return an optional WasmCode too? And
// should it get a CodeRefScope as a parameter?
std::shared_ptr<WasmWrapperCodePointer> WasmImportWrapperCache::Get(
    Isolate* isolate, ImportCallKind kind, CanonicalTypeIndex type_index,
    int expected_arity, Suspend suspend, const wasm::CanonicalSig* sig) {
  CacheKeyWithIsolate cache_key_with_isolate(isolate, kind, type_index,
                                             expected_arity, suspend);
  // TODO(sroettger): it still needs the right signature_hash.
  // if (kind == ImportCallKind::kRuntimeTypeError) {
  //   // Use a dummy cache key since these are never compiled.
  //   // TODO(sroettger): check this assumption.
  //   cache_key_with_isolate = CacheKeyWithIsolate{isolate, kind,
  //   CanonicalTypeIndex::Invalid(), 0, Suspend::kNoSuspend};
  // }

  {
    base::MutexGuard lock(&mutex_);

    auto it = code_pointer_map_.find(cache_key_with_isolate);
    if (it != code_pointer_map_.end() && !it->second.expired()) {
      return it->second.lock();
    }

    // TODO(sroettger) check UseGenericWrapper()
    if (kind == ImportCallKind::kJSFunctionArityMatch ||
        kind == ImportCallKind::kJSFunctionArityMismatch) {
      Builtin builtin = IsJSCompatibleSignature(sig)
                            ? Builtin::kWasmToJsWrapperAsm
                            : Builtin::kWasmToJsWrapperInvalidSig;
      std::shared_ptr<WasmWrapperCodePointer> code_pointer =
          std::make_shared<WasmWrapperCodePointer>(
              Builtins::EntryOf(builtin, isolate), sig->signature_hash());
      code_pointer_map_[cache_key_with_isolate] = code_pointer;
      return code_pointer;
    }
  }

  // TODO(sroettger): source_positions
  return GetCompiled(isolate, kind, type_index, expected_arity, suspend, sig,
                     false);

  // // For most cases, we keep the lock and allocate and initialize a new entry
  // // here.
  // Builtin builtin;
  // switch (kind) {
  //   case ImportCallKind::kJSFunctionArityMatch:
  //   case ImportCallKind::kJSFunctionArityMismatch:
  //   case ImportCallKind::kRuntimeTypeError:
  //     builtin = IsJSCompatibleSignature(sig)
  //                   ? Builtin::kWasmToJsWrapperAsm
  //                   : Builtin::kWasmToJsWrapperInvalidSig;
  //     break;
  //   case ImportCallKind::kLinkError:
  //   case ImportCallKind::kWasmToJSFastApi:
  //   case ImportCallKind::kWasmToWasm:
  //     UNREACHABLE();
  //   case ImportCallKind::kWasmToCapi:
  //     // Use GetCompiled()
  //     UNREACHABLE();
  // }

  // std::shared_ptr<WasmWrapperCodePointer> code_pointer =
  //     std::make_shared<WasmWrapperCodePointer>(
  //         Builtins::EntryOf(builtin, isolate), sig->signature_hash());
  // code_pointer_map_[cache_key_with_isolate] = code_pointer;
  // return code_pointer;
}

std::shared_ptr<WasmWrapperCodePointer> WasmImportWrapperCache::GetCompiled(
    Isolate* isolate, ImportCallKind kind, CanonicalTypeIndex type_index,
    int expected_arity, Suspend suspend, const CanonicalSig* sig,
    bool source_positions) {
  CHECK_NE(kind, ImportCallKind::kWasmToJSFastApi);

  CacheKeyWithIsolate cache_key_with_isolate{isolate, kind, type_index,
                                             expected_arity, suspend};
  CacheKey cache_key{kind, type_index, expected_arity, suspend};

  std::shared_ptr<wasm::WasmWrapperCodePointer> code_pointer;

  {
    base::MutexGuard lock(&mutex_);

    auto it = code_pointer_map_.find(cache_key_with_isolate);
    if (it != code_pointer_map_.end() && !it->second.expired()) {
      code_pointer = it->second.lock();
      if (code_pointer->has_code()) {
        return code_pointer;
      }
    }
  }

  wasm::WasmCompilationResult result;
  wasm::WasmCode::Kind code_kind;
  switch (kind) {
    case ImportCallKind::kLinkError:
    case ImportCallKind::kWasmToWasm:
    case ImportCallKind::kWasmToJSFastApi:
      UNREACHABLE();
    case ImportCallKind::kJSFunctionArityMatch:
    case ImportCallKind::kJSFunctionArityMismatch:
    case ImportCallKind::kUseCallBuiltin:
    case ImportCallKind::kRuntimeTypeError:
      result = compiler::CompileWasmImportCallWrapper(
          kind, sig, source_positions, expected_arity, suspend);
      code_kind = WasmCode::Kind::kWasmToJsWrapper;
      break;
    case ImportCallKind::kWasmToCapi:
      result = compiler::CompileWasmCapiCallWrapper(sig);
      code_kind = wasm::WasmCode::Kind::kWasmToCapiWrapper;
      break;
  }

  WasmCode* wasm_code;
  {
    wasm::WasmImportWrapperCache::ModificationScope cache_scope(this);
    wasm::WasmImportWrapperCache::CacheKey key(kind, type_index, expected_arity,
                                               suspend);

    if (code_pointer && code_pointer->has_code()) {
      // There was a race and we have code now.
      return code_pointer;
    }

    wasm_code = cache_scope.AddWrapper(key, std::move(result), code_kind,
                                       sig->signature_hash());
    if (!code_pointer) {
      auto it = code_pointer_map_.find(cache_key_with_isolate);
      if (it != code_pointer_map_.end() && !it->second.expired()) {
        code_pointer = it->second.lock();
      }
    }

    if (code_pointer) {
      GetProcessWideWasmCodePointerTable()->UpdateEntrypoint(
          code_pointer->code_pointer(), wasm_code->instruction_start(),
          sig->signature_hash());
      code_pointer->set_code(wasm_code);
      return code_pointer;
    }

    // Create a new entry.
    code_pointer = std::make_shared<WasmWrapperCodePointer>(
        wasm_code->instruction_start(), sig->signature_hash());
    code_pointer_map_[cache_key_with_isolate] = code_pointer;
    code_pointer->set_code(wasm_code);
  }

  // To avoid lock order inversion, code printing must happen after the
  // end of the {cache_scope}.
  wasm_code->MaybePrint();
  if (isolate) {
    isolate->counters()->wasm_generated_code_size()->Increment(
        wasm_code->instructions().length());
    isolate->counters()->wasm_reloc_size()->Increment(
        wasm_code->reloc_info().length());
  }

  return code_pointer;
}

std::shared_ptr<WasmWrapperCodePointer>
WasmImportWrapperCache::CompileWasmJsFastCallWrapper(
    DirectHandle<JSReceiver> js_receiver, const wasm::CanonicalSig* sig) {
  // Note: the wrapper we're about to compile is specific to this
  // instantiation, so it cannot be shared. However, its lifetime must
  // be managed by the WasmImportWrapperCache, so that it can be used
  // in WasmDispatchTables whose lifetime might exceed that of this
  // instance's NativeModule.
  // So the {CacheKey} is a dummy, and we don't look for an existing
  // wrapper. Key collisions are not a concern because lifetimes are
  // determined by refcounting.
  WasmCompilationResult result =
      compiler::CompileWasmJSFastCallWrapper(sig, js_receiver);

  std::shared_ptr<WasmWrapperCodePointer> code_pointer;
  WasmCode* wasm_code;
  {
    ModificationScope cache_scope(this);
    CacheKey dummy_key(ImportCallKind::kWasmToJSFastApi, CanonicalTypeIndex{0},
                       0, kNoSuspend);
    wasm_code = cache_scope.AddWrapper(dummy_key, std::move(result),
                                       WasmCode::Kind::kWasmToJsWrapper,
                                       sig->signature_hash());

    // Create a new entry.
    code_pointer = std::make_shared<WasmWrapperCodePointer>(
        wasm_code->instruction_start(), sig->signature_hash());
    code_pointer->set_code(wasm_code);
    non_shared_code_pointers_.push_back(code_pointer);
  }
  // To avoid lock order inversion, code printing must happen after the
  // end of the {cache_scope}.
  wasm_code->MaybePrint();

  return code_pointer;
}

WasmCode* WasmImportWrapperCache::Lookup(Address pc) const {
  // This can be called from the disassembler via `code->MaybePrint()` in
  // `AddWrapper()` above, so we need a recursive mutex.
  base::MutexGuard lock(&mutex_);
  auto iter = codes_.upper_bound(pc);
  if (iter == codes_.begin()) return nullptr;
  --iter;
  WasmCode* candidate = iter->second;
  DCHECK_EQ(candidate->instruction_start(), iter->first);
  if (!candidate->contains(pc)) return nullptr;
  WasmCodeRefScope::AddRef(candidate);
  // Note: this function is used for iterating the stack, where dying
  // code objects can still have their last few activations, so we
  // must return {candidate} even if {candidate->is_dying()}.
  return candidate;
}

size_t WasmImportWrapperCache::EstimateCurrentMemoryConsumption() const {
  UPDATE_WHEN_CLASS_CHANGES(WasmImportWrapperCache, 112);
  base::MutexGuard lock(&mutex_);
  return sizeof(WasmImportWrapperCache) + ContentSize(code_pointer_map_) +
         ContentSize(non_shared_code_pointers_) + ContentSize(codes_);
}

}  // namespace v8::internal::wasm
