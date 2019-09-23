// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/regexp/regexp-bytecode-peephole.h"

#include "src/execution/isolate.h"
#include "src/flags/flags.h"
#include "src/objects/fixed-array.h"
#include "src/objects/objects-inl.h"
#include "src/regexp/regexp-bytecodes.h"
#include "src/utils/memcopy.h"
#include "src/utils/utils.h"
#include "src/zone/zone-containers.h"
#include "src/zone/zone.h"

namespace v8 {
namespace internal {

namespace {

struct BytecodeArgument {
  int offset;
  int length;

  BytecodeArgument(int offset, int length) : offset(offset), length(length) {}
};

struct BytecodeArgumentMapping : BytecodeArgument {
  int new_length;

  BytecodeArgumentMapping(int offset, int length, int new_length)
      : BytecodeArgument(offset, length), new_length(new_length) {}
};

struct BytecodeArgumentCheck : BytecodeArgument {
  enum CheckType { kCheckAddress = 0, kCheckValue };
  CheckType type;
  int check_offset;
  int check_length;

  BytecodeArgumentCheck(int offset, int length, int check_offset)
      : BytecodeArgument(offset, length),
        type(kCheckAddress),
        check_offset(check_offset) {}
  BytecodeArgumentCheck(int offset, int length, int check_offset,
                        int check_length)
      : BytecodeArgument(offset, length),
        type(kCheckValue),
        check_offset(check_offset),
        check_length(check_length) {}
};

// Trie-Node for storing bytecode sequences we want to optimize.
class BytecodeSequenceNode {
 public:
  // Dummy bytecode used when we need to store/return a bytecode but its not a
  // valid bytecode in the current context.
  static constexpr int kDummyBytecode = -1;

  BytecodeSequenceNode(int bytecode, Zone* zone);
  // Adds a new node as child of the current node if it isn't a child already.
  BytecodeSequenceNode& FollowedBy(int bytecode);
  // Marks the end of a sequence and set optimized bytecode to replace all
  // bytecodes of the sequence with.
  BytecodeSequenceNode& ReplaceWith(int bytecode);
  // Maps arguments of bytecodes in the sequence to the optimized bytecode.
  // Order of invocation determines order of arguments in the optimized
  // bytecode.
  // Invoking this method is only allowed on nodes that mark the end of a valid
  // sequence (i.e. after ReplaceWith()).
  // offset_in_sequence: Zero-based offset of the referred bytecode within
  // the sequence (e.g. the bytecode passed to CreateSequence() has offset 0).
  // byte_offset: Zero-based offset to the argument within the bytecode (e.g.
  // the first argument that's not packed with the bytecode has offset 4).
  // length: Length of the argument.
  // new_length: Length of the argument in the new bytecode (= length if
  // omitted).
  BytecodeSequenceNode& MapArgument(int offset_in_sequence, int byte_offset,
                                    int length, int new_length = 0);
  // Adds a check to the sequence node making it only a valid sequence when the
  // argument of the current bytecode at the specified offset matches the offset
  // to check against. The offset to check against is given as relative offset
  // from the beginning of the sequence. (e.g. check_byte_offset 0 matches the
  // address of the first first bytecode in the sequence).
  BytecodeSequenceNode& IfArgumentEqualsAddr(int byte_offset, int length,
                                             int check_byte_offset);
  // Adds a check to the sequence node making it only a valid sequence when the
  // argument of the current bytecode at the specified offset matches the
  // argument of another bytecode in the sequence.
  // This is similar to IfArgumentEqualsAddr, except that this method matches
  // the values of both arguments.
  BytecodeSequenceNode& IfArgumentEquals(int byte_offset, int length,
                                         int other_offset_in_sequence,
                                         int other_byte_offset,
                                         int other_length);
  // Marks an argument as unused.
  // All arguments that are not mapped explicitly have to be marked as unused.
  BytecodeSequenceNode& IgnoreArgument(int offset_in_sequence, int byte_offset,
                                       int length);
  // Checks if the current node is valid for the sequence. I.e. all conditions
  // set by IfArgumentEqualsAddr and IfArgumentEquals are fulfilled by this node
  // for the actual bytecode sequence.
  bool CheckArguments(const byte* bytecode, int pc);
  // Returns wether this node marks the end of a valid sequence (i.e. can be
  // replaced with an optimized bytecode).
  inline bool IsSequence() const;
  // Returns the length of the sequence in bytes.
  inline int SequenceLength() const;
  // Returns the optimized bytecode for the node or kDummyBytecode if it is not
  // the end of a valid sequence.
  inline int OptimizedBytecode() const;
  // Returns a children of the current node matching the given bytecode or
  // nullptr if no such children is found.
  BytecodeSequenceNode* Find(int bytecode) const;
  // Returns number of arguments mapped to the current node.
  // Invoking this method is only allowed on nodes that mark the end of a valid
  // sequence (i.e. if IsSequence())
  inline size_t ArgumentSize() const;
  // Returns the argument-mapping of the argument at index.
  // Invoking this method is only allowed on nodes that mark the end of a valid
  // sequence (i.e. if IsSequence())
  inline BytecodeArgumentMapping ArgumentMapping(size_t index) const;
  // Returns an iterator to begin of ignored arguments.
  // Invoking this method is only allowed on nodes that mark the end of a valid
  // sequence (i.e. if IsSequence())
  inline ZoneLinkedList<BytecodeArgument>::iterator ArgumentIgnoredBegin()
      const;
  // Returns an iterator to end of ignored arguments.
  // Invoking this method is only allowed on nodes that mark the end of a valid
  // sequence (i.e. if IsSequence())
  inline ZoneLinkedList<BytecodeArgument>::iterator ArgumentIgnoredEnd() const;
  // Returns whether the current node has ignored argument or not.
  inline bool HasIgnoredArguments() const;

 private:
  // Returns a node in the sequence specified by its offset within the sequence.
  BytecodeSequenceNode& GetNodeByOffset(int offset_in_sequence);
  inline Zone* zone() const;

  int bytecode_;
  int bytecode_replacement_;
  int offset_in_sequence_;
  int start_offset_;
  BytecodeSequenceNode* parent_;
  ZoneUnorderedMap<int, BytecodeSequenceNode*> children_;
  ZoneVector<BytecodeArgumentMapping>* argument_mapping_;
  ZoneLinkedList<BytecodeArgumentCheck>* argument_check_;
  ZoneLinkedList<BytecodeArgument>* argument_ignored_;

  Zone* zone_;
};

class RegExpBytecodePeephole {
 public:
  RegExpBytecodePeephole(Zone* zone, size_t buffer_size,
                         ZoneMap<int, int>* label_positions,
                         ZoneMap<int, int>* jump_targets);

  // Parses bytecode and fills the internal buffer with the potentially
  // optimized bytecode. Returns true when optimizations were performed, false
  // otherwise.
  bool OptimizeBytecode(const byte* bytecode, int length);
  // Copies the internal bytecode buffer to another buffer. The caller is
  // responsible for allocating/freeing the memory.
  void CopyOptimizedBytecode(byte* to_address) const;
  inline int Length() const;

 private:
  // Sets up all sequences that are going to be used.
  void DefineStandardSequences();
  // Starts a new bytecode sequence.
  BytecodeSequenceNode& CreateSequence(int bytecode);
  // Checks for optimization candidates at pc and emits optimized bytecode to
  // the internal buffer. Returns the length of replaced bytecodes in bytes.
  int TryOptimizeSequence(const byte* bytecode, int pc);
  // Emits optimized bytecode to the internal buffer. pc points to the start of
  // the sequence in bytecode and node is the last BytecodeSequenceNode of
  // the matching sequence found.
  void EmitOptimization(int pc, const byte* bytecode,
                        const BytecodeSequenceNode& node);
  // Adds a relative label position fixup at pos.
  // Label position fixups are used to find offsets in the new bytecode that
  // contain jump targets.
  void AddLabelPositionFixup(int fixup, int pos);
  // Adds a relative jump target fixup at pos.
  // Jump target fixups are used to find offsets in the new bytecode that
  // can be jumped to.
  void AddJumpTargetFixup(int fixup, int pos);
  // Sets an absolute jump target fixup at pos.
  void SetJumpTargetFixup(int fixup, int pos);
  // Updates all jump targets in the new bytecode.
  void FixLabels();
  void GrowBuffer();
  template <typename T>
  void EmitValue(T value);
  void CopyRangeToOutput(const byte* orig_bytecode, int start, int length);
  void SetRange(byte value, int count);
  void EmitArgument(int pc, const byte* bytecode, BytecodeArgumentMapping arg);
  inline Zone* zone() const;

  static constexpr int kGrowByBytes = 64;

  ZoneVector<byte> optimized_bytecode_buffer_;
  int pc_;
  bool check_buffer_size_;
  BytecodeSequenceNode* sequences_;
  ZoneMap<int, int>* label_positions_;
  ZoneMap<int, int>* jump_targets_;
  ZoneMap<int, int> label_position_fixups_;
  ZoneMap<int, int> jump_target_fixups_;

  Zone* zone_;

  DISALLOW_IMPLICIT_CONSTRUCTORS(RegExpBytecodePeephole);
};

template <typename T>
T GetValue(const byte* buffer, int pos) {
  return *reinterpret_cast<const T*>(buffer + pos);
}

template <typename T>
T GetValue(const byte* buffer, int pos, unsigned mask) {
  return GetValue<T>(buffer, pos) & mask;
}

int32_t GetArgumentValue(const byte* bytecode, int offset, int length) {
  switch (length) {
    case 1:
      return GetValue<byte>(bytecode, offset);
      break;
    case 2:
      return GetValue<int16_t>(bytecode, offset);
      break;
    case 4:
      return GetValue<int32_t>(bytecode, offset);
      break;
    default:
      UNREACHABLE();
  }
}

BytecodeSequenceNode::BytecodeSequenceNode(int bytecode, Zone* zone)
    : bytecode_(bytecode),
      bytecode_replacement_(kDummyBytecode),
      offset_in_sequence_(0),
      start_offset_(0),
      parent_(nullptr),
      children_(ZoneUnorderedMap<int, BytecodeSequenceNode*>(zone)),
      argument_mapping_(new (zone->New(sizeof(*argument_check_)))
                            ZoneVector<BytecodeArgumentMapping>(zone)),
      argument_check_(new (zone->New(sizeof(*argument_check_)))
                          ZoneLinkedList<BytecodeArgumentCheck>(zone)),
      argument_ignored_(new (zone->New(sizeof(*argument_check_)))
                            ZoneLinkedList<BytecodeArgument>(zone)),
      zone_(zone) {}

BytecodeSequenceNode& BytecodeSequenceNode::FollowedBy(int bytecode) {
  DCHECK(0 <= bytecode && bytecode < kRegExpBytecodeCount);

  if (children_.find(bytecode) == children_.end()) {
    BytecodeSequenceNode* new_node =
        new (zone()->New(sizeof(BytecodeSequenceNode)))
            BytecodeSequenceNode(bytecode, zone());
    // If node is not the first in the sequence, set offsets and parent.
    if (bytecode_ != kDummyBytecode) {
      new_node->start_offset_ = start_offset_ + RegExpBytecodeLength(bytecode_);
      new_node->offset_in_sequence_ = offset_in_sequence_ + 1;
      new_node->parent_ = this;
    }
    children_[bytecode] = new_node;
  }

  return *children_[bytecode];
}

BytecodeSequenceNode& BytecodeSequenceNode::ReplaceWith(int bytecode) {
  DCHECK(0 <= bytecode && bytecode < kRegExpBytecodeCount);

  bytecode_replacement_ = bytecode;

  return *this;
}

BytecodeSequenceNode& BytecodeSequenceNode::MapArgument(int offset_in_sequence,
                                                        int byte_offset,
                                                        int length,
                                                        int new_length) {
  DCHECK(IsSequence());
  DCHECK_LE(offset_in_sequence, offset_in_sequence_);

  BytecodeSequenceNode& ref_node = GetNodeByOffset(offset_in_sequence);
  DCHECK_LT(byte_offset, RegExpBytecodeLength(ref_node.bytecode_));

  int absolute_offset = ref_node.start_offset_ + byte_offset;
  if (new_length == 0) new_length = length;

  argument_mapping_->push_back(
      BytecodeArgumentMapping{absolute_offset, length, new_length});

  return *this;
}

BytecodeSequenceNode& BytecodeSequenceNode::IfArgumentEqualsAddr(
    int byte_offset, int length, int check_offset) {
  DCHECK_LT(byte_offset, RegExpBytecodeLength(bytecode_));
  DCHECK(length == 1 || length == 2 || length == 4);

  int absolute_offset = start_offset_ + byte_offset;

  argument_check_->push_back(
      BytecodeArgumentCheck{absolute_offset, length, check_offset});

  return *this;
}

BytecodeSequenceNode& BytecodeSequenceNode::IfArgumentEquals(
    int byte_offset, int length, int other_offset_in_sequence,
    int other_byte_offset, int other_length) {
  DCHECK_LT(byte_offset, RegExpBytecodeLength(bytecode_));
  DCHECK_LE(other_offset_in_sequence, offset_in_sequence_);
  DCHECK_EQ(length, other_length);

  BytecodeSequenceNode& ref_node = GetNodeByOffset(other_offset_in_sequence);
  DCHECK_LT(other_byte_offset, RegExpBytecodeLength(ref_node.bytecode_));

  int absolute_offset = start_offset_ + byte_offset;
  int other_absolute_offset = ref_node.start_offset_ + other_byte_offset;

  argument_check_->push_back(BytecodeArgumentCheck{
      absolute_offset, length, other_absolute_offset, other_length});

  return *this;
}

BytecodeSequenceNode& BytecodeSequenceNode::IgnoreArgument(
    int offset_in_sequence, int byte_offset, int length) {
  DCHECK(IsSequence());
  DCHECK_LE(offset_in_sequence, offset_in_sequence_);

  BytecodeSequenceNode& ref_node = GetNodeByOffset(offset_in_sequence);
  DCHECK_LT(byte_offset, RegExpBytecodeLength(ref_node.bytecode_));

  int absolute_offset = ref_node.start_offset_ + byte_offset;

  argument_ignored_->push_back(BytecodeArgument{absolute_offset, length});

  return *this;
}

bool BytecodeSequenceNode::CheckArguments(const byte* bytecode, int pc) {
  bool is_valid = true;
  for (auto check_iter = argument_check_->begin();
       check_iter != argument_check_->end() && is_valid; check_iter++) {
    auto value =
        GetArgumentValue(bytecode, pc + check_iter->offset, check_iter->length);
    if (check_iter->type == BytecodeArgumentCheck::kCheckAddress) {
      is_valid &= value == pc + check_iter->check_offset;
    } else if (check_iter->type == BytecodeArgumentCheck::kCheckValue) {
      auto other_value = GetArgumentValue(
          bytecode, pc + check_iter->check_offset, check_iter->check_length);
      is_valid &= value == other_value;
    } else {
      UNREACHABLE();
    }
  }
  return is_valid;
}

bool BytecodeSequenceNode::IsSequence() const {
  return bytecode_replacement_ != kDummyBytecode;
}

int BytecodeSequenceNode::SequenceLength() const {
  return start_offset_ + RegExpBytecodeLength(bytecode_);
}

int BytecodeSequenceNode::OptimizedBytecode() const {
  return bytecode_replacement_;
}

BytecodeSequenceNode* BytecodeSequenceNode::Find(int bytecode) const {
  auto found = children_.find(bytecode);
  if (found == children_.end()) return nullptr;
  return found->second;
}

size_t BytecodeSequenceNode::ArgumentSize() const {
  DCHECK(IsSequence());
  return argument_mapping_->size();
}

BytecodeArgumentMapping BytecodeSequenceNode::ArgumentMapping(
    size_t index) const {
  DCHECK(IsSequence());
  DCHECK(argument_mapping_ != nullptr);
  DCHECK_GE(index, 0);
  DCHECK_LT(index, argument_mapping_->size());

  return argument_mapping_->at(index);
}

ZoneLinkedList<BytecodeArgument>::iterator
BytecodeSequenceNode::ArgumentIgnoredBegin() const {
  DCHECK(IsSequence());
  DCHECK(argument_ignored_ != nullptr);
  return argument_ignored_->begin();
}

ZoneLinkedList<BytecodeArgument>::iterator
BytecodeSequenceNode::ArgumentIgnoredEnd() const {
  DCHECK(IsSequence());
  DCHECK(argument_ignored_ != nullptr);
  return argument_ignored_->end();
}

bool BytecodeSequenceNode::HasIgnoredArguments() const {
  return argument_ignored_ != nullptr;
}

BytecodeSequenceNode& BytecodeSequenceNode::GetNodeByOffset(
    int offset_in_sequence) {
  DCHECK_LE(offset_in_sequence, offset_in_sequence_);

  if (offset_in_sequence < offset_in_sequence_) {
    DCHECK(parent_ != nullptr);
    return parent_->GetNodeByOffset(offset_in_sequence);
  } else {
    return *this;
  }
}

Zone* BytecodeSequenceNode::zone() const { return zone_; }

RegExpBytecodePeephole::RegExpBytecodePeephole(
    Zone* zone, size_t buffer_size, ZoneMap<int, int>* label_positions,
    ZoneMap<int, int>* jump_targets)
    : optimized_bytecode_buffer_(buffer_size, zone),
      pc_(0),
      check_buffer_size_(false),
      sequences_(new (zone->New(sizeof(*sequences_))) BytecodeSequenceNode(
          BytecodeSequenceNode::kDummyBytecode, zone)),
      label_positions_(label_positions),
      jump_targets_(jump_targets),
      label_position_fixups_(zone),
      jump_target_fixups_(zone),
      zone_(zone) {
  DefineStandardSequences();
}

void RegExpBytecodePeephole::DefineStandardSequences() {
  CreateSequence(BC_LOAD_CURRENT_CHAR)
      .FollowedBy(BC_CHECK_BIT_IN_TABLE)
      .FollowedBy(BC_ADVANCE_CP_AND_GOTO)
      .IfArgumentEqualsAddr(4, 4, 0)
      .ReplaceWith(BC_SKIP_UNTIL_BIT_IN_TABLE)
      .MapArgument(0, 1, 3)      // load offset
      .MapArgument(2, 1, 3, 4)   // advance by
      .MapArgument(1, 8, 16)     // bit table
      .MapArgument(1, 4, 4)      // goto when match
      .MapArgument(0, 4, 4)      // goto on failure
      .IgnoreArgument(2, 4, 4);  // loop jump

  CreateSequence(BC_CHECK_CURRENT_POSITION)
      .FollowedBy(BC_LOAD_CURRENT_CHAR_UNCHECKED)
      .FollowedBy(BC_CHECK_CHAR)
      .FollowedBy(BC_ADVANCE_CP_AND_GOTO)
      .IfArgumentEqualsAddr(4, 4, 0)
      .ReplaceWith(BC_SKIP_UNTIL_CHAR_POS_CHECKED)
      .MapArgument(1, 1, 3)      // load offset
      .MapArgument(3, 1, 3, 2)   // advance_by
      .MapArgument(2, 1, 3, 2)   // c
      .MapArgument(0, 1, 3, 4)   // eats at least
      .MapArgument(2, 4, 4)      // goto when match
      .MapArgument(0, 4, 4)      // goto on failure
      .IgnoreArgument(3, 4, 4);  // loop jump

  CreateSequence(BC_CHECK_CURRENT_POSITION)
      .FollowedBy(BC_LOAD_CURRENT_CHAR_UNCHECKED)
      .FollowedBy(BC_AND_CHECK_CHAR)
      .FollowedBy(BC_ADVANCE_CP_AND_GOTO)
      .IfArgumentEqualsAddr(4, 4, 0)
      .ReplaceWith(BC_SKIP_UNTIL_CHAR_AND)
      .MapArgument(1, 1, 3)      // load offset
      .MapArgument(3, 1, 3, 2)   // advance_by
      .MapArgument(2, 1, 3, 2)   // c
      .MapArgument(2, 4, 4)      // mask
      .MapArgument(0, 1, 3, 4)   // eats at least
      .MapArgument(2, 8, 4)      // goto when match
      .MapArgument(0, 4, 4)      // goto on failure
      .IgnoreArgument(3, 4, 4);  // loop jump

  // TODO(pthier): It might make sense for short sequences like this one to only
  // optimize them if the resulting optimization is not longer than the current
  // one. This could be the case if there are jumps inside the sequence and we
  // have to replicate parts of the sequence. A method to mark such sequences
  // might be useful.
  CreateSequence(BC_LOAD_CURRENT_CHAR)
      .FollowedBy(BC_CHECK_CHAR)
      .FollowedBy(BC_ADVANCE_CP_AND_GOTO)
      .IfArgumentEqualsAddr(4, 4, 0)
      .ReplaceWith(BC_SKIP_UNTIL_CHAR)
      .MapArgument(0, 1, 3)      // load offset
      .MapArgument(2, 1, 3, 2)   // advance by
      .MapArgument(1, 1, 3, 2)   // character
      .MapArgument(1, 4, 4)      // goto when match
      .MapArgument(0, 4, 4)      // goto on failure
      .IgnoreArgument(2, 4, 4);  // loop jump

  CreateSequence(BC_LOAD_CURRENT_CHAR)
      .FollowedBy(BC_CHECK_CHAR)
      .FollowedBy(BC_CHECK_CHAR)
      .IfArgumentEquals(4, 4, 1, 4, 4)
      .FollowedBy(BC_ADVANCE_CP_AND_GOTO)
      .IfArgumentEqualsAddr(4, 4, 0)
      .ReplaceWith(BC_SKIP_UNTIL_CHAR_OR_CHAR)
      .MapArgument(0, 1, 3)      // load offset
      .MapArgument(3, 1, 3, 4)   // advance by
      .MapArgument(1, 1, 3, 2)   // character 1
      .MapArgument(2, 1, 3, 2)   // character 2
      .MapArgument(1, 4, 4)      // goto when match
      .MapArgument(0, 4, 4)      // goto on failure
      .IgnoreArgument(2, 4, 4)   // goto when match 2
      .IgnoreArgument(3, 4, 4);  // loop jump

  CreateSequence(BC_LOAD_CURRENT_CHAR)
      .FollowedBy(BC_CHECK_GT)
      .IfArgumentEqualsAddr(4, 4, 56)
      .FollowedBy(BC_CHECK_BIT_IN_TABLE)
      .IfArgumentEqualsAddr(4, 4, 48)
      .FollowedBy(BC_GOTO)
      .IfArgumentEquals(4, 4, 1, 4, 4)
      .FollowedBy(BC_ADVANCE_CP_AND_GOTO)
      .IfArgumentEqualsAddr(4, 4, 0)
      .ReplaceWith(BC_SKIP_UNTIL_GT_OR_NOT_BIT_IN_TABLE)
      .MapArgument(0, 1, 3)      // load offset
      .MapArgument(4, 1, 3, 2)   // advance by
      .MapArgument(1, 1, 3, 2)   // character
      .MapArgument(2, 8, 16)     // bit table
      .MapArgument(1, 4, 4)      // goto when match
      .MapArgument(0, 4, 4)      // goto on failure
      .IgnoreArgument(2, 4, 4)   // indirect loop jump
      .IgnoreArgument(3, 4, 4)   // jump out of loop
      .IgnoreArgument(4, 4, 4);  // loop jump
}

bool RegExpBytecodePeephole::OptimizeBytecode(const byte* bytecode,
                                              int length) {
  int old_pc = 0;
  bool did_optimize = false;

  // Sentinel fixups at begin of bytecode so we don't have to check for end of
  // iterator inside the fixup loop.
  AddLabelPositionFixup(0, -1);
  AddJumpTargetFixup(0, -1);

  while (old_pc < length) {
    int bc = bytecode[old_pc];

    int replaced_len = TryOptimizeSequence(bytecode, old_pc);
    if (replaced_len > 0) {
      old_pc += replaced_len;
      did_optimize = true;
    } else {
      int bc_len = RegExpBytecodeLength(bc);
      CopyRangeToOutput(bytecode, old_pc, bc_len);
      old_pc += bc_len;
    }
  }

  if (did_optimize) {
    // Sentinel fixups at end of (old) bytecode so we don't have to check for
    // end of iterator inside the fixup loop.
    AddLabelPositionFixup(0, length);
    AddJumpTargetFixup(0, length);

    FixLabels();
  }

  return did_optimize;
}

void RegExpBytecodePeephole::CopyOptimizedBytecode(byte* to_address) const {
  MemCopy(to_address, &(*optimized_bytecode_buffer_.begin()), Length());
}

int RegExpBytecodePeephole::Length() const { return pc_; }

BytecodeSequenceNode& RegExpBytecodePeephole::CreateSequence(int bytecode) {
  DCHECK(sequences_ != nullptr);
  DCHECK(0 <= bytecode && bytecode < kRegExpBytecodeCount);

  return sequences_->FollowedBy(bytecode);
}

int RegExpBytecodePeephole::TryOptimizeSequence(const byte* bytecode, int pc) {
  BytecodeSequenceNode* seq_node = sequences_;
  BytecodeSequenceNode* valid_seq_end = nullptr;

  int sequence_start = pc;

  // Check for the longest valid sequence matching any of the pre-defined
  // sequences in the Trie data structure.
  while ((seq_node = seq_node->Find(bytecode[pc]))) {
    if (!seq_node->CheckArguments(bytecode, sequence_start)) {
      break;
    }
    if (seq_node->IsSequence()) {
      valid_seq_end = seq_node;
    }
    pc += RegExpBytecodeLength(bytecode[pc]);
  }

  if (valid_seq_end) {
    EmitOptimization(sequence_start, bytecode, *valid_seq_end);
    return valid_seq_end->SequenceLength();
  }

  return 0;
}

void RegExpBytecodePeephole::EmitOptimization(
    int pc, const byte* bytecode, const BytecodeSequenceNode& node) {
#ifdef DEBUG
  int optimized_start_pc = pc_;
#endif
  // Labels that are mapped or marked as unused will be deleted at the end of
  // this method. We don't delete them immediately as we might need the
  // information when we have to preserve bytecodes at the end.
  ZoneLinkedList<int> delete_labels = ZoneLinkedList<int>(zone());

  uint32_t bc = node.OptimizedBytecode();
  EmitValue(bc);

  for (size_t arg = 0; arg < node.ArgumentSize(); arg++) {
    BytecodeArgumentMapping arg_map = node.ArgumentMapping(arg);
    int arg_pos = pc + arg_map.offset;
    // If we map any label we mark the old position for deletion and insert the
    // new position.
    // We can use the fact that labels are always aligned and set LSB to 1 for
    // the new offset for mapped labels. This way we don't delete labels at
    // the new offset if they are also mapped from an old offset.
    auto label = label_positions_->find(arg_pos);
    if (label != label_positions_->end()) {
      label_positions_->emplace(Length() | 1, label->second);
      delete_labels.push_back(label->first);
      auto label_target = jump_targets_->find(label->second);
      DCHECK(label_target != jump_targets_->end());
      --label_target->second;
    }
    // TODO(pthier): DCHECK that mapped arguments are never labels to jump
    // targets inside the sequence.
    EmitArgument(pc, bytecode, arg_map);
  }
  DCHECK_EQ(
      pc_, optimized_start_pc + RegExpBytecodeLength(node.OptimizedBytecode()));

  // Remove labels from arguments we ignore.
  if (node.HasIgnoredArguments()) {
    for (auto ignored_arg = node.ArgumentIgnoredBegin();
         ignored_arg != node.ArgumentIgnoredEnd(); ignored_arg++) {
      auto label = label_positions_->find(pc + ignored_arg->offset);
      if (label != label_positions_->end()) {
        delete_labels.push_back(label->first);
        auto label_target = jump_targets_->find(label->second);
        DCHECK(label_target != jump_targets_->end());
        --label_target->second;
      }
    }
  }

  int fixup_length = RegExpBytecodeLength(bc) - node.SequenceLength();

  // Check if there are any jumps inside the old sequence.
  // If so we have to keep the bytecodes that are jumped to around.
  auto candidate = jump_targets_->upper_bound(pc);
  // Jump targets used only from labels inside the sequence will be ignored.
  while (candidate != jump_targets_->end() && candidate->second == 0) {
    candidate++;
  }

  int preserve_from = pc + node.SequenceLength();
  if (candidate != jump_targets_->end() &&
      candidate->first < pc + node.SequenceLength()) {
    preserve_from = candidate->first;
    // Check if any label in the sequence we are preserving has a jump target
    // inside the optimized sequence before the current position we want to
    // preserve. If so we have to preserve all bytecodes starting at this jump
    // target.
    for (auto label_inside = label_positions_->lower_bound(preserve_from);
         label_inside != label_positions_->end() &&
         label_inside->first < pc + node.SequenceLength();
         ++label_inside) {
      if (label_inside->second > pc && label_inside->second < preserve_from) {
        preserve_from = label_inside->second;
      }
    }

    // We preserve everything to the end of the sequence. This is conservative
    // since it would be enough to preserve all bytecudes up to an unconditional
    // jump.
    int preserve_length = pc + node.SequenceLength() - preserve_from;
    fixup_length += preserve_length;
    if (fixup_length > 0) {
      check_buffer_size_ = true;
    }
    // Labels after the start of the preserved sequence need fixup.
    AddLabelPositionFixup(fixup_length,
                          pc + node.SequenceLength() - preserve_length);
    // All jump targets after the start of the optimized sequence need to be
    // fixed relative to the length of the optimized sequence including
    // bytecodes we preserved.
    AddJumpTargetFixup(fixup_length, pc + 1);
    // Jumps to the sequence we preserved need absolute fixup as they could
    // occur before or after the sequence.
    SetJumpTargetFixup(pc_ - preserve_from, preserve_from);
    CopyRangeToOutput(bytecode, preserve_from, preserve_length);
  } else {
    AddJumpTargetFixup(fixup_length, pc + 1);
    // Labels after the end of the old sequence need fixup.
    AddLabelPositionFixup(fixup_length, pc + node.SequenceLength());
  }

  // Delete labels we definitely don't need anymore
  for (int del : delete_labels) {
    if (del < preserve_from) {
      label_positions_->erase(del);
    }
  }
}

void RegExpBytecodePeephole::AddLabelPositionFixup(int fixup, int pos) {
  auto previous_fixup = label_position_fixups_.lower_bound(pos);
  if (previous_fixup != label_position_fixups_.begin())
    fixup += (--previous_fixup)->second;

  label_position_fixups_[pos] = fixup;
}

void RegExpBytecodePeephole::AddJumpTargetFixup(int fixup, int pos) {
  auto previous_fixup = jump_target_fixups_.lower_bound(pos);
  if (previous_fixup != jump_target_fixups_.begin())
    fixup += (--previous_fixup)->second;

  jump_target_fixups_[pos] = fixup;
}

void RegExpBytecodePeephole::SetJumpTargetFixup(int fixup, int pos) {
  int last_fixup = jump_target_fixups_.rbegin()->second;
  jump_target_fixups_.emplace(pos, fixup);
  jump_target_fixups_.emplace(pos + 1, last_fixup);
}

void RegExpBytecodePeephole::FixLabels() {
  int position_fixup = 0;
  // Next position where fixup changes.
  auto next_position_fixup = label_position_fixups_.lower_bound(0);
  for (auto l = label_positions_->begin(); l != label_positions_->end(); l++) {
    while (l->first >= next_position_fixup->first) {
      position_fixup = next_position_fixup->second;
      next_position_fixup++;
    }
    // We use LSB of the label to indicate wether its position refers to the new
    // buffer (LSB set) or the old buffer (LSB not set). We don't need position
    // fixups for labels in the new buffer.
    int label_pos =
        ((l->first) & 1) == 0 ? l->first + position_fixup : l->first ^ 1;
    uint32_t old_jump =
        GetValue<uint32_t>(&(*optimized_bytecode_buffer_.begin()), label_pos);
    uint32_t fixed_jump =
        old_jump + (--jump_target_fixups_.upper_bound(old_jump))->second;
    DCHECK_LT(fixed_jump, Length());
#ifdef DEBUG
    // TODO(pthier): This check could be better if we track the bytecodes
    // actually used and check if we jump to one of them.
    byte jump_bc = optimized_bytecode_buffer_[fixed_jump];
    DCHECK_GT(jump_bc, 0);
    DCHECK_LT(jump_bc, kRegExpBytecodeCount);
#endif

    if (old_jump != fixed_jump) {
      *reinterpret_cast<uint32_t*>(&(*optimized_bytecode_buffer_.begin()) +
                                   label_pos) = fixed_jump;
    }
  }
}

void RegExpBytecodePeephole::GrowBuffer() {
  optimized_bytecode_buffer_.reserve(
      optimized_bytecode_buffer_.capacity() +
      Min((size_t)kGrowByBytes, optimized_bytecode_buffer_.capacity()));
}

template <typename T>
void RegExpBytecodePeephole::EmitValue(T value) {
  if (V8_UNLIKELY(check_buffer_size_ &&
                  (size_t)pc_ + sizeof(T) >=
                      (size_t)optimized_bytecode_buffer_.capacity())) {
    GrowBuffer();
  }
  *reinterpret_cast<T*>(&(*optimized_bytecode_buffer_.begin()) + pc_) = value;
  pc_ += sizeof(T);
}

void RegExpBytecodePeephole::CopyRangeToOutput(const byte* orig_bytecode,
                                               int start, int length) {
  if (V8_UNLIKELY(check_buffer_size_ &&
                  (size_t)pc_ + length >=
                      optimized_bytecode_buffer_.capacity())) {
    GrowBuffer();
  }
  MemCopy(&(*optimized_bytecode_buffer_.begin()) + pc_, orig_bytecode + start,
          length);
  pc_ += length;
}

void RegExpBytecodePeephole::SetRange(byte value, int count) {
  if (V8_UNLIKELY(check_buffer_size_ &&
                  (size_t)pc_ + count >=
                      optimized_bytecode_buffer_.capacity())) {
    GrowBuffer();
  }
  for (int byte_pos = 0; byte_pos < count; byte_pos++) {
    optimized_bytecode_buffer_[pc_++] = value;
  }
}

void RegExpBytecodePeephole::EmitArgument(int pc, const byte* bytecode,
                                          BytecodeArgumentMapping arg) {
  int arg_pos = pc + arg.offset;
  switch (arg.length) {
    case 1:
      DCHECK_EQ(arg.new_length, arg.length);
      EmitValue(GetValue<byte>(bytecode, arg_pos));
      break;
    case 2:
      DCHECK_EQ(arg.new_length, arg.length);
      EmitValue(GetValue<uint16_t>(bytecode, arg_pos));
      break;
    case 3: {
      uint32_t val = GetValue<uint32_t>(bytecode, arg_pos, 0xFFFFFF);
      switch (arg.new_length) {
        case 2:
          EmitValue<uint16_t>(val);
          break;
        case 3: {
          // Pack with previously emitted value.
          auto prev_val =
              GetValue<int32_t>(&(*optimized_bytecode_buffer_.begin()),
                                Length() - sizeof(uint32_t));
          DCHECK_EQ(prev_val & 0xFFFFFF00, 0);
          pc_ -= sizeof(uint32_t);
          EmitValue<uint32_t>((val << 8) | (prev_val & 0xFF));
          break;
        }
        case 4:
          EmitValue<uint32_t>(val);
          break;
      }
      break;
    }
    case 4:
      DCHECK_EQ(arg.new_length, arg.length);
      EmitValue(GetValue<uint32_t>(bytecode, arg_pos));
      break;
    case 8:
      DCHECK_EQ(arg.new_length, arg.length);
      EmitValue(GetValue<uint64_t>(bytecode, arg_pos));
      break;
    default:
      CopyRangeToOutput(bytecode, arg_pos, Min(arg.length, arg.new_length));
      if (arg.length < arg.new_length) {
        SetRange(0x00, arg.new_length - arg.length);
      }
      break;
  }
}

Zone* RegExpBytecodePeephole::zone() const { return zone_; }

}  // namespace

// static
Handle<ByteArray> RegExpBytecodePeepholeOptimization::OptimizeBytecode(
    Isolate* isolate, Zone* zone, Handle<String> source, const byte* bytecode,
    int length, ZoneMap<int, int>* label_positions,
    ZoneMap<int, int>* jump_targets) {
  RegExpBytecodePeephole peephole(zone, length, label_positions, jump_targets);
#ifdef DEBUG
  bool did_optimize = peephole.OptimizeBytecode(bytecode, length);
#else
  peephole.OptimizeBytecode(bytecode, length);
#endif
  Handle<ByteArray> array = isolate->factory()->NewByteArray(peephole.Length());
  peephole.CopyOptimizedBytecode(array->GetDataStartAddress());

#ifdef DEBUG
  if (did_optimize && FLAG_trace_regexp_peephole_optimization) {
    PrintF("Original Bytecode:\n");
    RegExpBytecodeDisassemble(bytecode, length, source->ToCString().get());
    PrintF("Optimized Bytecode:\n");
    RegExpBytecodeDisassemble(array->GetDataStartAddress(), peephole.Length(),
                              source->ToCString().get());
  }
#endif

  return array;
}

}  // namespace internal
}  // namespace v8
