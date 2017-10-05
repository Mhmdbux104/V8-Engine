// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/wasm-heap.h"

#include "src/assembler-inl.h"
#include "src/base/atomic-utils.h"
#include "src/base/macros.h"
#include "src/base/platform/platform.h"
#include "src/codegen.h"
#include "src/disassembler.h"
#include "src/globals.h"
#include "src/objects-inl.h"
#include "src/wasm/wasm-module.h"
#include "src/wasm/wasm-objects.h"

namespace v8 {
namespace internal {
namespace wasm {

namespace {
size_t native_module_ids = 0;
const size_t kWasmGrowFactor = 3;
}  // namespace

DisjointAllocationPool::DisjointAllocationPool(Address start, Address end) {
  ranges_.push_back({start, end});
}

void DisjointAllocationPool::Merge(DisjointAllocationPool&& other) {
  auto dest_it = ranges_.begin();
  auto dest_end = ranges_.end();

  for (auto src_it = other.ranges_.begin(), src_end = other.ranges_.end();
       src_it != src_end;) {
    if (dest_it == dest_end) {
      // everything else coming from src will be inserted
      // at the back of ranges_ from now on.
      ranges_.push_back(*src_it);
      ++src_it;
      continue;
    }
    // Before or adjacent to dest. Insert or merge, and advance
    // just src.
    if (dest_it->first >= src_it->second) {
      if (dest_it->first == src_it->second) {
        dest_it->first = src_it->first;
      } else {
        ranges_.insert(dest_it, {src_it->first, src_it->second});
      }
      ++src_it;
      continue;
    }
    // Src is strictly after dest. Skip over this dest.
    if (dest_it->second < src_it->first) {
      ++dest_it;
      continue;
    }
    // Src is adjacent from above. Merge and advance
    // just src, because the next src, if any, is bound to be
    // strictly above the newly-formed range.
    DCHECK_EQ(dest_it->second, src_it->first);
    dest_it->second = src_it->second;
    ++src_it;
    // Now that we merged, maybe this new range is adjacent to
    // the next. Since we assume src to have come from the
    // same original memory pool, it follows that the next src
    // must be above or adjacent to the new bubble.
    auto next_dest = dest_it;
    ++next_dest;
    if (next_dest != dest_end && dest_it->second == next_dest->first) {
      dest_it->second = next_dest->second;
      ranges_.erase(next_dest);
    }

    // src_it points now at the next, if any, src
    DCHECK_IMPLIES(src_it != src_end, src_it->first >= dest_it->second);
  }
}

DisjointAllocationPool DisjointAllocationPool::Extract(size_t size,
                                                       ExtractionMode mode) {
  DisjointAllocationPool ret;
  for (auto it = ranges_.begin(), end = ranges_.end(); it != end;) {
    auto current = it;
    ++it;
    DCHECK_LT(current->first, current->second);
    size_t current_size = reinterpret_cast<size_t>(current->second) -
                          reinterpret_cast<size_t>(current->first);
    if (size == current_size) {
      ret.ranges_.push_back(*current);
      ranges_.erase(current);
      return ret;
    }
    if (size < current_size) {
      ret.ranges_.push_back({current->first, current->first + size});
      current->first += size;
      DCHECK(current->first < current->second);
      return ret;
    }
    if (mode != kContiguous) {
      size -= current_size;
      ret.ranges_.push_back(*current);
      ranges_.erase(current);
    }
  }
  if (size > 0) {
    Merge(std::move(ret));
    return {};
  }
  return ret;
}

Address WasmCode::constant_pool() const {
  if (FLAG_enable_embedded_constant_pool) {
    if (constant_pool_offset_ < instructions().size()) {
      return instructions().start() + constant_pool_offset_;
    }
  }
  return nullptr;
}

size_t WasmCode::trap_handler_index() const {
  CHECK(HasTrapHandlerIndex());
  return static_cast<size_t>(trap_handler_index_);
}

void WasmCode::set_trap_handler_index(size_t value) {
  trap_handler_index_ = value;
}

bool WasmCode::HasTrapHandlerIndex() const { return trap_handler_index_ >= 0; }

void WasmCode::ResetTrapHandlerIndex() { trap_handler_index_ = -1; }

WasmCode::~WasmCode() { CHECK(!HasTrapHandlerIndex()); }

NativeModule::NativeModule(const WasmModule* module, VirtualMemory&& mem,
                           WasmHeap* heap)
    : instance_id(native_module_ids++),
      module_(module),
      code_table_(module->functions.size()),
      free_memory_(reinterpret_cast<Address>(mem.address()),
                   reinterpret_cast<Address>(mem.end())),
      wasm_heap_(heap) {
  owned_memory_.push_back(std::move(mem));
  owned_code_.reserve(module->functions.size());
  specialization_data_.num_imported_functions = module->num_imported_functions;
  specialization_data_.initial_pages = module->initial_pages;
}

WasmCode* NativeModule::GetCode(uint32_t index) const {
  return code_table_[index];
}

uint32_t NativeModule::FunctionCount() const {
  DCHECK_LE(code_table_.size(), std::numeric_limits<uint32_t>::max());
  return static_cast<uint32_t>(code_table_.size());
}

void NativeModule::AddOwnedCode(std::unique_ptr<WasmCode>&& code) {
  DCHECK(code);
  auto insert_before = std::upper_bound(owned_code_.begin(), owned_code_.end(),
                                        code, owned_code_comparer_);
  owned_code_.insert(insert_before, std::move(code));
}

WasmCode* NativeModule::AddCodeCopy(const Code* code, WasmCode::Kind kind,
                                    uint32_t index) {
  WasmCode* ret = AddAnonymousCode(code, kind);
  code_table_[index] = ret;
  ret->index_ = Just(index);
  return ret;
}

WasmCode* NativeModule::SetLazyBuiltin(const Code* code) {
  DCHECK_NULL(lazy_builtin_);
  lazy_builtin_ = AddAnonymousCode(code, WasmCode::LazyStub);
  return lazy_builtin_;
}

void NativeModule::SetCode(uint32_t index, WasmCode* code) {
  DCHECK(code->kind() != WasmCode::Function);
  code_table_[index] = code;
}

WasmCode* NativeModule::AddAnonymousCode(const Code* code,
                                         WasmCode::Kind kind) {
  DisallowHeapAllocation no_gc;
  size_t code_size = static_cast<size_t>(code->instruction_size());
  Address executable_buffer = AllocateForCode(code_size);
  if (!executable_buffer) return nullptr;
  memcpy(executable_buffer, code->instruction_start(), code_size);
  std::unique_ptr<byte[]> reloc_info;
  if (code->relocation_size() > 0) {
    reloc_info.reset(new byte[code->relocation_size()]);
    memcpy(reloc_info.get(), code->relocation_start(), code->relocation_size());
  }
  std::unique_ptr<WasmCode> wasm_code(new WasmCode(
      {executable_buffer, static_cast<size_t>(code->instruction_size())},
      std::move(reloc_info), static_cast<size_t>(code->relocation_size()), this,
      Nothing<uint32_t>(), kind, code->constant_pool_offset()));
  WasmCode* ret = wasm_code.get();
  AddOwnedCode(std::move(wasm_code));
  intptr_t delta = executable_buffer - code->instruction_start();
  for (RelocIterator it(ret, RelocInfo::kApplyMask); !it.done(); it.next()) {
    it.rinfo()->apply(delta);
  }
  return ret;
}

WasmCode* NativeModule::AddCode(const CodeDesc& desc, uint32_t index) {
  Address executable_buffer = AllocateForCode(desc.instr_size);
  if (!executable_buffer) return nullptr;

  memcpy(executable_buffer, desc.buffer, desc.instr_size);
  std::unique_ptr<byte[]> reloc_info;
  if (desc.reloc_size) {
    reloc_info.reset(new byte[desc.reloc_size]);
    memcpy(reloc_info.get(), desc.buffer + desc.buffer_size - desc.reloc_size,
           desc.reloc_size);
  }
  std::unique_ptr<WasmCode> code(
      new WasmCode({executable_buffer, static_cast<size_t>(desc.instr_size)},
                   std::move(reloc_info), static_cast<size_t>(desc.reloc_size),
                   this, Just(index), WasmCode::Function,
                   desc.instr_size - desc.constant_pool_size));

  WasmCode* ret = code.get();
  code_table_[index] = ret;
  AddOwnedCode(std::move(code));
  // TODO(mtrofin): this is a copy and paste from Code::CopyFrom.
  int mode_mask = RelocInfo::kCodeTargetMask |
                  RelocInfo::ModeMask(RelocInfo::EMBEDDED_OBJECT) |
                  RelocInfo::ModeMask(RelocInfo::RUNTIME_ENTRY) |
                  RelocInfo::kApplyMask;
  // Needed to find target_object and runtime_entry on X64
  TurboAssembler* origin = reinterpret_cast<TurboAssembler*>(desc.origin);
  AllowDeferredHandleDereference embedding_raw_address;
  for (RelocIterator it(ret, mode_mask); !it.done(); it.next()) {
    RelocInfo::Mode mode = it.rinfo()->rmode();
    if (mode == RelocInfo::EMBEDDED_OBJECT) {
      Handle<HeapObject> p = it.rinfo()->target_object_handle(origin);
      it.rinfo()->set_target_object(*p, SKIP_WRITE_BARRIER);
    } else if (RelocInfo::IsCodeTarget(mode)) {
      // rewrite code handles to direct pointers to the first instruction in the
      // code object
      Handle<Object> p = it.rinfo()->target_object_handle(origin);
      Code* code = Code::cast(*p);
      it.rinfo()->set_target_address(
          origin->isolate(), code->instruction_start(), SKIP_WRITE_BARRIER);
    } else if (RelocInfo::IsRuntimeEntry(mode)) {
      Address p = it.rinfo()->target_runtime_entry(origin);
      it.rinfo()->set_target_runtime_entry(origin->isolate(), p,
                                           SKIP_WRITE_BARRIER);
    } else {
      intptr_t delta = ret->instructions().start() - desc.buffer;
      it.rinfo()->apply(delta);
    }
  }
  return ret;
}

void NativeModule::Link() {
  for (uint32_t index = 0; index < code_table_.size(); ++index) {
    Link(index);
  }
}

void NativeModule::Link(uint32_t index) {
  WasmCode* code = code_table_[index];
  DCHECK_NOT_NULL(code);
  int mode_mask = RelocInfo::ModeMask(RelocInfo::WASM_CALL);
  for (RelocIterator it(code, mode_mask); !it.done(); it.next()) {
    Address index_addr = it.rinfo()->target_address_address();
    uint32_t index = *(reinterpret_cast<uint32_t*>(index_addr));
    Address target = GetCode(index)->instructions().start();
    DCHECK_NOT_NULL(target);
    it.rinfo()->set_wasm_call_address(nullptr, target,
                                      ICacheFlushMode::SKIP_ICACHE_FLUSH);
  }
}

Address NativeModule::AllocateForCode(size_t size) {
  size = RoundUp(size, kCodeAlignment);
  DisjointAllocationPool mem = free_memory_.Allocate(size);
  if (mem.IsEmpty()) {
    VirtualMemory new_mem = wasm_heap_->TryAllocateAtLeast(size);
    if (!new_mem.IsReserved()) return nullptr;
    DisjointAllocationPool mem_pool(
        reinterpret_cast<Address>(new_mem.address()),
        reinterpret_cast<Address>(new_mem.end()));
    wasm_heap_->AssignRanges(mem_pool, this);
    owned_memory_.push_back(std::move(new_mem));
    free_memory_.Merge(std::move(mem_pool));
    mem = free_memory_.Allocate(size);
    if (mem.IsEmpty()) return nullptr;
  }
  Address ret = mem.ranges().front().first;
  DCHECK(IsAligned(reinterpret_cast<intptr_t>(ret), kCodeAlignment));
  allocated_memory_.Merge(std::move(mem));
  printf("%p:%zu\n", ret, size);
  return ret;
}

WasmCode* NativeModule::Lookup(Address pc) {
  if (owned_code_.empty()) return nullptr;
  // Make a fake WasmCode temp, to look into owned_code_
  std::unique_ptr<WasmCode> temp(new WasmCode(pc));
  auto iter = std::upper_bound(owned_code_.begin(), owned_code_.end(), temp,
                               owned_code_comparer_);
  if (iter == owned_code_.begin()) return nullptr;
  --iter;
  WasmCode* candidate = (*iter).get();
  DCHECK_NOT_NULL(candidate);
  if (candidate->instructions().start() <= pc &&
      pc < candidate->instructions().start() +
               candidate->instructions().size()) {
    return candidate;
  }
  return nullptr;
}

WasmCode* NativeModule::CloneCode(const WasmCode* original_code) {
  // TODO(mtrofin): what if the code is interpreter stub - this isn't
  // currently handled, afaik.
  bool orig_code_is_lazy_builtin =
      original_code == original_code->owner()->lazy_builtin();
  if (orig_code_is_lazy_builtin && lazy_builtin() != nullptr) {
    return lazy_builtin();
  }

  std::unique_ptr<byte[]> reloc_info;
  if (original_code->reloc_info().size() > 0) {
    reloc_info.reset(new byte[original_code->reloc_info().size()]);
    memcpy(reloc_info.get(), original_code->reloc_info().start(),
           original_code->reloc_info().size());
  }
  Address new_code_start =
      AllocateForCode(original_code->instructions().size());
  if (!new_code_start) return nullptr;

  memcpy(new_code_start, original_code->instructions().start(),
         original_code->instructions().size());
  std::unique_ptr<WasmCode> new_code(
      new WasmCode({new_code_start, original_code->instructions().size()},
                   std::move(reloc_info), original_code->reloc_info().size(),
                   this, original_code->index_, original_code->kind(),
                   original_code->constant_pool_offset_));
  WasmCode* ret = new_code.get();
  AddOwnedCode(std::move(new_code));

  if (orig_code_is_lazy_builtin) {
    DCHECK_NULL(lazy_builtin_);
    lazy_builtin_ = ret;
  } else {
    code_table_[ret->index()] = ret;
  }
  intptr_t delta = new_code_start - original_code->instructions().start();
  for (RelocIterator it(ret, RelocInfo::kApplyMask); !it.done(); it.next()) {
    it.rinfo()->apply(delta);
  }
  return ret;
}

NativeModule::~NativeModule() {
  free_memory_.Merge(std::move(allocated_memory_));
  wasm_heap_->OnCleanup(this);
}

void WasmHeap::AssignRanges(const DisjointAllocationPool& mem,
                            NativeModule* native_module) {
  for (auto& range : mem.ranges()) {
    lookup_map_.insert(
        std::make_pair(reinterpret_cast<Address>(range.first),
                       std::make_pair(reinterpret_cast<Address>(range.second),
                                      native_module)));
  }
}

VirtualMemory WasmHeap::TryAllocateAtLeast(size_t size) {
  size = RoundUp(size, base::OS::AllocateAlignment());
  VirtualMemory ret;
  if (!AlignedAllocVirtualMemory(
          size, static_cast<size_t>(base::OS::AllocateAlignment()),
          v8::internal::GetRandomMmapAddr(), &ret)) {
    DCHECK(!ret.IsReserved());
  }
  if (!ret.Commit(ret.address(), ret.size(), true)) {
    ret.Release();
  }
  return ret;
}

std::unique_ptr<NativeModule> WasmHeap::NewNativeModule(
    const WasmModule* module) {
  size_t code_size = 0;
  for (const WasmFunction& fct : module->functions) {
    code_size += fct.code.length();
  }
  code_size *= kWasmGrowFactor;
  VirtualMemory mem = TryAllocateAtLeast(code_size);
  if (mem.IsReserved()) {
    std::unique_ptr<NativeModule> ret(
        new NativeModule(module, std::move(mem), this));
    // TODO(mtrofin): move semantics don't work with VirtualMemory yet,
    // so reseting explicitly here. Making them work seems more involved
    // than adding the move ctor.
    mem.Reset();
    AssignRanges(ret->free_memory_, ret.get());
    printf("%p\n", ret.get());
    return ret;
  }

  return nullptr;
}

std::unique_ptr<NativeModule> WasmHeap::CloneNativeModule(
    const NativeModule* original) {
  // Assumes fully compiled original. So we iterate over the code_table_,
  // not the owned_code, as the latter may contain things like lazy builtins
  // or other temporary stuff.
  std::unique_ptr<NativeModule> ret = NewNativeModule(original->module_);
  if (!ret) return ret;
  for (uint32_t i = original->num_imported_functions(),
                e = original->FunctionCount();
       i < e; ++i) {
    const WasmCode* original_code = original->GetCode(i);
    if (!ret->CloneCode(original_code)) return nullptr;
  }
  ret->specialization_data_ = original->specialization_data_;
  return ret;
}

void WasmHeap::OnCleanup(NativeModule* native_module) {
  for (auto& range : native_module->free_memory_.ranges()) {
    lookup_map_.erase(range.first);
  }
  for (auto& vmem : native_module->owned_memory_) {
    Free(std::move(vmem));
  }
}

WasmCode* WasmHeap::LookupCode(Address pc) const {
  if (lookup_map_.empty()) return nullptr;

  auto iter = lookup_map_.upper_bound(pc);
  if (iter == lookup_map_.begin()) return nullptr;
  --iter;
  Address range_start = iter->first;
  Address range_end = iter->second.first;
  NativeModule* candidate = iter->second.second;

  DCHECK_NOT_NULL(candidate);
  if (range_start <= pc && pc < range_end) {
    return candidate->Lookup(pc);
  }
  return nullptr;
}

void WasmHeap::Free(VirtualMemory&& mem) {
  DCHECK(mem.IsReserved());
  mem.Release();
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
