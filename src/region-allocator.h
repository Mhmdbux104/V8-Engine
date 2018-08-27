// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_REGION_ALLOCATOR_H_
#define V8_REGION_ALLOCATOR_H_

#include <set>
#include <unordered_map>

#include "include/v8-platform.h"
#include "src/allocation.h"
#include "src/base/list.h"
#include "src/base/utils/random-number-generator.h"
#include "testing/gtest/include/gtest/gtest_prod.h"  // nogncheck

namespace v8 {
namespace internal {

// Helper class for managing used/free regions within [address, address+size)
// region. Minimum allocation unit is |min_region_size|.
// Requested allocation size is rounded up to |min_region_size|.
// The region allocation algorithm implements best-fit with coalescing strategy:
// it tries to find a smallest suitable free region upon allocation and tries
// to merge region with its neighbors upon freeing.
//
// This class does not perform any actual region reservation.
// Not thread-safe.
class V8_EXPORT_PRIVATE RegionAllocator final {
 public:
  static constexpr Address kAllocationFailure = static_cast<Address>(-1);

  RegionAllocator(Address address, size_t size, size_t min_region_size);
  ~RegionAllocator();

  // Allocates region of |*size| rounded up to |min_region_size|. Returns
  // the address of the region on success or kAllocationFailure. On success
  // the |*size| is set to the actual size of the region.
  Address AllocateRegion(size_t* size);
  // Same as previous method but the |size| must be |min_region_size|-aligned.
  Address AllocateRegion(size_t size);
  // Same as above but tries to randomize the region displacement.
  Address AllocateRegion(base::RandomNumberGenerator* rng, size_t size);

  // Allocates region of |*size| at given address if it's free.
  // Address must be |min_region_size|-aligned. On success returns true and
  // the |*size| is set to the actual size of the allocated region.
  // This kind of allocation is supposed to be used during setup phase to mark
  // certain regions as used or for randomizing regions displacement.
  bool AllocateRegionAt(Address requested_address, size_t* size);
  // Same as previous method but the |size| must be |min_region_size|-aligned.
  bool AllocateRegionAt(Address requested_address, size_t size);

  // Frees region at given |address|, returns the size of the region.
  // The region must be previously allocated. Return 0 on failure.
  size_t FreeRegion(Address address);

  Address begin() const { return region_address_; }
  Address end() const { return region_address_ + region_size_; }
  size_t size() const { return region_size_; }

  // Total size of not yet aquired regions.
  size_t free_size() const { return free_size_; }

  void Print() const;
  void Print(std::ostream& os) const;

 private:
  class Region {
   public:
    Address begin() const { return address_; }
    Address end() const { return address_ + size_; }

    size_t size() const { return size_; }
    void set_size(size_t size) { size_ = size; }

    bool is_used() const { return is_used_; }
    void set_is_used(bool used) { is_used_ = used; }

    base::ListNode<Region>& list_node() { return list_node_; }

    Region* next() { return list_node_.next(); }
    const Region* next() const { return list_node_.next(); }

    Region* prev() { return list_node_.prev(); }
    const Region* prev() const { return list_node_.prev(); }

    Region(Address address, size_t size, bool is_used)
        : address_(address), size_(size), is_used_(is_used) {}

    void Print(std::ostream& os) const;

   private:
    // Node of doubly linked list of all used and free regions ordered by
    // start addresses.
    base::ListNode<Region> list_node_;
    Address address_;
    size_t size_;
    bool is_used_;
  };

  // Region start.
  const Address region_address_;
  // The whole region size in bytes.
  const size_t region_size_;
  // Number of |min_region_size_| in the whole region.
  const size_t region_size_in_min_regions_;

  // If the free size is less than this value - stop trying to randomize the
  // allocation addresses.
  const size_t max_load_for_randomization_;

  // Size of all free regions.
  size_t free_size_;

  // Minimum region size. Must be a pow of 2.
  const size_t min_region_size_;

  // Doubly linked list of all (used and free) regions ordered by addresses.
  // It is used for finding neighbor regions for merging.
  base::List<Region> all_regions_list_;

  struct ReverseAddressOrder {
    bool operator()(const Region* a, const Region* b) const {
      return a->begin() > b->begin();
    }
  };
  // All regions ordered by addresses.
  std::set<Region*, ReverseAddressOrder> all_regions_;

  struct SizeAddressOrder {
    bool operator()(const Region* a, const Region* b) const {
      if (a->size() != b->size()) return a->size() < b->size();
      return a->begin() < b->begin();
    }
  };
  // Free regions ordered by sizes and addresses.
  std::set<Region*, SizeAddressOrder> free_regions_;

  // Returns region containing given address or nullptr.
  Region* FindRegion(Address address);

  // Adds given region to the set of free regions.
  void FreeListAddRegion(Region* region);

  // Finds best-fit free region for given size.
  Region* FreeListFindRegion(size_t size);

  // Removes given region from the set of free regions.
  void FreeListRemoveRegion(Region* region);

  // Splits given |region| into two: one of |new_size| size and a new one
  // having the rest. The new region is returned.
  Region* Split(Region* region, size_t new_size);

  // For two coalescing regions merges |next| to |prev| and deletes |next|.
  void Merge(Region* prev, Region* next);

  FRIEND_TEST(RegionAllocatorTest, AllocateRegionRandom);
  FRIEND_TEST(RegionAllocatorTest, Fragmentation);
  FRIEND_TEST(RegionAllocatorTest, FindRegion);

  DISALLOW_COPY_AND_ASSIGN(RegionAllocator);
};

}  // namespace internal
}  // namespace v8

#endif  // V8_REGION_ALLOCATOR_H_
