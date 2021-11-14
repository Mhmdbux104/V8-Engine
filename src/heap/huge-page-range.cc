#include "src/heap/huge-page-range.h"

#include <sys/mman.h>

#include <iostream>

#include "src/heap/memory-allocator.h"
#include "src/heap/memory-chunk.h"

namespace v8 {
namespace internal {

HugePageRange* HugePageRange::Initialize(Heap* heap, BaseSpace* owner,
                                         VirtualMemory reservation) {
  HugePageRange* range = new HugePageRange();
  range->heap_ = heap;
  range->set_owner(owner);
  int madvise_ret = madvise(reinterpret_cast<void*>(reservation.address()),
                            reservation.size(), MADV_HUGEPAGE);
  if (madvise_ret) {
    reservation.Free();
    delete range;
    return nullptr;
  }
  range->reserved_ = std::move(reservation);
  return range;
}

void HugePageRange::InitializePooled(HugePageRange* range, Heap* heap,
                                     BaseSpace* owner) {
  DCHECK(range->reserved_.IsReserved());
  range->Reset();
  range->heap_ = heap;
  range->owner_ = owner;
}

HugePageRange* HugePageRange::FromAddress(Address a) {
  DCHECK(!V8_ENABLE_THIRD_PARTY_HEAP_BOOL);
  return reinterpret_cast<HugePageRange*>(BaseAddress(a));
}

void HugePageRange::Reset() {
  page_num_ = 0;
  pre_freed_ = false;
  pooled_ = false;
  owner_ = nullptr;
}

#ifdef DEBUG
void HugePageRange::Print() {
  std::cout << "HugePageRange::Print start" << std::endl;
  for (HugePageRange::PageIterator iter = begin(); iter != end(); ++iter) {
    Page* page = *iter;
    std::cout << page << std::endl;
  }
  std::cout << "HugePageRange::Print end" << std::endl << std::endl;
}
#endif

}  // namespace internal
}  // namespace v8