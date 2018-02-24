// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#include "src/wasm/decoder.h"

namespace v8 {
namespace internal {
namespace wasm {

namespace {

static constexpr size_t kTraceAddressSize = 8;
static constexpr size_t kTraceAddressOverflowSize = 4 * kTraceAddressSize;
static constexpr const char* kTraceAddressPrefix = "  ";

static constexpr size_t kTraceMessageSize = 72;
static constexpr size_t kTraceMessageOverflowSize = 5 * kTraceMessageSize;
static constexpr const char* kTraceMessagePrefix = " ";

static constexpr size_t kTraceInstSize = 24;
static constexpr size_t kTraceInstOverflowSize = 8 * kTraceInstSize;
static constexpr const char* kTraceInstFirstPrefix = " #";
static constexpr const char* kTraceInstSuccPrefix = "  ";

static constexpr size_t kTraceControlSize = 18;
static constexpr size_t kTraceControlOverflowSize = 3 * kTraceControlSize;
static constexpr const char* kTraceControlPrefix = " | ";

static constexpr size_t kTraceStackSize = 48;
static constexpr size_t kTraceStackOverflowSize = 3 * kTraceStackSize;
static constexpr const char* kTraceStackPrefix = " | ";

static constexpr const char* kTraceOverflowSuffix = "...";

// Make sure buffer contains valid string, adding overflow suffix if
// appropriate.
void BufferToString(Decoder::TraceLine::Buffer* buffer) {
  size_t max_len = buffer->max_len + 1;
  if (max_len > Decoder::TraceLine::Buffer::kMaxLen)
    max_len = Decoder::TraceLine::Buffer::kMaxLen;
  if (buffer->len < max_len) {
    buffer->buf[buffer->len] = 0;
  } else {
    // Insert overflow suffix.
    size_t overflow_len = strlen(kTraceOverflowSuffix) + 1;
    if (overflow_len > max_len) overflow_len = max_len;
    size_t start = 0;
    if (overflow_len < max_len) {
      start = max_len - overflow_len;
    } else {
      overflow_len = max_len - 1;
    }
    memmove(buffer->buf + start, kTraceOverflowSuffix, overflow_len);
    buffer->len = max_len - 1;
    buffer->buf[max_len] = 0;
  }
}

// Deals with the fact that Fill methods don't keep track that an overflow may
// have occured. Hence, to be safe, we assume overflow occurs whenever the
// buffer is full (including the null terminator character that may have been
// added at the end).
void MaybeTruncatedBufferToString(Decoder::TraceLine::Buffer* buffer) {
  if (buffer->len + 1 == buffer->max_len)
    buffer->buf[buffer->len = buffer->max_len] = ' ';
  BufferToString(buffer);
}

void Write(Decoder::TraceLine::Buffer* buffer, const char* format,
           va_list& va_args) {
  size_t remaining_len = buffer->available();
  if (remaining_len > 0) {
    Vector<char> remaining_msg_space(buffer->buf + buffer->len, remaining_len);
    int added_len = VSNPrintF(remaining_msg_space, format, va_args);
    buffer->len += added_len < 0 ? remaining_len : added_len;
  }
  BufferToString(buffer);
}

PRINTF_FORMAT(2, 3)
void Write(Decoder::TraceLine::Buffer* buffer, const char* format, ...) {
  va_list va_args;
  va_start(va_args, format);
  Write(buffer, format, va_args);
  va_end(va_args);
}

size_t Flush(Decoder::TraceLine::Buffer* buffer, size_t max_chars) {
  size_t chunk = buffer->len < max_chars ? buffer->len : max_chars;
  PrintF("%.*s", static_cast<int>(chunk), buffer->buf);
  buffer->len -= chunk;
  if (buffer->len > 0) {
    memmove(buffer->buf, buffer->buf + chunk, buffer->len);
  }
  return chunk;
}

void MaybeWriteInstAddress(Decoder::TraceLine* line) {
  if (line->building_inst) return;
  Write(&line->instaddr_buf, "%u", line->pc_offset());
  line->building_inst = true;
}

void MaybeWriteMessageAddress(Decoder::TraceLine* line) {
  if (line->building_message) return;
  Write(&line->messaddr_buf, "%u", line->pc_offset());
  line->building_message = true;
}

void FlushFill(size_t cur_column, size_t fill_column, const char* separator) {
  while (cur_column++ < fill_column) PrintF(" ");
  PrintF("%s", separator);
}

void FlushMessage(Decoder::TraceLine* line) {
  if (!line->building_message) return;
  bool more;
  bool first_line = true;
  do {
    more = false;
    PrintF("%s", kTraceAddressPrefix);
    if (first_line)
      PrintF("%s", line->pc_prefix);
    else
      FlushFill(0, strlen(line->pc_prefix), "");
    FlushFill(Flush(&line->messaddr_buf, kTraceAddressSize), kTraceAddressSize,
              kTraceMessagePrefix);
    if (line->messaddr_buf.len > 0) more = true;
    Flush(&line->message_buf, kTraceMessageSize);
    if (line->message_buf.len > 0) more = true;
    PrintF("\n");
    first_line = false;
  } while (more);
  line->building_message = false;
}

void FlushInst(Decoder::TraceLine* line) {
  if (!line->building_inst) return;
  bool more;
  bool first_line = true;
  do {
    more = false;
    PrintF("%s", kTraceAddressPrefix);
    if (first_line)
      PrintF("%s", line->pc_prefix);
    else
      FlushFill(0, strlen(line->pc_prefix), "");
    FlushFill(Flush(&line->instaddr_buf, kTraceAddressSize), kTraceAddressSize,
              first_line ? kTraceInstFirstPrefix : kTraceInstSuccPrefix);
    if (line->instaddr_buf.len) more = true;
    FlushFill(Flush(&line->inst_buf, kTraceInstSize), kTraceInstSize,
              kTraceControlPrefix);
    if (line->inst_buf.len) more = true;
    FlushFill(Flush(&line->control_buf, kTraceControlSize), kTraceControlSize,
              kTraceStackPrefix);
    if (line->control_buf.len) more = true;
    Flush(&line->stack_buf, kTraceStackSize);
    if (line->stack_buf.len) more = true;
    PrintF("\n");
    first_line = false;
  } while (more);
  line->building_inst = false;
}

}  // namespace

Decoder::TraceLine::TraceLine(Decoder* decoder)
    : decoder(decoder),
      buffer_offset(decoder->buffer_offset_),
      messaddr_buf(kTraceAddressOverflowSize),
      message_buf(kTraceMessageOverflowSize),
      instaddr_buf(kTraceAddressOverflowSize),
      inst_buf(kTraceInstOverflowSize),
      control_buf(kTraceControlOverflowSize),
      stack_buf(kTraceStackOverflowSize) {}

Decoder::TraceLine::~TraceLine() {
  FlushMessage(this);
  FlushInst(this);
}

void Decoder::TraceMessage(const char* format, ...) {
  MaybeWriteMessageAddress(&trace_msg);
  va_list va_args;
  va_start(va_args, format);
  Write(&trace_msg.message_buf, format, va_args);
  va_end(va_args);
}

void Decoder::TracelnMessage(const char* format, ...) {
  MaybeWriteMessageAddress(&trace_msg);
  if (format) {
    va_list va_args;
    va_start(va_args, format);
    Write(&trace_msg.message_buf, format, va_args);
    va_end(va_args);
  }
  FlushMessage(&trace_msg);
}

void Decoder::TraceInst(const char* format, ...) {
  MaybeWriteInstAddress(&trace_msg);
  va_list va_args;
  va_start(va_args, format);
  Write(&trace_msg.inst_buf, format, va_args);
  va_end(va_args);
}

void Decoder::TracelnInst(const char* format, ...) {
  MaybeWriteInstAddress(&trace_msg);
  if (format) {
    va_list va_args;
    va_start(va_args, format);
    Write(&trace_msg.inst_buf, format, va_args);
    va_end(va_args);
  }
  FlushInst(&trace_msg);
}

void Decoder::TraceControl(const char* format, ...) {
  MaybeWriteInstAddress(&trace_msg);
  va_list va_args;
  va_start(va_args, format);
  Write(&trace_msg.control_buf, format, va_args);
  va_end(va_args);
}

void Decoder::TracelnControl(const char* format, ...) {
  MaybeWriteInstAddress(&trace_msg);
  if (format) {
    va_list va_args;
    va_start(va_args, format);
    Write(&trace_msg.control_buf, format, va_args);
    va_end(va_args);
  }
  FlushInst(&trace_msg);
}

void Decoder::TraceStack(const char* format, ...) {
  MaybeWriteInstAddress(&trace_msg);
  va_list va_args;
  va_start(va_args, format);
  Write(&trace_msg.stack_buf, format, va_args);
  va_end(va_args);
}

void Decoder::TracelnStack(const char* format, ...) {
  MaybeWriteInstAddress(&trace_msg);
  if (format) {
    va_list va_args;
    va_start(va_args, format);
    Write(&trace_msg.stack_buf, format, va_args);
    va_end(va_args);
  }
  FlushInst(&trace_msg);
}

void Decoder::TraceFillMessage(PrintFunction print) {
  BufferToString(&trace_msg.message_buf);
  trace_msg.message_buf.len += print(trace_msg.message_buf.to_vec());
  MaybeTruncatedBufferToString(&trace_msg.message_buf);
}

void Decoder::TraceFillInst(PrintFunction print) {
  BufferToString(&trace_msg.inst_buf);
  trace_msg.inst_buf.len += print(trace_msg.inst_buf.to_vec());
  MaybeTruncatedBufferToString(&trace_msg.inst_buf);
}

void Decoder::TraceFillControl(PrintFunction print) {
  BufferToString(&trace_msg.control_buf);
  trace_msg.control_buf.len += print(trace_msg.control_buf.to_vec());
  MaybeTruncatedBufferToString(&trace_msg.control_buf);
}

void Decoder::TraceFillStack(PrintFunction print) {
  BufferToString(&trace_msg.stack_buf);
  trace_msg.stack_buf.len += print(trace_msg.stack_buf.to_vec());
  MaybeTruncatedBufferToString(&trace_msg.stack_buf);
}

int Decoder::Fill(Vector<char> buffer, const char* format, ...) {
  if (buffer.is_empty()) return 0;
  va_list va_args;
  va_start(va_args, format);
  int count = VSNPrintF(buffer, format, va_args);
  va_end(va_args);
  // Make sure buffer contains a string, truncating if necessary.
  if (count < 0) count = buffer.length() - 1;
  buffer[count] = 0;
  return count;
}

}  // namespace wasm
}  // namespace internal
}  // namespace v8
