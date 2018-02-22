// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/decoder.h"

namespace v8 {
namespace internal {
namespace wasm {

namespace {

static constexpr int kTraceAddressSize = 8;
static constexpr const char* kTraceAddressPrefix = "  ";

static constexpr int kTraceMessageSize = 72;
static constexpr const char* kTraceMessagePrefix = " ";

static constexpr int kTraceInstSize = 25;
static constexpr const char* kTraceInstFirstPrefix = " #";
static constexpr const char* kTraceInstSuccPrefix = "  ";

static constexpr int kTraceControlSize = 18;
static constexpr const char* kTraceControlPrefix = " | ";

static constexpr int kTraceStackSize = 60;
static constexpr const char* kTraceStackPrefix = " | ";

void FlushFill(size_t cur_column, size_t fill_column, const char* separator) {
  while (cur_column++ < fill_column) PrintF(" ");
  PrintF("%s", separator);
}

}  // namespace

// Note: These template methods are private to class Decoder::TraceLine, and
// hence safe to put here.
template <size_t kMaxLen>
void Decoder::TraceLine::Buffer<kMaxLen>::Write(const char* format, ...) {
  va_list va_args;
  va_start(va_args, format);
  Write(format, va_args);
  va_end(va_args);
}

template <size_t kMaxLen>
void Decoder::TraceLine::Buffer<kMaxLen>::Write(const char* format,
                                                va_list& va_args) {
  size_t remaining_len = kMaxLen - len_;
  Vector<char> remaining_msg_space(buffer_ + len_, remaining_len);
  int added_len = VSNPrintF(remaining_msg_space, format, va_args);
  len_ += added_len < 0 ? remaining_len : added_len;
  buffer_[len_ < kMaxLen ? len_ : kMaxLen - 1] = 0;
}

template <size_t kMaxLen>
size_t Decoder::TraceLine::Buffer<kMaxLen>::Flush(size_t max_len) {
  size_t chunk = len_ < max_len ? len_ : max_len;
  PrintF("%.*s", static_cast<int>(chunk), buffer_);
  len_ -= chunk;
  if (len_ > 0) {
    memmove(buffer_, buffer_ + chunk, len_);
  }
  return chunk;
}

Decoder::TraceLine::Scope::Scope(Decoder* decoder, uint32_t buffer_offset,
                                 const char* pc_prefix)
    : trace_(decoder->trace_msg),
      old_buffer_offset_(buffer_offset),
      old_pc_prefix_(trace_.pc_prefix_) {
  trace_.buffer_offset_ = buffer_offset;
  trace_.pc_prefix_ = pc_prefix;
}

Decoder::TraceLine::Scope::~Scope() {
  trace_.buffer_offset_ = old_buffer_offset_;
  trace_.pc_prefix_ = old_pc_prefix_;
}

// TODO(kschimpf) move back to header.
Decoder::TraceLine::TraceLine(Decoder* decoder)
    : decoder_(decoder), buffer_offset_(decoder->buffer_offset_) {}

// TODO(kschimpf) move back to header.
Decoder::TraceLine::~TraceLine() {
  FlushMessage();
  FlushInstruction();
}

void Decoder::TraceLine::MaybeWriteInstAddress() {
  if (inst_state_ != State::AtNewline) return;
  instaddr_buf_.Write("%u", pc_offset());
  inst_state_ = State::InInstAddress;
}

void Decoder::TraceLine::MaybeWriteMessageAddress() {
  if (message_state_ != State::AtNewline) return;
  messaddr_buf_.Write("%u", pc_offset());
  message_state_ = State::InMessageAddress;
}

void Decoder::TraceLine::FlushMessage() {
  switch (message_state_) {
    case State::InMessageAddress:
    case State::InMessage: {
      bool more;
      bool first_line = true;
      do {
        more = false;
        PrintF("%s", kTraceAddressPrefix);
        if (first_line)
          PrintF("%s", pc_prefix_);
        else
          FlushFill(0, strlen(pc_prefix_), "");
        FlushFill(messaddr_buf_.Flush(kTraceAddressSize), kTraceAddressSize,
                  kTraceMessagePrefix);
        if (messaddr_buf_.len()) more = true;
        message_buf_.Flush(kTraceMessageSize);
        if (message_buf_.len()) more = true;
        PrintF("\n");
        first_line = false;
      } while (more);
      message_state_ = State::AtNewline;
      return;
    }
    default:
      return;
  }
}

void Decoder::TraceLine::FlushInstruction() {
  switch (inst_state_) {
    case State::InInstAddress:
    case State::InInst:
    case State::InControl:
    case State::InStack: {
      bool more;
      bool first_line = true;
      do {
        more = false;
        PrintF("%s", kTraceAddressPrefix);
        if (first_line)
          PrintF("%s", pc_prefix_);
        else
          FlushFill(0, strlen(pc_prefix_), "");
        FlushFill(instaddr_buf_.Flush(kTraceAddressSize), kTraceAddressSize,
                  first_line ? kTraceInstFirstPrefix : kTraceInstSuccPrefix);
        if (instaddr_buf_.len()) more = true;
        FlushFill(inst_buf_.Flush(kTraceInstSize), kTraceInstSize,
                  kTraceControlPrefix);
        if (inst_buf_.len()) more = true;
        FlushFill(control_buf_.Flush(kTraceControlSize), kTraceControlSize,
                  kTraceStackPrefix);
        if (control_buf_.len()) more = true;
        stack_buf_.Flush(kTraceStackSize);
        if (stack_buf_.len()) more = true;
        PrintF("\n");
        first_line = false;
      } while (more);
      inst_state_ = State::AtNewline;
      return;
    }
    default:
      return;
  }
}

void Decoder::Traceln() { PrintF("\n"); }

void Decoder::TraceMessage(const char* format, ...) {
  trace_msg.MaybeWriteMessageAddress();
  va_list va_args;
  va_start(va_args, format);
  trace_msg.message_buf_.Write(format, va_args);
  va_end(va_args);
}

void Decoder::TracelnMessage(const char* format, ...) {
  trace_msg.MaybeWriteMessageAddress();
  if (format) {
    va_list va_args;
    va_start(va_args, format);
    trace_msg.message_buf_.Write(format, va_args);
    va_end(va_args);
  }
  trace_msg.FlushMessage();
}

void Decoder::TraceInst(const char* format, ...) {
  trace_msg.MaybeWriteInstAddress();
  va_list va_args;
  va_start(va_args, format);
  trace_msg.inst_buf_.Write(format, va_args);
  va_end(va_args);
}

void Decoder::TracelnInst(const char* format, ...) {
  trace_msg.MaybeWriteInstAddress();
  if (format) {
    va_list va_args;
    va_start(va_args, format);
    trace_msg.inst_buf_.Write(format, va_args);
    va_end(va_args);
  }
  trace_msg.FlushInstruction();
}

void Decoder::TraceControl(const char* format, ...) {
  trace_msg.MaybeWriteInstAddress();
  va_list va_args;
  va_start(va_args, format);
  trace_msg.control_buf_.Write(format, va_args);
  va_end(va_args);
}

void Decoder::TracelnControl(const char* format, ...) {
  trace_msg.MaybeWriteInstAddress();
  if (format) {
    va_list va_args;
    va_start(va_args, format);
    trace_msg.control_buf_.Write(format, va_args);
    va_end(va_args);
  }
  trace_msg.FlushInstruction();
}

void Decoder::TraceStack(const char* format, ...) {
  trace_msg.MaybeWriteInstAddress();
  va_list va_args;
  va_start(va_args, format);
  trace_msg.stack_buf_.Write(format, va_args);
  va_end(va_args);
}

void Decoder::TracelnStack(const char* format, ...) {
  trace_msg.MaybeWriteInstAddress();
  if (format) {
    va_list va_args;
    va_start(va_args, format);
    trace_msg.stack_buf_.Write(format, va_args);
    va_end(va_args);
  }
  trace_msg.FlushInstruction();
}

void Decoder::TraceMessagePrint(PrintFunction print) {
  trace_msg.message_buf_.len_ += print(Vector<char>(
      trace_msg.message_buf_.buffer_ + trace_msg.message_buf_.len_,
      trace_msg.message_buf_.max_len() - trace_msg.message_buf_.len_));
}

void Decoder::TraceInstPrint(PrintFunction print) {
  trace_msg.inst_buf_.len_ += print(
      Vector<char>(trace_msg.inst_buf_.buffer_ + trace_msg.inst_buf_.len_,
                   trace_msg.inst_buf_.max_len() - trace_msg.inst_buf_.len_));
}

void Decoder::TraceControlPrint(PrintFunction print) {
  trace_msg.control_buf_.len_ += print(
      Vector<char>(trace_msg.control_buf_.buffer_ + trace_msg.control_buf_.len_,
                   trace_msg.control_buf_.len_ - trace_msg.control_buf_.len_));
}

void Decoder::TraceStackPrint(PrintFunction print) {
  trace_msg.stack_buf_.len_ += print(
      Vector<char>(trace_msg.stack_buf_.buffer_ + trace_msg.stack_buf_.len_,
                   trace_msg.stack_buf_.max_len() - trace_msg.stack_buf_.len_));
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
