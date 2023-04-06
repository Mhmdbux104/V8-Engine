// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/heap/free-list.h"

#include "src/base/macros.h"
#include "src/common/globals.h"
#include "src/heap/free-list-inl.h"
#include "src/heap/heap.h"
#include "src/heap/memory-chunk-inl.h"
#include "src/objects/free-space-inl.h"

namespace v8 {
namespace internal {

// -----------------------------------------------------------------------------
// Free lists for old object spaces implementation

FreeListCategory* FreeListCategory::CreateFreeListCategory() {
  return new FreeListCategoryInline();
}

FreeListCategory* FreeListCategory::CreateFreeListCategoryForCodeSpace() {
  return new FreeListCategoryNonInline();
}

void FreeListCategory::Relink(FreeList* owner) {
  DCHECK(!is_linked(owner));
  owner->AddCategory(this);
}

void FreeListCategory::Reset(FreeList* owner) {
  if (is_linked(owner) && !is_empty()) {
    owner->DecreaseAvailableBytes(available_);
  }
  ClearStorage();
  set_prev(nullptr);
  set_next(nullptr);
  available_ = 0;
}

void FreeListCategoryInline::ClearStorage() { top_ = FreeSpace(); }

void FreeListCategoryNonInline::ClearStorage() { free_space_storage_.clear(); }

Address FreeListCategoryInline::PickNodeFromList(size_t minimum_size,
                                                 size_t* node_size) {
  FreeSpace node = top();
  DCHECK(!node.is_null());
  DCHECK(Page::FromAddress(node.address())->CanAllocate());
  if (static_cast<size_t>(node.Size()) < minimum_size) {
    *node_size = 0;
    return kNullAddress;
  }
  pop_top();
  *node_size = node.Size();
  UpdateCountersAfterAllocation(*node_size);
  return node.address();
}

Address FreeListCategoryNonInline::PickNodeFromList(size_t minimum_size,
                                                    size_t* node_size) {
  DCHECK(!free_space_storage_.empty());
  FreeSpaceNonInline node = free_space_storage_.back();

  DCHECK(Page::FromAddress(node.address())->CanAllocate());
  if (static_cast<size_t>(node.Size()) < minimum_size) {
    *node_size = 0;
    return kNullAddress;
  }
  free_space_storage_.pop_back();
  *node_size = node.Size();
  UpdateCountersAfterAllocation(*node_size);
  return node.address();
}

Address FreeListCategoryInline::SearchForNodeInList(size_t minimum_size,
                                                    size_t* node_size) {
  FreeSpace prev_non_evac_node;
  for (FreeSpace cur_node = top(); !cur_node.is_null();
       cur_node = cur_node.next()) {
    DCHECK(Page::FromAddress(cur_node.address())->CanAllocate());

    size_t size = cur_node.Size();
    if (size < minimum_size) {
      prev_non_evac_node = cur_node;
      continue;
    }

    DCHECK_GE(available_, size);
    UpdateCountersAfterAllocation(size);
    if (cur_node == top()) {
      pop_top();
    }
    if (!prev_non_evac_node.is_null()) {
      MemoryChunk* chunk =
          MemoryChunk::FromAddress(prev_non_evac_node.address());
      if (chunk->owner_identity() == CODE_SPACE) {
        chunk->heap()->UnprotectAndRegisterMemoryChunk(
            chunk, UnprotectMemoryOrigin::kMaybeOffMainThread);
      }
      prev_non_evac_node.set_next(cur_node.next());
    }

    *node_size = size;
    return cur_node.address();
  }

  return kNullAddress;
}

Address FreeListCategoryNonInline::SearchForNodeInList(size_t minimum_size,
                                                       size_t* node_size) {
  for (auto it = free_space_storage_.begin(); it != free_space_storage_.end();
       it++) {
    FreeSpaceNonInline cur_node = *it;
    DCHECK(Page::FromAddress(cur_node.address())->CanAllocate());

    size_t size = cur_node.Size();
    if (size < minimum_size) {
      continue;
    }

    DCHECK_GE(available_, size);
    UpdateCountersAfterAllocation(size);

    // TODO UnprotectAndRegisterMemoryChunk
    std::iter_swap(it, free_space_storage_.end() - 1);
    free_space_storage_.pop_back();

    *node_size = size;
    return cur_node.address();
  }

  return kNullAddress;
}

void FreeListCategoryInline::Free(Address start, size_t size_in_bytes,
                                  FreeMode mode, FreeList* owner) {
  FreeSpace free_space = FreeSpace::cast(HeapObject::FromAddress(start));
  push_top(free_space);
  available_ += size_in_bytes;
  if (mode == kLinkCategory) {
    if (is_linked(owner)) {
      owner->IncreaseAvailableBytes(size_in_bytes);
    } else {
      owner->AddCategory(this);
    }
  }
}

void FreeListCategoryNonInline::Free(Address start, size_t size_in_bytes,
                                     FreeMode mode, FreeList* owner) {
  free_space_storage_.emplace_back(start, static_cast<int>(size_in_bytes));
  available_ += size_in_bytes;
  if (mode == kLinkCategory) {
    if (is_linked(owner)) {
      owner->IncreaseAvailableBytes(size_in_bytes);
    } else {
      owner->AddCategory(this);
    }
  }
}

void FreeListCategoryInline::RepairFreeList(Heap* heap) {
  Map free_space_map = ReadOnlyRoots(heap).free_space_map();
  FreeSpace n = top();
  while (!n.is_null()) {
    ObjectSlot map_slot = n.map_slot();
    if (map_slot.contains_map_value(kNullAddress)) {
      map_slot.store_map(free_space_map);
    } else {
      DCHECK(map_slot.contains_map_value(free_space_map.ptr()));
    }
    n = n.next();
  }
}

void FreeListCategoryNonInline::RepairFreeList(Heap* heap) {
  // RepairFreeList is only used for the new space, where we always use inline
  // storage.
  UNREACHABLE();
}

Address FreeListCategoryInline::TopAddress() { return top_.address(); }

Address FreeListCategoryNonInline::TopAddress() {
  return is_empty() ? kNullAddress : free_space_storage_.back().address();
}

bool FreeListCategoryInline::is_empty() { return top_.is_null(); }

bool FreeListCategoryNonInline::is_empty() {
  return free_space_storage_.empty();
}

size_t FreeListCategoryInline::SumFreeList() {
  size_t sum = 0;
  FreeSpace cur = top();
  while (!cur.is_null()) {
    // We can't use "cur->map()" here because both cur's map and the
    // root can be null during bootstrapping.
    DCHECK(
        cur.map_slot().contains_map_value(Page::FromHeapObject(cur)
                                              ->heap()
                                              ->isolate()
                                              ->root(RootIndex::kFreeSpaceMap)
                                              .ptr()));
    sum += cur.Size();
    cur = cur.next();
  }
  return sum;
}

size_t FreeListCategoryNonInline::SumFreeList() {
  size_t sum = 0;
  for (const FreeSpaceNonInline& cur : free_space_storage_) {
    sum += cur.Size();
  }
  return sum;
}

void FreeListCategoryInline::push_top(FreeSpace free_space) {
  free_space.set_next(top());
  top_ = free_space;
}

void FreeListCategoryInline::pop_top() { top_ = top_.next(); }

int FreeListCategoryInline::FreeListLength() {
  int length = 0;
  FreeSpace cur = top();
  while (!cur.is_null()) {
    length++;
    cur = cur.next();
  }
  return length;
}

int FreeListCategoryNonInline::FreeListLength() {
  return static_cast<int>(free_space_storage_.size());
}

void FreeListCategoryInline::IterateNodesForTesting(IteratorCallback callback) {
  for (FreeSpace cur_node = top(); !cur_node.is_null();
       cur_node = cur_node.next()) {
    callback(cur_node.address(), cur_node.Size());
  }
}

void FreeListCategoryNonInline::IterateNodesForTesting(
    IteratorCallback callback) {
  for (const FreeSpaceNonInline& cur_node : free_space_storage_) {
    callback(cur_node.address(), cur_node.Size());
  }
}

// ------------------------------------------------
// Generic FreeList methods (alloc/free related)

FreeList* FreeList::CreateFreeList() { return new FreeListManyCachedOrigin(); }

FreeList* FreeList::CreateFreeListForNewSpace() {
  return new FreeListManyCachedFastPathForNewSpace();
}

Address FreeList::TryFindNodeIn(FreeListCategoryType type, size_t minimum_size,
                                size_t* node_size) {
  FreeListCategory* category = categories_[type];
  if (category == nullptr) return kNullAddress;
  Address node = category->PickNodeFromList(minimum_size, node_size);
  if (node) {
    DecreaseAvailableBytes(*node_size);
    DCHECK(IsVeryLong() || Available() == SumFreeLists());
  }
  if (category->is_empty()) {
    RemoveCategory(category);
  }
  return node;
}

Address FreeList::SearchForNodeInList(FreeListCategoryType type,
                                      size_t minimum_size, size_t* node_size) {
  FreeListCategoryIterator it(this, type);
  Address node = kNullAddress;
  while (it.HasNext()) {
    FreeListCategory* current = it.Next();
    node = current->SearchForNodeInList(minimum_size, node_size);
    if (node) {
      DecreaseAvailableBytes(*node_size);
      DCHECK(IsVeryLong() || Available() == SumFreeLists());
      if (current->is_empty()) {
        RemoveCategory(current);
      }
      return node;
    }
  }
  return node;
}

size_t FreeList::Free(Address start, size_t size_in_bytes, FreeMode mode) {
  Page* page = Page::FromAddress(start);
  page->DecreaseAllocatedBytes(size_in_bytes);

  // Blocks have to be a minimum size to hold free list items.
  if (size_in_bytes < min_block_size_) {
    page->add_wasted_memory(size_in_bytes);
    wasted_bytes_ += size_in_bytes;
    return size_in_bytes;
  }

  // Insert other blocks at the head of a free list of the appropriate
  // magnitude.
  FreeListCategoryType type = SelectFreeListCategoryType(size_in_bytes);
  page->free_list_category(type)->Free(start, size_in_bytes, mode, this);
  DCHECK_EQ(page->AvailableInFreeList(),
            page->AvailableInFreeListFromAllocatedBytes());
  return 0;
}

// ------------------------------------------------
// FreeListMany implementation

constexpr unsigned int FreeListMany::categories_min[kNumberOfCategories];

FreeListMany::FreeListMany() {
  // Initializing base (FreeList) fields
  number_of_categories_ = kNumberOfCategories;
  last_category_ = number_of_categories_ - 1;
  min_block_size_ = kMinBlockSize;
  categories_ = new FreeListCategory*[number_of_categories_]();

  Reset();
}

FreeListMany::~FreeListMany() { delete[] categories_; }

size_t FreeListMany::GuaranteedAllocatable(size_t maximum_freed) {
  if (maximum_freed < categories_min[0]) {
    return 0;
  }
  for (int cat = kFirstCategory + 1; cat <= last_category_; cat++) {
    if (maximum_freed < categories_min[cat]) {
      return categories_min[cat - 1];
    }
  }
  return maximum_freed;
}

Page* FreeListMany::GetPageForSize(size_t size_in_bytes) {
  FreeListCategoryType minimum_category =
      SelectFreeListCategoryType(size_in_bytes);
  Page* page = nullptr;
  for (int cat = minimum_category + 1; !page && cat <= last_category_; cat++) {
    page = GetPageForCategoryType(cat);
  }
  if (!page) {
    // Might return a page in which |size_in_bytes| will not fit.
    page = GetPageForCategoryType(minimum_category);
  }
  return page;
}

Address FreeListMany::Allocate(size_t size_in_bytes, size_t* node_size,
                               AllocationOrigin origin) {
  DCHECK_GE(kMaxBlockSize, size_in_bytes);
  Address node = kNullAddress;
  FreeListCategoryType type = SelectFreeListCategoryType(size_in_bytes);
  for (int i = type; i < last_category_ && !node; i++) {
    node = TryFindNodeIn(static_cast<FreeListCategoryType>(i), size_in_bytes,
                         node_size);
  }

  if (!node) {
    // Searching each element of the last category.
    node = SearchForNodeInList(last_category_, size_in_bytes, node_size);
  }

  if (node) {
    Page::FromAddress(node)->IncreaseAllocatedBytes(*node_size);
  }

  DCHECK(IsVeryLong() || Available() == SumFreeLists());
  return node;
}

// ------------------------------------------------
// FreeListManyCached implementation

FreeListManyCached::FreeListManyCached() { ResetCache(); }

void FreeListManyCached::Reset() {
  ResetCache();
  FreeListMany::Reset();
}

bool FreeListManyCached::AddCategory(FreeListCategory* category) {
  bool was_added = FreeList::AddCategory(category);

  // Updating cache
  if (was_added) {
    UpdateCacheAfterAddition(category->type());
  }

#ifdef DEBUG
  CheckCacheIntegrity();
#endif

  return was_added;
}

void FreeListManyCached::RemoveCategory(FreeListCategory* category) {
  FreeList::RemoveCategory(category);

  // Updating cache
  int type = category->type();
  if (categories_[type] == nullptr) {
    UpdateCacheAfterRemoval(type);
  }

#ifdef DEBUG
  CheckCacheIntegrity();
#endif
}

size_t FreeListManyCached::Free(Address start, size_t size_in_bytes,
                                FreeMode mode) {
  Page* page = Page::FromAddress(start);
  page->DecreaseAllocatedBytes(size_in_bytes);

  // Blocks have to be a minimum size to hold free list items.
  if (size_in_bytes < min_block_size_) {
    page->add_wasted_memory(size_in_bytes);
    wasted_bytes_ += size_in_bytes;
    return size_in_bytes;
  }

  // Insert other blocks at the head of a free list of the appropriate
  // magnitude.
  FreeListCategoryType type = SelectFreeListCategoryType(size_in_bytes);
  page->free_list_category(type)->Free(start, size_in_bytes, mode, this);

  // Updating cache
  if (mode == kLinkCategory) {
    UpdateCacheAfterAddition(type);

#ifdef DEBUG
    CheckCacheIntegrity();
#endif
  }

  DCHECK_EQ(page->AvailableInFreeList(),
            page->AvailableInFreeListFromAllocatedBytes());
  return 0;
}

Address FreeListManyCached::Allocate(size_t size_in_bytes, size_t* node_size,
                                     AllocationOrigin origin) {
  USE(origin);
  DCHECK_GE(kMaxBlockSize, size_in_bytes);

  Address node = kNullAddress;
  FreeListCategoryType type = SelectFreeListCategoryType(size_in_bytes);
  type = next_nonempty_category[type];
  for (; type < last_category_; type = next_nonempty_category[type + 1]) {
    node = TryFindNodeIn(type, size_in_bytes, node_size);
    if (node) break;
  }

  if (!node) {
    // Searching each element of the last category.
    type = last_category_;
    node = SearchForNodeInList(type, size_in_bytes, node_size);
  }

  // Updating cache
  if (node && categories_[type] == nullptr) {
    UpdateCacheAfterRemoval(type);
  }

#ifdef DEBUG
  CheckCacheIntegrity();
#endif

  if (node) {
    Page::FromAddress(node)->IncreaseAllocatedBytes(*node_size);
  }

  DCHECK(IsVeryLong() || Available() == SumFreeLists());
  return node;
}

// ------------------------------------------------
// FreeListManyCachedFastPathBase implementation

Address FreeListManyCachedFastPathBase::Allocate(size_t size_in_bytes,
                                                 size_t* node_size,
                                                 AllocationOrigin origin) {
  USE(origin);
  DCHECK_GE(kMaxBlockSize, size_in_bytes);
  Address node = kNullAddress;

  // Fast path part 1: searching the last categories
  FreeListCategoryType first_category =
      SelectFastAllocationFreeListCategoryType(size_in_bytes);
  FreeListCategoryType type = first_category;
  for (type = next_nonempty_category[type]; type <= last_category_;
       type = next_nonempty_category[type + 1]) {
    node = TryFindNodeIn(type, size_in_bytes, node_size);
    if (node) break;
  }

  // Fast path part 2: searching the medium categories for tiny objects
  if (small_blocks_mode_ == SmallBlocksMode::kAllow) {
    if (!node) {
      if (size_in_bytes <= kTinyObjectMaxSize) {
        DCHECK_EQ(kFastPathFirstCategory, first_category);
        for (type = next_nonempty_category[kFastPathFallBackTiny];
             type < kFastPathFirstCategory;
             type = next_nonempty_category[type + 1]) {
          node = TryFindNodeIn(type, size_in_bytes, node_size);
          if (node) break;
        }
        first_category = kFastPathFallBackTiny;
      }
    }
  }

  // Searching the last category
  if (!node) {
    // Searching each element of the last category.
    type = last_category_;
    node = SearchForNodeInList(type, size_in_bytes, node_size);
  }

  // Finally, search the most precise category
  if (!node) {
    type = SelectFreeListCategoryType(size_in_bytes);
    for (type = next_nonempty_category[type]; type < first_category;
         type = next_nonempty_category[type + 1]) {
      node = TryFindNodeIn(type, size_in_bytes, node_size);
      if (node) break;
    }
  }

  if (node) {
    if (categories_[type] == nullptr) UpdateCacheAfterRemoval(type);
    Page::FromAddress(node)->IncreaseAllocatedBytes(*node_size);
  }

#ifdef DEBUG
  CheckCacheIntegrity();
#endif

  DCHECK(IsVeryLong() || Available() == SumFreeLists());
  return node;
}

// ------------------------------------------------
// FreeListManyCachedOrigin implementation

Address FreeListManyCachedOrigin::Allocate(size_t size_in_bytes,
                                           size_t* node_size,
                                           AllocationOrigin origin) {
  if (origin == AllocationOrigin::kGC) {
    return FreeListManyCached::Allocate(size_in_bytes, node_size, origin);
  } else {
    return FreeListManyCachedFastPath::Allocate(size_in_bytes, node_size,
                                                origin);
  }
}

// ------------------------------------------------
// Generic FreeList methods (non alloc/free related)

void FreeList::Reset() {
  ForAllFreeListCategories(
      [this](FreeListCategory* category) { category->Reset(this); });
  for (int i = kFirstCategory; i < number_of_categories_; i++) {
    categories_[i] = nullptr;
  }
  wasted_bytes_ = 0;
  available_ = 0;
}

size_t FreeList::EvictFreeListItems(Page* page) {
  size_t sum = 0;
  page->ForAllFreeListCategories([this, &sum](FreeListCategory* category) {
    sum += category->available();
    RemoveCategory(category);
    category->Reset(this);
  });
  return sum;
}

void FreeList::RepairLists(Heap* heap) {
  ForAllFreeListCategories(
      [heap](FreeListCategory* category) { category->RepairFreeList(heap); });
}

bool FreeList::AddCategory(FreeListCategory* category) {
  FreeListCategoryType type = category->type();
  DCHECK_LT(type, number_of_categories_);
  FreeListCategory* top = categories_[type];

  if (category->is_empty()) return false;
  DCHECK_NE(top, category);

  // Common double-linked list insertion.
  if (top != nullptr) {
    category->InsertBefore(top);
  } else {
    DCHECK(category->next() == nullptr);
  }
  categories_[type] = category;

  IncreaseAvailableBytes(category->available());
  return true;
}

void FreeList::RemoveCategory(FreeListCategory* category) {
  FreeListCategoryType type = category->type();
  DCHECK_LT(type, number_of_categories_);
  FreeListCategory* top = categories_[type];

  if (category->is_linked(this)) {
    DecreaseAvailableBytes(category->available());
  }

  // Common double-linked list removal.
  if (top == category) {
    categories_[type] = category->next();
  }
  category->Unlink();
}

void FreeList::PrintCategories(FreeListCategoryType type) {
  FreeListCategoryIterator it(this, type);
  PrintF("FreeList[%p, top=%p, %d] ", static_cast<void*>(this),
         static_cast<void*>(categories_[type]), type);
  while (it.HasNext()) {
    FreeListCategory* current = it.Next();
    PrintF("%p -> ", static_cast<void*>(current));
  }
  PrintF("null\n");
}

#ifdef DEBUG
bool FreeList::IsVeryLong() {
  int len = 0;
  for (int i = kFirstCategory; i < number_of_categories_; i++) {
    FreeListCategoryIterator it(this, static_cast<FreeListCategoryType>(i));
    while (it.HasNext()) {
      len += it.Next()->FreeListLength();
      if (len >= kVeryLongFreeList) return true;
    }
  }
  return false;
}

// This can take a very long time because it is linear in the number of entries
// on the free list, so it should not be called if FreeListLength returns
// kVeryLongFreeList.
size_t FreeList::SumFreeLists() {
  size_t sum = 0;
  ForAllFreeListCategories(
      [&sum](FreeListCategory* category) { sum += category->SumFreeList(); });
  return sum;
}
#endif

}  // namespace internal
}  // namespace v8
