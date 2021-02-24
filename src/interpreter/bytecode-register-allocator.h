// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_INTERPRETER_BYTECODE_REGISTER_ALLOCATOR_H_
#define V8_INTERPRETER_BYTECODE_REGISTER_ALLOCATOR_H_

#include "src/interpreter/bytecode-register.h"
#include "src/interpreter/bytecodes.h"
#include "src/zone/zone-containers.h"

namespace v8 {
namespace internal {
namespace interpreter {

// A class that allows the allocation of contiguous temporary registers.
class BytecodeRegisterAllocator final {
 public:
  // Enables observation of register allocation and free events.
  class Observer {
   public:
    virtual ~Observer() = default;
    virtual void RegisterAllocateEvent(Register reg) = 0;
    virtual void RegisterListAllocateEvent(RegisterList reg_list) = 0;
    virtual void RegisterListFreeEvent(RegisterList reg_list) = 0;
  };

  BytecodeRegisterAllocator(int num_locals, bool can_suspend)
      : reserved_temps_(TempsToReserve(num_locals, can_suspend)),
        next_low_register_index_(0),
        next_high_register_index_(num_locals + reserved_temps_),
        max_register_count_(num_locals + reserved_temps_),
        observer_(nullptr) {}
  ~BytecodeRegisterAllocator() = default;
  BytecodeRegisterAllocator(const BytecodeRegisterAllocator&) = delete;
  BytecodeRegisterAllocator& operator=(const BytecodeRegisterAllocator&) =
      delete;

  static int TempsToReserve(int num_locals, bool can_suspend) {
    // Suspendable functions (async and generators) would run the risk of
    // unnecessarily keeping alive values in the reserved temp registers, so
    // we don't reserve any temps for those functions.
    return (!can_suspend &&
            num_locals >= FLAG_ignition_temp_register_reservation_min_locals)
               ? FLAG_ignition_reserved_temp_registers
               : 0;
  }

  // Returns a new register.
  Register NewRegister(bool allow_low_temps = true) {
    int& index = (allow_low_temps && reserved_temps_ > next_low_register_index_)
                     ? next_low_register_index_
                     : next_high_register_index_;
    Register reg(index++);
    max_register_count_ = std::max(index, max_register_count_);
    if (observer_) {
      observer_->RegisterAllocateEvent(reg);
    }
    return reg;
  }

  Register RegisterForLocal(int index) const {
    return Register(index + reserved_temps_);
  }

  // Returns a consecutive list of |count| new registers.
  RegisterList NewRegisterList(int count) {
    int available_reserved_temps = reserved_temps_ - next_low_register_index_;
    int& start_index = available_reserved_temps >= count
                           ? next_low_register_index_
                           : next_high_register_index_;
    RegisterList reg_list(start_index, count, count);
    start_index += count;
    max_register_count_ = std::max(start_index, max_register_count_);
    if (observer_) {
      observer_->RegisterListAllocateEvent(reg_list);
    }
    return reg_list;
  }

  // Returns a growable register list, which can grow up to the specified
  // amount.
  RegisterList NewGrowableRegisterList(int max_count) {
    int available_reserved_temps = reserved_temps_ - next_low_register_index_;
    int start_index = available_reserved_temps >= max_count
                          ? next_low_register_index_
                          : next_high_register_index_;
    RegisterList reg_list(start_index, 0, max_count);
    return reg_list;
  }

  // Appends a new register to |reg_list| increasing it's count by one and
  // returning the register added.
  //
  // Note: no other new registers must be currently allocated since the register
  // list was originally allocated.
  Register GrowRegisterList(RegisterList* reg_list) {
    reg_list->IncrementRegisterCount();
    bool using_reserved_temps =
        reg_list->last_register().index() < reserved_temps_;
    Register reg(NewRegister(using_reserved_temps));
    // If the following CHECK fails then a register was allocated (and not
    // freed) between the creation of the RegisterList and this call to add a
    // Register.
    CHECK_EQ(reg.index(), reg_list->last_register().index());
    return reg;
  }

  // Release all registers above the given indices, for the low and high blocks
  // of temporary registers.
  void ReleaseRegisters(int low_register_index, int high_register_index) {
    int count = next_low_register_index_ - low_register_index;
    next_low_register_index_ = low_register_index;
    if (observer_) {
      observer_->RegisterListFreeEvent(
          RegisterList(low_register_index, count, count));
    }
    count = next_high_register_index_ - high_register_index;
    next_high_register_index_ = high_register_index;
    if (observer_) {
      observer_->RegisterListFreeEvent(
          RegisterList(high_register_index, count, count));
    }
  }

  // Returns true if the register |reg| is a live register.
  bool RegisterIsLive(Register reg) const {
    DCHECK_GE(reg.index(), 0);  // Only valid for locals, not arguments.
    return reg.index() < reserved_temps_
               ? reg.index() < next_low_register_index_
               : reg.index() < next_high_register_index_;
  }

  // Returns a register list for all currently live registers.
  RegisterList AllLiveRegisters() const {
    // This is used to save the current state in generator functions.
    // Saving reserved temporaries could cause leaks, so we don't reserve any
    // low registers for temporaries in async or generator functions.
    DCHECK_EQ(reserved_temps_, 0);
    return RegisterList(0, next_high_register_index(),
                        next_high_register_index());
  }

  void set_observer(Observer* observer) { observer_ = observer; }

  int reserved_temps() const { return reserved_temps_; }
  int next_low_register_index() const { return next_low_register_index_; }
  int next_high_register_index() const { return next_high_register_index_; }
  int maximum_register_count() const { return max_register_count_; }

 private:
  int reserved_temps_;
  int next_low_register_index_;
  int next_high_register_index_;
  int max_register_count_;
  Observer* observer_;
};

}  // namespace interpreter
}  // namespace internal
}  // namespace v8


#endif  // V8_INTERPRETER_BYTECODE_REGISTER_ALLOCATOR_H_
