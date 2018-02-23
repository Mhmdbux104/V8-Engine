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

#if 0
// Note: These template methods can only be access through private field
// Decoder::trace_msg, and hence safe to put here.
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
#endif

void Decoder::TraceLine::Write(Buffer& buffer, const char* format,
                               va_list& va_args) {
  size_t remaining_len = Buffer::kMaxLen - buffer.len;
  Vector<char> remaining_msg_space(buffer.buf + buffer.len, remaining_len);
  int added_len = VSNPrintF(remaining_msg_space, format, va_args);
  buffer.len += added_len < 0 ? remaining_len : added_len;
  buffer.buf[buffer.len < Buffer::kMaxLen ? buffer.len : -1] = 0;
}

void Decoder::TraceLine::Write(Buffer& buffer, const char* format, ...) {
  va_list va_args;
  va_start(va_args, format);
  Write(buffer, format, va_args);
  va_end(va_args);
}

size_t Decoder::TraceLine::Flush(Buffer& buffer, size_t max_chars) {
  size_t chunk = buffer.len < max_chars ? buffer.len : max_chars;
  PrintF("%.*s", static_cast<int>(chunk), buffer.buf);
  buffer.len -= chunk;
  if (buffer.len > 0) {
    memmove(buffer.buf, buffer.buf + chunk, buffer.len);
  }
  return chunk;
}

void Decoder::TraceLine::MaybeWriteInstAddress() {
  if (inst_state_ != State::AtNewline) return;
  Write(instaddr_buf_, "%u", pc_offset());
  inst_state_ = State::InInstAddress;
}

void Decoder::TraceLine::MaybeWriteMessageAddress() {
  if (message_state_ != State::AtNewline) return;
  Write(messaddr_buf_, "%u", pc_offset());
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
        FlushFill(Flush(messaddr_buf_, kTraceAddressSize), kTraceAddressSize,
                  kTraceMessagePrefix);
        if (messaddr_buf_.len) more = true;
        Flush(message_buf_, kTraceMessageSize);
        if (message_buf_.len) more = true;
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
        FlushFill(Flush(instaddr_buf_, kTraceAddressSize), kTraceAddressSize,
                  first_line ? kTraceInstFirstPrefix : kTraceInstSuccPrefix);
        if (instaddr_buf_.len) more = true;
        FlushFill(Flush(inst_buf_, kTraceInstSize), kTraceInstSize,
                  kTraceControlPrefix);
        if (inst_buf_.len) more = true;
        FlushFill(Flush(control_buf_, kTraceControlSize), kTraceControlSize,
                  kTraceStackPrefix);
        if (control_buf_.len) more = true;
        Flush(stack_buf_, kTraceStackSize);
        if (stack_buf_.len) more = true;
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
  trace_msg.Write(trace_msg.message_buf_, format, va_args);
  va_end(va_args);
}

void Decoder::TracelnMessage(const char* format, ...) {
  trace_msg.MaybeWriteMessageAddress();
  if (format) {
    va_list va_args;
    va_start(va_args, format);
    trace_msg.Write(trace_msg.message_buf_, format, va_args);
    va_end(va_args);
  }
  trace_msg.FlushMessage();
}

void Decoder::TraceInst(const char* format, ...) {
  trace_msg.MaybeWriteInstAddress();
  va_list va_args;
  va_start(va_args, format);
  trace_msg.Write(trace_msg.inst_buf_, format, va_args);
  va_end(va_args);
}

void Decoder::TracelnInst(const char* format, ...) {
  trace_msg.MaybeWriteInstAddress();
  if (format) {
    va_list va_args;
    va_start(va_args, format);
    trace_msg.Write(trace_msg.inst_buf_, format, va_args);
    va_end(va_args);
  }
  trace_msg.FlushInstruction();
}

void Decoder::TraceControl(const char* format, ...) {
  trace_msg.MaybeWriteInstAddress();
  va_list va_args;
  va_start(va_args, format);
  trace_msg.Write(trace_msg.control_buf_, format, va_args);
  va_end(va_args);
}

void Decoder::TracelnControl(const char* format, ...) {
  trace_msg.MaybeWriteInstAddress();
  if (format) {
    va_list va_args;
    va_start(va_args, format);
    trace_msg.Write(trace_msg.control_buf_, format, va_args);
    va_end(va_args);
  }
  trace_msg.FlushInstruction();
}

void Decoder::TraceStack(const char* format, ...) {
  trace_msg.MaybeWriteInstAddress();
  va_list va_args;
  va_start(va_args, format);
  trace_msg.Write(trace_msg.stack_buf_, format, va_args);
  va_end(va_args);
}

void Decoder::TracelnStack(const char* format, ...) {
  trace_msg.MaybeWriteInstAddress();
  if (format) {
    va_list va_args;
    va_start(va_args, format);
    trace_msg.Write(trace_msg.stack_buf_, format, va_args);
    va_end(va_args);
  }
  trace_msg.FlushInstruction();
}

void Decoder::TraceMessagePrint(PrintFunction print) {
  trace_msg.message_buf_.len += print(
      Vector<char>(trace_msg.message_buf_.buf + trace_msg.message_buf_.len,
                   TraceLine::Buffer::kMaxLen - trace_msg.message_buf_.len));
}

void Decoder::TraceInstPrint(PrintFunction print) {
  trace_msg.inst_buf_.len +=
      print(Vector<char>(trace_msg.inst_buf_.buf + trace_msg.inst_buf_.len,
                         TraceLine::Buffer::kMaxLen - trace_msg.inst_buf_.len));
}

void Decoder::TraceControlPrint(PrintFunction print) {
  trace_msg.control_buf_.len += print(
      Vector<char>(trace_msg.control_buf_.buf + trace_msg.control_buf_.len,
                   TraceLine::Buffer::kMaxLen - trace_msg.control_buf_.len));
}

void Decoder::TraceStackPrint(PrintFunction print) {
  trace_msg.stack_buf_.len += print(
      Vector<char>(trace_msg.stack_buf_.buf + trace_msg.stack_buf_.len,
                   TraceLine::Buffer::kMaxLen - trace_msg.stack_buf_.len));
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
