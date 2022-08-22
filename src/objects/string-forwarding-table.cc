// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/objects/string-forwarding-table.h"

#include "src/objects/objects-inl.h"
#include "src/objects/string-forwarding-table-inl.h"
#include "src/utils/allocation.h"

namespace v8 {
namespace internal {

class StringForwardingTable::Block {
 public:
  static std::unique_ptr<Block> New(int capacity);
  explicit Block(int capacity);
  int capacity() const { return capacity_; }
  void* operator new(size_t size, int capacity);
  void* operator new(size_t size) = delete;
  void operator delete(void* data);

  void Set(int index, String string, String forward_to) {
    DCHECK_LT(index, capacity());
    Set(IndexOfOriginalString(index), string);
    Set(IndexOfForwardString(index), forward_to);
  }

  String GetOriginalString(Isolate* isolate, int index) const {
    DCHECK_LT(index, capacity());
    return String::cast(Get(isolate, IndexOfOriginalString(index)));
  }

  String GetForwardString(Isolate* isolate, int index) const {
    DCHECK_LT(index, capacity());
    return String::cast(Get(isolate, IndexOfForwardString(index)));
  }

  uint32_t GetRawHash(Isolate* isolate, int index) const {
    DCHECK_LT(index, capacity());
    String internalized = GetForwardString(isolate, index);
    uint32_t raw_hash = internalized.raw_hash_field();
    DCHECK(Name::IsHashFieldComputed(raw_hash));
    return raw_hash;
  }

  void IterateElements(RootVisitor* visitor, int up_to_index) {
    OffHeapObjectSlot first_slot = slot(0);
    OffHeapObjectSlot end_slot = slot(IndexOfOriginalString(up_to_index));
    visitor->VisitRootPointers(Root::kStringForwardingTable, nullptr,
                               first_slot, end_slot);
  }
  void UpdateAfterEvacuation(Isolate* isolate);
  void UpdateAfterEvacuation(Isolate* isolate, int up_to_index);

 private:
  static constexpr int kRecordSize = 2;
  static constexpr int kOriginalStringOffset = 0;
  static constexpr int kForwardStringOffset = 1;

  int IndexOfOriginalString(int index) const {
    return index * kRecordSize + kOriginalStringOffset;
  }

  int IndexOfForwardString(int index) const {
    return index * kRecordSize + kForwardStringOffset;
  }

  OffHeapObjectSlot slot(int index) const {
    return OffHeapObjectSlot(&elements_[index]);
  }

  Object Get(PtrComprCageBase cage_base, int internal_index) const {
    return slot(internal_index).Acquire_Load(cage_base);
  }

  void Set(int internal_index, Object object) {
    slot(internal_index).Release_Store(object);
  }

  const int capacity_;
  Tagged_t elements_[1];
};

StringForwardingTable::Block::Block(int capacity) : capacity_(capacity) {}

void* StringForwardingTable::Block::operator new(size_t size, int capacity) {
  // Make sure the size given is the size of the Block structure.
  DCHECK_EQ(size, sizeof(StringForwardingTable::Block));
  // Make sure that the elements_ array is at the end of Block, with no padding,
  // so that subsequent elements can be accessed as offsets from elements_.
  static_assert(offsetof(StringForwardingTable::Block, elements_) ==
                sizeof(StringForwardingTable::Block) - sizeof(Tagged_t) * 1);
  // Make sure that elements_ is aligned when StringTable::Block is aligned.
  static_assert((alignof(StringForwardingTable::Block) +
                 offsetof(StringForwardingTable::Block, elements_)) %
                    kTaggedSize ==
                0);

  const size_t elements_size = capacity * kRecordSize * sizeof(Tagged_t);
  // Storage for the first element is already supplied by elements_, so subtract
  // sizeof(Tagged_t).
  const size_t new_size = size + elements_size - sizeof(Tagged_t);
  DCHECK_LE(alignof(StringForwardingTable::Block), kSystemPointerSize);
  return AlignedAlloc(new_size, kSystemPointerSize);
}

void StringForwardingTable::Block::operator delete(void* block) {
  AlignedFree(block);
}

std::unique_ptr<StringForwardingTable::Block> StringForwardingTable::Block::New(
    int capacity) {
  return std::unique_ptr<Block>(new (capacity) Block(capacity));
}

void StringForwardingTable::Block::UpdateAfterEvacuation(Isolate* isolate) {
  UpdateAfterEvacuation(isolate, capacity_);
}

void StringForwardingTable::Block::UpdateAfterEvacuation(Isolate* isolate,
                                                         int up_to_index) {
  // This is only used for Scavenger.
  DCHECK(!FLAG_minor_mc);
  DCHECK(FLAG_always_use_string_forwarding_table);
  for (int index = 0; index < up_to_index; ++index) {
    Object original = Get(isolate, IndexOfOriginalString(index));
    if (!original.IsHeapObject()) continue;
    HeapObject object = HeapObject::cast(original);
    if (Heap::InFromPage(object)) {
      DCHECK(!object.InSharedWritableHeap());
      MapWord map_word = object.map_word(kRelaxedLoad);
      if (map_word.IsForwardingAddress()) {
        HeapObject forwarded_object = map_word.ToForwardingAddress();
        Set(IndexOfOriginalString(index), String::cast(forwarded_object));
      } else {
        Set(IndexOfOriginalString(index), deleted_element());
      }
    } else {
      DCHECK(!object.map_word(kRelaxedLoad).IsForwardingAddress());
    }
  }
}

class StringForwardingTable::BlockVector {
 public:
  using Block = StringForwardingTable::Block;
  using Allocator = std::allocator<Block*>;

  explicit BlockVector(size_t capacity);
  ~BlockVector();
  size_t capacity() const { return capacity_; }

  Block* LoadBlock(size_t index, AcquireLoadTag) {
    DCHECK_LT(index, size());
    return base::AsAtomicPointer::Acquire_Load(&begin_[index]);
  }

  Block* LoadBlock(size_t index) {
    DCHECK_LT(index, size());
    return begin_[index];
  }

  void AddBlock(std::unique_ptr<Block> block) {
    DCHECK_LT(size(), capacity());
    base::AsAtomicPointer::Release_Store(&begin_[size_], block.release());
    size_++;
  }

  static std::unique_ptr<BlockVector> Grow(BlockVector* data, size_t capacity,
                                           const base::Mutex& mutex);

  size_t size() const { return size_; }

 private:
  V8_NO_UNIQUE_ADDRESS Allocator allocator_;
  const size_t capacity_;
  std::atomic<size_t> size_;
  Block** begin_;
};

StringForwardingTable::BlockVector::BlockVector(size_t capacity)
    : allocator_(Allocator()), capacity_(capacity), size_(0) {
  begin_ = allocator_.allocate(capacity);
}

StringForwardingTable::BlockVector::~BlockVector() {
  allocator_.deallocate(begin_, capacity());
}

// static
std::unique_ptr<StringForwardingTable::BlockVector>
StringForwardingTable::BlockVector::Grow(
    StringForwardingTable::BlockVector* data, size_t capacity,
    const base::Mutex& mutex) {
  mutex.AssertHeld();
  std::unique_ptr<BlockVector> new_data =
      std::make_unique<BlockVector>(capacity);
  // Copy pointers to blocks from the old to the new vector.
  for (size_t i = 0; i < data->size(); i++) {
    new_data->begin_[i] = data->LoadBlock(i);
  }
  new_data->size_ = data->size();
  return new_data;
}

StringForwardingTable::StringForwardingTable(Isolate* isolate)
    : isolate_(isolate), next_free_index_(0) {
  InitializeBlockVector();
}

StringForwardingTable::~StringForwardingTable() {
  BlockVector* blocks = blocks_.load(std::memory_order_relaxed);
  for (uint32_t block = 0; block < blocks->size(); block++) {
    delete blocks->LoadBlock(block);
  }
}

void StringForwardingTable::InitializeBlockVector() {
  BlockVector* blocks = block_vector_storage_
                            .emplace_back(std::make_unique<BlockVector>(
                                kInitialBlockVectorCapacity))
                            .get();
  blocks->AddBlock(Block::New(kInitialBlockSize));
  blocks_.store(blocks, std::memory_order_relaxed);
}

StringForwardingTable::BlockVector* StringForwardingTable::EnsureCapacity(
    uint32_t block) {
  BlockVector* blocks = blocks_.load(std::memory_order_acquire);
  if V8_UNLIKELY (block >= blocks->size()) {
    base::MutexGuard table_grow_guard(&grow_mutex_);
    // Reload the vector, as another thread could have grown it.
    blocks = blocks_.load(std::memory_order_relaxed);
    // Check again if we need to grow under lock.
    if (block >= blocks->size()) {
      const uint32_t capacity = CapacityForBlock(block);
      std::unique_ptr<Block> new_block = Block::New(capacity);
      // Grow the vector if the block to insert is greater than the vectors
      // capacity.
      if (block >= blocks->capacity()) {
        std::unique_ptr<BlockVector> new_blocks =
            BlockVector::Grow(blocks, blocks->capacity() * 2, grow_mutex_);
        block_vector_storage_.push_back(std::move(new_blocks));
        blocks = block_vector_storage_.back().get();
        blocks_.store(blocks, std::memory_order_release);
      }
      blocks->AddBlock(std::move(new_block));
    }
  }
  return blocks;
}

int StringForwardingTable::Add(Isolate* isolate, String string,
                               String forward_to) {
  DCHECK_IMPLIES(!FLAG_always_use_string_forwarding_table,
                 string.InSharedHeap());
  DCHECK_IMPLIES(!FLAG_always_use_string_forwarding_table,
                 forward_to.InSharedHeap());
  int index = next_free_index_++;
  uint32_t index_in_block;
  const uint32_t block = BlockForIndex(index, &index_in_block);

  BlockVector* blocks = EnsureCapacity(block);
  Block* data = blocks->LoadBlock(block, kAcquireLoad);
  data->Set(index_in_block, string, forward_to);
  return index;
}

String StringForwardingTable::GetForwardString(Isolate* isolate,
                                               int index) const {
  CHECK_LT(index, Size());
  uint32_t index_in_block;
  const uint32_t block = BlockForIndex(index, &index_in_block);
  Block* data =
      blocks_.load(std::memory_order_acquire)->LoadBlock(block, kAcquireLoad);
  return data->GetForwardString(isolate, index_in_block);
}

// static
Address StringForwardingTable::GetForwardStringAddress(Isolate* isolate,
                                                       int index) {
  return isolate->string_forwarding_table()
      ->GetForwardString(isolate, index)
      .ptr();
}

uint32_t StringForwardingTable::GetRawHash(Isolate* isolate, int index) const {
  CHECK_LT(index, Size());
  uint32_t index_in_block;
  const uint32_t block = BlockForIndex(index, &index_in_block);
  Block* data =
      blocks_.load(std::memory_order_acquire)->LoadBlock(block, kAcquireLoad);
  return data->GetRawHash(isolate, index_in_block);
}

void StringForwardingTable::IterateElements(RootVisitor* visitor) {
  isolate_->heap()->safepoint()->AssertActive();
  DCHECK_NE(isolate_->heap()->gc_state(), Heap::NOT_IN_GC);

  if (next_free_index_ == 0) return;  // Early exit if table is empty.

  BlockVector* blocks = blocks_.load(std::memory_order_relaxed);
  const uint32_t last_block = static_cast<uint32_t>(blocks->size() - 1);
  for (uint32_t block = 0; block < last_block; ++block) {
    Block* data = blocks->LoadBlock(block);
    data->IterateElements(visitor, data->capacity());
  }
  // Handle last block separately, as it is not filled to capacity.
  const uint32_t max_index = IndexInBlock(next_free_index_ - 1, last_block) + 1;
  Block* data = blocks->LoadBlock(last_block);
  data->IterateElements(visitor, max_index);
}

void StringForwardingTable::Reset() {
  isolate_->heap()->safepoint()->AssertActive();
  DCHECK_NE(isolate_->heap()->gc_state(), Heap::NOT_IN_GC);

  BlockVector* blocks = blocks_.load(std::memory_order_relaxed);
  for (uint32_t block = 0; block < blocks->size(); ++block) {
    delete blocks->LoadBlock(block);
  }

  block_vector_storage_.clear();
  InitializeBlockVector();
  next_free_index_ = 0;
}

void StringForwardingTable::UpdateAfterEvacuation() {
  DCHECK(FLAG_always_use_string_forwarding_table);

  if (next_free_index_ == 0) return;  // Early exit if table is empty.

  BlockVector* blocks = blocks_.load(std::memory_order_relaxed);
  const unsigned int last_block = static_cast<unsigned int>(blocks->size() - 1);
  for (unsigned int block = 0; block < last_block; ++block) {
    Block* data = blocks->LoadBlock(block, kAcquireLoad);
    data->UpdateAfterEvacuation(isolate_);
  }
  // Handle last block separately, as it is not filled to capacity.
  const int max_index = IndexInBlock(next_free_index_ - 1, last_block) + 1;
  blocks->LoadBlock(last_block, kAcquireLoad)
      ->UpdateAfterEvacuation(isolate_, max_index);
}

}  // namespace internal
}  // namespace v8
