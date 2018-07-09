// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/region-allocator.h"

#include "src/base/bits.h"
#include "src/base/list.h"
#include "src/ostreams.h"
#include "src/utils.h"

namespace v8 {
namespace internal {

// If |free_size| < |region_size| * |kMaxLoadFactorForRandomization| stop trying
// to randomize region allocation.
constexpr double kMaxLoadFactorForRandomization = 0.40;

// Max number of attempts to allocate page at random address.
constexpr int kMaxRandomizationAttempts = 3;

RegionAllocator::RegionAllocator(Address memory_region_begin,
                                 size_t memory_region_size,
                                 size_t min_region_size)
    : region_address_(memory_region_begin),
      region_size_(memory_region_size),
      region_size_in_min_regions_(region_size_ / min_region_size),
      max_load_for_randomization_(
          static_cast<size_t>(region_size_ * kMaxLoadFactorForRandomization)),
      free_size_(0),
      min_region_size_(min_region_size) {
  DCHECK_LT(begin(), end());
  DCHECK(base::bits::IsPowerOfTwo(min_region_size_));
  CHECK_EQ(region_size_, RoundDown(region_size_, min_region_size_));
  CHECK(IsAddressAligned(region_address_, min_region_size_));

  // Initial region.
  Region* region = new Region(region_address_, region_size_, false);

  all_regions_.insert(region);
  all_regions_list_.PushBack(region);

  FreeListAddRegion(region);
}

RegionAllocator::~RegionAllocator() {
  for (Region* region : all_regions_) {
    delete region;
  }
}

RegionAllocator::Region* RegionAllocator::FindRegion(Address address) {
  Region key(address, 0, false);
  auto iter = all_regions_.lower_bound(&key);
  // Find a region with address <= than the requested one (the |all_regions_|
  // stores regions in address descending order, so the lower_bound() does
  // exactly what is needed).
  if (iter == all_regions_.end()) return nullptr;
  Region* region = *iter;
  DCHECK_LE(region->begin(), address);
  return address < region->end() ? region : nullptr;
}

void RegionAllocator::FreeListAddRegion(Region* region) {
  free_size_ += region->size();
  free_regions_.insert(region);
}

RegionAllocator::Region* RegionAllocator::FreeListFindRegion(size_t size) {
  Region key(0, size, false);
  auto iter = free_regions_.lower_bound(&key);
  return iter == free_regions_.end() ? nullptr : *iter;
}

void RegionAllocator::FreeListRemoveRegion(Region* region) {
  auto iter = free_regions_.find(region);
  DCHECK_NE(iter, free_regions_.end());
  DCHECK_LE(region->size(), free_size_);
  free_size_ -= region->size();
  free_regions_.erase(iter);
}

RegionAllocator::Region* RegionAllocator::Split(Region* region,
                                                size_t new_size) {
  DCHECK_EQ(new_size, RoundDown(new_size, min_region_size_));
  DCHECK_GT(region->size(), new_size);

  // Create new region and put it to the lists after the |region|.
  Region* new_region =
      new Region(region->begin() + new_size, region->size() - new_size, false);
  if (!region->is_used()) {
    // Remove region from the free list before updating it's size.
    FreeListRemoveRegion(region);
  }
  region->set_size(new_size);

  all_regions_.insert(new_region);
  all_regions_list_.InsertAfter(new_region, region);

  FreeListAddRegion(region);
  FreeListAddRegion(new_region);
  return new_region;
}

void RegionAllocator::Merge(Region* prev, Region* next) {
  DCHECK_EQ(prev->end(), next->begin());
  prev->set_size(prev->size() + next->size());

  auto iter = all_regions_.find(next);
  DCHECK_NE(iter, all_regions_.end());
  all_regions_.erase(iter);
  all_regions_list_.Remove(next);

  // The |next| region must already not be in the free list.
  DCHECK_EQ(free_regions_.find(next), free_regions_.end());
  delete next;
}

Address RegionAllocator::AllocateRegion(size_t* size) {
  DCHECK_NE(*size, 0);
  *size = RoundUp(*size, min_region_size_);
  return AllocateRegion(*size);
}

Address RegionAllocator::AllocateRegion(size_t size) {
  DCHECK_NE(size, 0);
  DCHECK_EQ(size, RoundDown(size, min_region_size_));

  Region* region = FreeListFindRegion(size);
  if (region == nullptr) return kAllocationFailure;

  if (region->size() != size) {
    Split(region, size);
  }
  DCHECK(IsAddressAligned(region->begin(), min_region_size_));
  DCHECK_EQ(region->size(), size);

  // Mark region as used.
  FreeListRemoveRegion(region);
  region->set_is_used(true);
  return region->begin();
}

Address RegionAllocator::AllocateRegion(base::RandomNumberGenerator* rng,
                                        size_t size) {
  if (free_size() >= max_load_for_randomization_) {
    // There is enough free space for trying to randomize the address.
    size_t random = 0;

    for (int i = 0; i < kMaxRandomizationAttempts; i++) {
      rng->NextBytes(&random, sizeof(random));
      size_t random_offset =
          min_region_size_ * (random % region_size_in_min_regions_);
      Address address = begin() + random_offset;
      if (AllocateRegionAt(address, size)) {
        return address;
      }
    }
    // Fall back to free list allocation.
  }
  return AllocateRegion(size);
}

bool RegionAllocator::AllocateRegionAt(Address requested_address,
                                       size_t* size) {
  *size = RoundUp(*size, min_region_size_);
  return AllocateRegionAt(requested_address, *size);
}

bool RegionAllocator::AllocateRegionAt(Address requested_address, size_t size) {
  DCHECK(IsAddressAligned(requested_address, min_region_size_));
  DCHECK_NE(size, 0);
  DCHECK_EQ(size, RoundDown(size, min_region_size_));

  Address requested_end = requested_address + size;
  DCHECK_LE(requested_end, end());

  Region* region = FindRegion(requested_address);
  if (region == nullptr || region->is_used() || region->end() < requested_end) {
    return false;
  }
  // Found free region that includes the requested one.
  if (region->begin() != requested_address) {
    // Split the region at the |requested_address| boundary.
    size_t new_size = requested_address - region->begin();
    DCHECK_EQ(new_size, RoundDown(new_size, min_region_size_));
    region = Split(region, new_size);
  }
  if (region->end() != requested_end) {
    // Split the region at the |requested_end| boundary.
    Split(region, size);
  }
  DCHECK_EQ(region->begin(), requested_address);
  DCHECK_EQ(region->size(), size);

  // Mark region as used.
  FreeListRemoveRegion(region);
  region->set_is_used(true);
  return true;
}

size_t RegionAllocator::FreeRegion(Address address) {
  Region* region = FindRegion(address);
  if (region == nullptr || region->begin() != address || !region->is_used()) {
    return 0;
  }

  size_t size = region->size();
  // The region must not be in the free list.
  DCHECK_EQ(free_regions_.find(region), free_regions_.end());

  region->set_is_used(false);

  // Try merging this region with surrounding regions if they are free.

  Region* next = region->next();
  if (next && !next->is_used()) {
    // |next| region object will be deleted during merge, remove it from the
    // free list.
    FreeListRemoveRegion(next);
    Merge(region, next);
  }
  Region* prev = region->prev();
  if (prev && !prev->is_used()) {
    // |prev|'s size will change, we'll have to re-insert it into the proper
    // place.
    FreeListRemoveRegion(prev);
    Merge(prev, region);
    region = prev;
  }
  FreeListAddRegion(region);
  return size;
}

void RegionAllocator::Print() const {
  StdoutStream os;
  Print(os);
  os << std::flush;
}

void RegionAllocator::Region::Print(std::ostream& os) const {
  os << "[" << begin() << ", " << end() << "), size: " << size()
     << ", is_used: " << is_used();
}

void RegionAllocator::Print(std::ostream& os) const {
  std::ios::fmtflags flags = os.flags(std::ios::hex | std::ios::showbase);
  os << "RegionAllocator: [" << begin() << ", " << end() << ")";
  os << "\nsize: " << size();
  os << "\nfree_size: " << free_size();
  os << "\nmin_region_size: " << min_region_size_;

  os << "\nall regions: ";
  for (const Region* region = all_regions_list_.front(); region != nullptr;
       region = region->next()) {
    os << "\n  ";
    region->Print(os);
  }

  os << "\nfree regions: ";
  for (const Region* region : free_regions_) {
    os << "\n  ";
    region->Print(os);
  }
  os << "\n";
  os.flags(flags);
}

}  // namespace internal
}  // namespace v8
