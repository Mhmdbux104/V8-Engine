// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include <iomanip>

#include "src/assembler-inl.h"
#include "src/code-comments.h"

namespace v8 {
namespace internal {

namespace {
static constexpr uint8_t kOffsetToPCOffset = 0;
static constexpr uint8_t kOffsetToCommentSize = kOffsetToPCOffset + sizeof(int);
static constexpr uint8_t kOffsetToCommentString =
    kOffsetToCommentSize + kUInt32Size;
static uint32_t GetPCOffset(Address entry) {
  return *reinterpret_cast<uint32_t*>(entry + kOffsetToPCOffset);
}
static uint32_t GetCommentSize(Address entry) {
  return *reinterpret_cast<uint32_t*>(entry + kOffsetToCommentSize);
}
static const char* GetComment(Address entry) {
  return reinterpret_cast<const char*>(entry + kOffsetToCommentString);
}
static uint32_t GetEntrySize(Address entry) {
  return kOffsetToCommentString + GetCommentSize(entry);
}
}  // namespace

uint32_t CodeCommentEntry::comment_length() const {
  return static_cast<uint32_t>(comment.size() + 1);
}

uint32_t CodeCommentEntry::size() const {
  return kOffsetToCommentSize + comment_length();
}

CodeCommentsIterator::CodeCommentsIterator(Address code_comments_start)
    : code_comments_start_(code_comments_start),
      current_entry_(code_comments_start + kUInt32Size) {}

uint32_t CodeCommentsIterator::size() const {
  return code_comments_start_
             ? *reinterpret_cast<uint32_t*>(code_comments_start_)
             : 0;
}

const char* CodeCommentsIterator::GetComment() const {
  return i::GetComment(current_entry_);
}

uint32_t CodeCommentsIterator::GetCommentSize() const {
  return i::GetCommentSize(current_entry_);
}

uint32_t CodeCommentsIterator::GetPCOffset() const {
  return i::GetPCOffset(current_entry_);
}

void CodeCommentsIterator::Next() {
  current_entry_ += GetEntrySize(current_entry_);
}

bool CodeCommentsIterator::HasCurrent() const {
  return current_entry_ < code_comments_start_ + size();
}

void CodeCommentsWriter::Emit(Assembler* assm) {
  assm->dd(static_cast<uint32_t>(byte_count_));
  for (auto i = comments_.begin(); i != comments_.end(); ++i) {
    assm->dd(i->pc_offset);
    assm->dd(i->comment_length());
    for (char c : i->comment) {
      EnsureSpace ensure_space(assm);
      assm->db(c);
    }
    assm->db('\0');
  }
}

void CodeCommentsWriter::Add(int pc_offset, std::string comment) {
  CodeCommentEntry entry = {pc_offset, std::move(comment)};
  byte_count_ += entry.size();
  comments_.push_back(std::move(entry));
}

size_t CodeCommentsWriter::entries() const { return comments_.size(); }

void PrintCodeCommentsSection(std::ostream& out, Address code_comments_start) {
  CodeCommentsIterator it(code_comments_start);
  out << "CodeComments (size = " << it.size() << ")\n";
  if (it.HasCurrent()) {
    out << std::setw(6) << "pc" << std::setw(6) << "len"
        << " comment\n";
  }
  for (; it.HasCurrent(); it.Next()) {
    out << std::hex << std::setw(6) << it.GetPCOffset() << std::dec
        << std::setw(6) << it.GetCommentSize() << " (" << it.GetComment()
        << ")\n";
  }
}

}  // namespace internal
}  // namespace v8
