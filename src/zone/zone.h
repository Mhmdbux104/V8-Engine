// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_ZONE_ZONE_H_
#define V8_ZONE_ZONE_H_

#include <limits>

#include "src/base/hashmap.h"
#include "src/base/logging.h"
#include "src/globals.h"
#include "src/splay-tree.h"
#include "src/utils.h"
#include "src/zone/accounting-allocator.h"

#ifndef ZONE_NAME
#define STRINGIFY(x) #x
#define TOSTRING(x) STRINGIFY(x)
#define ZONE_NAME __FILE__ ":" TOSTRING(__LINE__)
#endif

namespace v8 {
namespace internal {

// The Zone supports very fast allocation of small chunks of
// memory. The chunks cannot be deallocated individually, but instead
// the Zone supports deallocating all chunks in one fast
// operation. The Zone is used to hold temporary data structures like
// the abstract syntax tree, which is deallocated after compilation.
//
// Note: There is no need to initialize the Zone; the first time an
// allocation is attempted, a segment of memory will be requested
// through the allocator.
//
// Note: The implementation is inherently not thread safe. Do not use
// from multi-threaded code.

template <typename T>
class CompressedZonePointer;

template <typename T>
class CompressedZonePointer2;

template <typename T>
class ZoneList;

template <typename T>
class CompressedZonePtrList;


// No compression by default.
template <size_t N>
struct ZoneCompressionPolicy {
  using AccountingAllocator = MallocAccountingAllocator;

  template <typename T>
  using ZonePtrField = T*;

  template <typename T>
  using ZonePtrList = ZoneList<T*>;
};

// Enable compression on 64-bit architectures.
template <>
struct ZoneCompressionPolicy<8> {
  using AccountingAllocator = BoundedAccountingAllocator;

  template <typename T>
  using ZonePtrField = CompressedZonePointer<T>;

  template <typename T>
  using ZonePtrList = CompressedZonePtrList<T>;
};

typedef ZoneCompressionPolicy<kPointerSize> PlatformZoneCompressionPolicy;

using AccountingAllocator = typename PlatformZoneCompressionPolicy::AccountingAllocator;

// ZonePtrField is a type for pointer-to-ZoneObject field that can be
// embedded to ZoneObject allocated in the same zone as the pointed object.
// ZonePtrField objects must not be be allocated on the stack or in C++ heap.
template <typename T>
using ZonePtrField = typename PlatformZoneCompressionPolicy::ZonePtrField<T>;

// ZonePtrList is a ZoneList of pointers to ZoneObjects allocated in the same
// zone as the list object.
template <typename T>
using ZonePtrList = typename PlatformZoneCompressionPolicy::ZonePtrList<T>;

enum class SegmentSize { kLarge, kDefault };

#define ZONE_NEW(zone, Type, ...) new (zone, alignof(Type)) Type(__VA_ARGS__)
//#define ZONE_NEW(zone, Type, ...) new (zone) Type(__VA_ARGS__)

class V8_EXPORT_PRIVATE Zone final {
 public:
  // Never allocate segments smaller than this size in bytes.
  static const size_t kMinimumSegmentSize = 8 * KB;

  // Never allocate segments larger than this size in bytes.
  static const size_t kMaximumSegmentSize = 1 * MB;

  // Report zone excess when allocation exceeds this limit.
  static const size_t kExcessLimit = 256 * MB;

  Zone(AccountingAllocator* allocator, const char* name,
       SegmentSize segment_size = SegmentSize::kDefault);
  ~Zone();

  // Allocate 'size' bytes of memory in the Zone; expands the Zone by
  // allocating new segments of memory on demand using malloc().
  void* New(size_t size, size_t alignment = kAlignmentInBytes);

  template <typename T>
  T* NewArray(size_t length) {
    DCHECK_LT(length, std::numeric_limits<size_t>::max() / sizeof(T));
    return static_cast<T*>(New(length * sizeof(T)));
  }

  // Seals the zone to prevent any further allocation.
  void Seal() { sealed_ = true; }

  // Returns true if more memory has been allocated in zones than
  // the limit allows.
  bool excess_allocation() const {
    return segment_bytes_allocated_ > kExcessLimit;
  }

  const char* name() const { return name_; }

  size_t allocation_size() const { return allocation_size_; }

  AccountingAllocator* allocator() const { return allocator_; }

  // All pointers returned from New() are 8-byte aligned.
  static const size_t kMinAlignmentInBytes = 4;
  static const size_t kAlignmentInBytes = 8;

 private:
  // Deletes all objects and free all memory allocated in the Zone.
  void DeleteAll();

  // The number of bytes allocated in this zone so far.
  size_t allocation_size_;

  // The number of bytes allocated in segments.  Note that this number
  // includes memory allocated from the OS but not yet allocated from
  // the zone.
  size_t segment_bytes_allocated_;

  // Expand the Zone to hold at least 'size' more bytes and allocate
  // the bytes. Returns the address of the newly allocated chunk of
  // memory in the Zone. Should only be called if there isn't enough
  // room in the Zone already.
  Address NewExpand(size_t size);

  // Creates a new segment, sets it size, and pushes it to the front
  // of the segment chain. Returns the new segment.
  inline Segment* NewSegment(size_t requested_size);

  // The free region in the current (front) segment is represented as
  // the half-open interval [position, limit). The 'position' variable
  // is guaranteed to be aligned as dictated by kAlignment.
  Address position_;
  Address limit_;

  AccountingAllocator* allocator_;

  Segment* segment_head_;
  const char* name_;
  bool sealed_;
  SegmentSize segment_size_;
};

// ZoneObject is an abstraction that helps define classes of objects
// allocated in the Zone. Use it as a base class; see ast.h.
class ZoneObject {
 public:
  // Allocate a new ZoneObject of 'size' bytes in the Zone.
  void* operator new(size_t size, Zone* zone) { return zone->New(size); }
  void* operator new(size_t size, Zone* zone, size_t alignment) { return zone->New(size, alignment); }

  // Ideally, the delete operator should be private instead of
  // public, but unfortunately the compiler sometimes synthesizes
  // (unused) destructors for classes derived from ZoneObject, which
  // require the operator to be visible. MSVC requires the delete
  // operator to be public.

  // ZoneObjects should never be deleted individually; use
  // Zone::DeleteAll() to delete all zone objects in one go.
  void operator delete(void*, size_t) { UNREACHABLE(); }
  void operator delete(void* pointer, Zone* zone) { UNREACHABLE(); }
};

// Compressed pointer using aligned-base-relative addressing compression.
template <typename T>
class CompressedZonePointer {
 public:
  // Can be memcopied to another location, recompression is not required.
  static constexpr bool kIsFundamental = true;

  static constexpr size_t kZoneAlignment =
      BoundedAccountingAllocator::kReservedRegionAlignment;
  static_assert(base::bits::IsPowerOfTwo(kZoneAlignment), "Bad zone alignment");

  static const size_t kOffsetMask = kZoneAlignment - 1;

  CompressedZonePointer() = default;
//  explicit CompressedZonePointer(const CompressedZonePointer& other) {
//    *this = other;
//  }
  explicit CompressedZonePointer(T* value) { *this = value; }

  CompressedZonePointer& operator=(const CompressedZonePointer& other) {
    compressed_value_ = other.compressed_value_;
    return *this;
  }

  CompressedZonePointer& operator=(T* value) {
    compressed_value_ = Compress(this, value);
    return *this;
  }

  T& operator*() const { return *Decompress(); }
  T* operator->() const { return Decompress(); }

  operator T*() const { return Decompress(); }

 private:
  static Address base_of(const void* zone_pointer) {
    return reinterpret_cast<Address>(zone_pointer) & ~kOffsetMask;
  }
  // Hide move constructor in order to avoid accidental creation of temporary
  // compressed pointer object living on stack and therefore outside of the zone
  // address space.
//  template <class U>
//  CompressedZonePointer(const CompressedZonePointer<U>&&);

  T* Decompress() const { return Decompress(this, compressed_value_); }

  static constexpr bool kBranchless = true;

  static uint32_t Compress(const void* zone_pointer, const T* value) {
    if (kBranchless) {
      intptr_t mask = intptr_t{value == nullptr} - 1;
      Address base = base_of(zone_pointer);
      Address diff = (reinterpret_cast<Address>(value) - base) & mask;
      DCHECK(is_uint32(diff));
      return static_cast<uint32_t>(diff);
    } else {
      if (value == nullptr) return 0;
      Address base = base_of(zone_pointer);
      DCHECK_EQ(base, base_of(value));
      Address diff = reinterpret_cast<Address>(value) - base;
      DCHECK_NE(diff, 0);
      CHECK(is_uint32(diff));
      return static_cast<uint32_t>(diff);
    }
  }

  static T* Decompress(const void* zone_pointer, uint32_t compressed_value) {
    if (kBranchless) {
      intptr_t mask = intptr_t{compressed_value == 0} - 1;
      Address address = (base_of(zone_pointer) + compressed_value) & mask;
      return reinterpret_cast<T*>(address);
    } else {
      if (compressed_value == 0) return nullptr;
      Address address = base_of(zone_pointer) + compressed_value;
      return reinterpret_cast<T*>(address);
    }
  }

  uint32_t compressed_value_ = 0;
};

// Compressed pointer using field-relative addressing compression.
template <typename T>
class CompressedZonePointer2 {
 public:
  // Can't be memcopied to another location, recompression is required.
  static constexpr bool kIsFundamental = false;

  CompressedZonePointer2() = default;
  explicit CompressedZonePointer2(const CompressedZonePointer2& other) {
    *this = other;
  }
  explicit CompressedZonePointer2(T* value) { *this = value; }

  CompressedZonePointer2& operator=(const CompressedZonePointer2& other) {
    Recompress(other);
    return *this;
  }

  CompressedZonePointer2& operator=(T* value) {
    Compress(value);
    return *this;
  }

  T& operator*() const { return *Decompress(); }
  T* operator->() const { return Decompress(); }

  operator T*() const { return Decompress(); }

 private:
  // Hide move constructor in order to avoid accidental creation of temporary
  // compressed pointer object living on stack and therefore outside of the zone
  // address space.
  template <class U>
  CompressedZonePointer2(const CompressedZonePointer2<U>&&);

  void Compress(T* value) { compressed_value_ = Compress(this, value); }

  T* Decompress() const { return Decompress(this, compressed_value_); }

  template <typename U>
  void Recompress(const CompressedZonePointer2<U>& other) {
    compressed_value_ = Recompress(this, &other, other.compressed_value_);
    DCHECK_EQ(compressed_value_, Compress(this, other.Decompress()));
  }

  static int32_t Compress(const void* base, T* value) {
    if (value == nullptr) return 0;
    intptr_t diff =
        reinterpret_cast<intptr_t>(value) - reinterpret_cast<intptr_t>(base);
    DCHECK_NE(diff, 0);
    DCHECK(is_int32(diff));
    return static_cast<int32_t>(diff);
  }

  static T* Decompress(const void* base, int32_t compressed_value) {
    if (compressed_value == 0) return nullptr;
    intptr_t address = reinterpret_cast<intptr_t>(base) + compressed_value;
    return reinterpret_cast<T*>(address);
  }

  static int32_t Recompress(const void* new_base, const void* base,
                            int32_t compressed_value) {
    if (compressed_value == 0) return compressed_value;
    intptr_t address = reinterpret_cast<intptr_t>(base) + compressed_value;
    intptr_t diff = address - reinterpret_cast<intptr_t>(new_base);
    CHECK(is_int32(diff));
    return static_cast<int32_t>(diff);
  }

  int32_t compressed_value_ = 0;
};

// The ZoneAllocationPolicy is used to specialize generic data
// structures to allocate themselves and their elements in the Zone.
class ZoneAllocationPolicy final {
 public:
  explicit ZoneAllocationPolicy(Zone* zone) : zone_(zone) {}
  void* New(size_t size) { return zone()->New(size); }
  static void Delete(void* pointer) {}
  Zone* zone() const { return zone_; }

 private:
  Zone* zone_;
};

template <typename T>
class Vector;


// ZoneLists are growable lists with constant-time access to the
// elements. The list itself and all its elements are allocated in the
// Zone. ZoneLists cannot be deleted individually; you can delete all
// objects in the Zone by calling Zone::DeleteAll().
template <typename T>
class ZoneList final {
 public:
  // Construct a new ZoneList with the given capacity; the length is
  // always zero. The capacity must be non-negative.
  ZoneList(int capacity, Zone* zone) { Initialize(capacity, zone); }
  // Construct a new ZoneList from a std::initializer_list
  ZoneList(std::initializer_list<T> list, Zone* zone) {
    Initialize(static_cast<int>(list.size()), zone);
    for (auto& i : list) Add(i, zone);
  }
  // Construct a new ZoneList by copying the elements of the given ZoneList.
  ZoneList(const ZoneList<T>& other, Zone* zone) {
    Initialize(other.length(), zone);
    AddAll(other, zone);
  }

  V8_INLINE ~ZoneList() { DeleteData(data_); }

  // Please the MSVC compiler.  We should never have to execute this.
  V8_INLINE void operator delete(void* p, ZoneAllocationPolicy allocator) {
    UNREACHABLE();
  }

  void* operator new(size_t size, Zone* zone) { return zone->New(size); }
  void* operator new(size_t size, Zone* zone, size_t alignment) { return zone->New(size, alignment); }

  // Returns a reference to the element at index i. This reference is not safe
  // to use after operations that can change the list's backing store
  // (e.g. Add).
  inline T& operator[](int i) const {
    DCHECK_LE(0, i);
    DCHECK_GT(static_cast<unsigned>(length_), static_cast<unsigned>(i));
    return data_[i];
  }
  inline T& at(int i) const { return operator[](i); }
  inline T& last() const { return at(length_ - 1); }
  inline T& first() const { return at(0); }

  typedef T* iterator;
  inline iterator begin() const { return &data_[0]; }
  inline iterator end() const { return &data_[length_]; }

  V8_INLINE bool is_empty() const { return length_ == 0; }
  V8_INLINE int length() const { return length_; }
  V8_INLINE int capacity() const { return capacity_; }

  Vector<T> ToVector() const { return Vector<T>(data_, length_); }

  Vector<const T> ToConstVector() const {
    return Vector<const T>(data_, length_);
  }

  V8_INLINE void Initialize(int capacity, Zone* zone) {
    DCHECK_GE(capacity, 0);
    data_ = (capacity > 0) ? NewData(capacity, ZoneAllocationPolicy(zone))
                           : nullptr;
    capacity_ = capacity;
    length_ = 0;
  }

  // Adds a copy of the given 'element' to the end of the list,
  // expanding the list if necessary.
  void Add(const T& element, Zone* zone);
  // Add all the elements from the argument list to this list.
  void AddAll(const ZoneList<T>& other, Zone* zone);
  // Add all the elements from the vector to this list.
  void AddAll(const Vector<T>& other, Zone* zone);
  // Inserts the element at the specific index.
  void InsertAt(int index, const T& element, Zone* zone);

  // Added 'count' elements with the value 'value' and returns a
  // vector that allows access to the elements. The vector is valid
  // until the next change is made to this list.
  Vector<T> AddBlock(T value, int count, Zone* zone);

  // Overwrites the element at the specific index.
  void Set(int index, const T& element);

  // Removes the i'th element without deleting it even if T is a
  // pointer type; moves all elements above i "down". Returns the
  // removed element.  This function's complexity is linear in the
  // size of the list.
  T Remove(int i);

  // Removes the last element without deleting it even if T is a
  // pointer type. Returns the removed element.
  V8_INLINE T RemoveLast() { return Remove(length_ - 1); }

  // Clears the list by freeing the storage memory. If you want to keep the
  // memory, use Rewind(0) instead. Be aware, that even if T is a
  // pointer type, clearing the list doesn't delete the entries.
  V8_INLINE void Clear();

  // Drops all but the first 'pos' elements from the list.
  V8_INLINE void Rewind(int pos);

  inline bool Contains(const T& elm) const;
  inline bool Contains(const T&& elm) const;

  // Iterate through all list entries, starting at index 0.
  template <class Visitor>
  void Iterate(Visitor* visitor);

  // Sort all list entries (using QuickSort)
  template <typename CompareFunction>
  void Sort(CompareFunction cmp);
  template <typename CompareFunction>
  void StableSort(CompareFunction cmp, size_t start, size_t length);

  void operator delete(void* pointer) { UNREACHABLE(); }
  void operator delete(void* pointer, Zone* zone) { UNREACHABLE(); }

 private:
  T* data_;
  int capacity_;
  int length_;

  V8_INLINE T* NewData(int n, ZoneAllocationPolicy allocator) {
    return static_cast<T*>(allocator.New(n * sizeof(T)));
  }
  V8_INLINE void DeleteData(T* data) { ZoneAllocationPolicy::Delete(data); }

  // Increase the capacity of a full list, and add an element.
  // List must be full already.
  void ResizeAdd(const T& element, ZoneAllocationPolicy allocator);

  // Inlined implementation of ResizeAdd, shared by inlined and
  // non-inlined versions of ResizeAdd.
  void ResizeAddInternal(const T& element, ZoneAllocationPolicy allocator);

  // Resize the list.
  void Resize(int new_capacity, ZoneAllocationPolicy allocator);

  DISALLOW_COPY_AND_ASSIGN(ZoneList);
};

template <typename T>
class CompressedZonePtrList final {
 public:
  // Construct a new ZoneList with the given capacity; the length is
  // always zero. The capacity must be non-negative.
  CompressedZonePtrList(int capacity, Zone* zone) { Initialize(capacity, zone); }
  // Construct a new ZoneList from a std::initializer_list
  CompressedZonePtrList(std::initializer_list<T*> list, Zone* zone) {
    Initialize(static_cast<int>(list.size()), zone);
    for (auto& i : list) Add(i, zone);
  }
  // Construct a new ZoneList by copying the elements of the given ZoneList.
  CompressedZonePtrList(const CompressedZonePtrList<T>& other, Zone* zone) {
    Initialize(other.length(), zone);
    AddAll(other, zone);
  }

  V8_INLINE ~CompressedZonePtrList() { DeleteData(data_); }

  // Please the MSVC compiler.  We should never have to execute this.
  V8_INLINE void operator delete(void* p, ZoneAllocationPolicy allocator) {
    UNREACHABLE();
  }

  void* operator new(size_t size, Zone* zone) { return zone->New(size); }
  void* operator new(size_t size, Zone* zone, size_t alignment) { return zone->New(size, alignment); }

  // Returns a reference to the element at index i. This reference is not safe
  // to use after operations that can change the list's backing store
  // (e.g. Add).
  inline ZonePtrField<T>& operator[](int i) const {
    DCHECK_LE(0, i);
    DCHECK_GT(static_cast<unsigned>(length_), static_cast<unsigned>(i));
    return data_[i];
  }
  inline ZonePtrField<T>& at(int i) const { return operator[](i); }
  inline ZonePtrField<T>& last() const { return at(length_ - 1); }
  inline ZonePtrField<T>& first() const { return at(0); }

//  typedef ZonePtrField<T>* iterator;
//  inline iterator begin() const { return &data_[0]; }
//  inline iterator end() const { return &data_[length_]; }
  class Iterator {
   public:
    Iterator() : ptr_(nullptr) {}
    explicit Iterator(ZonePtrField<T>* ptr) : ptr_(ptr) {}

    T* operator*() const { return static_cast<T*>(*ptr_); }

    bool operator==(const Iterator& other) const {
      return ptr_ == other.ptr_;
    }

    bool operator!=(const Iterator& other) const {
      return ptr_ != other.ptr_;
    }

    Iterator& operator++ () { // prefix ++
      ++ptr_;
      return *this;
    }

    Iterator& operator++ (int) { // postfix ++
      Iterator temp(*this);
      ++(*this);
      return temp;
    }

    Iterator& operator+(int offset) {
      ptr_ += offset;
      return *this;
    }

    Iterator& operator-(int offset) {
      ptr_ -= offset;
      return *this;
    }

   private:
    ZonePtrField<T>* ptr_;
  };
  typedef Iterator iterator;
  inline iterator begin() const { return Iterator(&data_[0]); }
  inline iterator end() const { return Iterator(&data_[length_]); }

  V8_INLINE bool is_empty() const { return length_ == 0; }
  V8_INLINE int length() const { return length_; }
  V8_INLINE int capacity() const { return capacity_; }

  V8_INLINE void Initialize(int capacity, Zone* zone) {
    DCHECK_GE(capacity, 0);
    data_ = (capacity > 0) ? NewData(capacity, ZoneAllocationPolicy(zone))
                           : nullptr;
    capacity_ = capacity;
    length_ = 0;
  }

  // Adds a copy of the given 'element' to the end of the list,
  // expanding the list if necessary.
  void Add(T* element, Zone* zone);
  // Add all the elements from the argument list to this list.
  void AddAll(const CompressedZonePtrList<T>& other, Zone* zone);
  // Add all the elements from the vector to this list.
//  void AddAll(const Vector<T>& other, Zone* zone);
  // Inserts the element at the specific index.
  void InsertAt(int index, T* element, Zone* zone);

//  // Added 'count' elements with the value 'value' and returns a
//  // vector that allows access to the elements. The vector is valid
//  // until the next change is made to this list.
//  Vector<T> AddBlock(T value, int count, Zone* zone);

  // Overwrites the element at the specific index.
  void Set(int index, T* element);

  // Removes the i'th element without deleting it even if T is a
  // pointer type; moves all elements above i "down". Returns the
  // removed element.  This function's complexity is linear in the
  // size of the list.
  T* Remove(int i);

  // Removes the last element without deleting it even if T is a
  // pointer type. Returns the removed element.
  V8_INLINE T* RemoveLast() { return Remove(length_ - 1); }

  // Clears the list by freeing the storage memory. If you want to keep the
  // memory, use Rewind(0) instead. Be aware, that even if T is a
  // pointer type, clearing the list doesn't delete the entries.
  V8_INLINE void Clear();

  // Drops all but the first 'pos' elements from the list.
  V8_INLINE void Rewind(int pos);

  inline bool Contains(const T* elm) const;

  // Iterate through all list entries, starting at index 0.
  template <class Visitor>
  void Iterate(Visitor* visitor);

//  // Sort all list entries (using QuickSort)
//  template <typename CompareFunction>
//  void Sort(CompareFunction cmp);
//  template <typename CompareFunction>
//  void StableSort(CompareFunction cmp, size_t start, size_t length);

  void operator delete(void* pointer) { UNREACHABLE(); }
  void operator delete(void* pointer, Zone* zone) { UNREACHABLE(); }

 private:
//  CompressedZonePointer<CompressedZonePointer<T>> data_;
//  CompressedZonePointer<T>* data_;
  ZonePtrField<T>* data_;
  int capacity_;
  int length_;

  V8_INLINE ZonePtrField<T>* NewData(int n, ZoneAllocationPolicy allocator) {
    return static_cast<ZonePtrField<T>*>(allocator.New(n * sizeof(ZonePtrField<T>)));
  }
  V8_INLINE void DeleteData(ZonePtrField<T>* data) { ZoneAllocationPolicy::Delete(data); }

  // Increase the capacity of a full list, and add an element.
  // List must be full already.
  void ResizeAdd(T* element, ZoneAllocationPolicy allocator);

  // Inlined implementation of ResizeAdd, shared by inlined and
  // non-inlined versions of ResizeAdd.
  void ResizeAddInternal(T* element, ZoneAllocationPolicy allocator);

  // Resize the list.
  void Resize(int new_capacity, ZoneAllocationPolicy allocator);

  DISALLOW_COPY_AND_ASSIGN(CompressedZonePtrList);
};

// A zone splay tree.  The config type parameter encapsulates the
// different configurations of a concrete splay tree (see splay-tree.h).
// The tree itself and all its elements are allocated in the Zone.
template <typename Config>
class ZoneSplayTree final : public SplayTree<Config, ZoneAllocationPolicy> {
 public:
  explicit ZoneSplayTree(Zone* zone)
      : SplayTree<Config, ZoneAllocationPolicy>(ZoneAllocationPolicy(zone)) {}
  ~ZoneSplayTree() {
    // Reset the root to avoid unneeded iteration over all tree nodes
    // in the destructor.  For a zone-allocated tree, nodes will be
    // freed by the Zone.
    SplayTree<Config, ZoneAllocationPolicy>::ResetRoot();
  }

  void* operator new(size_t size, Zone* zone) { return zone->New(size); }
  void* operator new(size_t size, Zone* zone, size_t alignment) { return zone->New(size, alignment); }

  void operator delete(void* pointer) { UNREACHABLE(); }
  void operator delete(void* pointer, Zone* zone) { UNREACHABLE(); }
};

typedef base::PointerTemplateHashMapImpl<ZoneAllocationPolicy> ZoneHashMap;

typedef base::CustomMatcherTemplateHashMapImpl<ZoneAllocationPolicy>
    CustomMatcherZoneHashMap;

}  // namespace internal
}  // namespace v8

// The accidential pattern
//    new (zone) SomeObject()
// where SomeObject does not inherit from ZoneObject leads to nasty crashes.
// This triggers a compile-time error instead.
template <class T, typename = typename std::enable_if<std::is_convertible<
                       T, const v8::internal::Zone*>::value>::type>
void* operator new(size_t size, T zone, size_t alignment = v8::internal::Zone::kAlignmentInBytes) {
  static_assert(false && sizeof(T),
                "Placement new with a zone is only permitted for classes "
                "inheriting from ZoneObject");
  UNREACHABLE();
}

#endif  // V8_ZONE_ZONE_H_
