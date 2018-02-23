// Copyright 2015 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_WASM_DECODER_H_
#define V8_WASM_DECODER_H_

#include <cstdarg>
#include <memory>

#include "src/base/compiler-specific.h"
#include "src/flags.h"
#include "src/signature.h"
#include "src/utils.h"
#include "src/wasm/wasm-result.h"
#include "src/zone/zone-containers.h"

namespace v8 {
namespace internal {
namespace wasm {

#define TRACE_IF(cond, ...)                  \
  do {                                       \
    if (FLAG_trace_wasm_decoder && (cond)) { \
      __VA_ARGS__;                           \
    }                                        \
  } while (false)

#define TRACE(...) TRACE_IF(true, __VA_ARGS__)

// TODO(kschimpf) : Figure out why methods in this file need to be inlined for 4
// TryBots when linking cctest.

// A {DecodeResult} only stores the failure / success status, but no data. Thus
// we use {nullptr_t} as data value, such that the only valid data stored in
// this type is a nullptr.
// Storing {void} would require template specialization.
using DecodeResult = Result<std::nullptr_t>;

// A helper utility to decode bytes, integers, fields, varints, etc, from
// a buffer of bytes.
class Decoder {
 public:
  // Handles tracing messages/assembly instructions output, and have the
  // following formats:
  //
  //    message     : address  Message
  //    instruction : address  Inst Control Stack
  //
  // To write to fields Inst, Control, Stack, and Message use the 'Write' method
  // with the appropriate suffix in class Decoder.
  //
  // The address of a message/instruction is automatically inserted.
  //
  // To finish writing a line use the 'Writeln' method with an appropriate
  // suffix, which will then cause the line to printed.
  //
  // Note: message/instruction lines are maintained separately, and hence
  // updates between the two can be intermingled.
  //
  // Note: The formatting of messages/instructions is automatically handled,
  // including:
  //
  //    1) the insertion of continuation lines if necessary for long fields.
  //    2) Truncating very long fields.
  struct TraceLine {
    enum class State {
      AtNewline,
      InInstAddress,
      InInst,
      InControl,
      InStack,
      InMessageAddress,
      InMessage
    };

    struct Buffer {
      static constexpr size_t kMaxLen = 256;
      char buf[kMaxLen];
      size_t len = 0;
    };

    // Override the buffer offset/address prefix used by TraceLine for the
    // lifetime of the instance.
    struct Scope {
      // Temporarily override pc address handling to use values relative to pc
      // base.
      Scope(Decoder* decoder, uint32_t buffer_offset, const char* pc_prefix)
          : trace_(decoder->trace_msg),
            old_buffer_offset_(buffer_offset),
            old_pc_prefix_(trace_.pc_prefix_) {
        trace_.buffer_offset_ = buffer_offset;
        trace_.pc_prefix_ = pc_prefix;
      }

      ~Scope() {
        trace_.buffer_offset_ = old_buffer_offset_;
        trace_.pc_prefix_ = old_pc_prefix_;
      }

     private:
      TraceLine& trace_;
      const uint32_t old_buffer_offset_;
      const char* old_pc_prefix_;
    };

    explicit TraceLine(Decoder* decoder)
        : decoder_(decoder), buffer_offset_(decoder->buffer_offset_) {}

    ~TraceLine() {
      FlushMessage();
      FlushInstruction();
    }

    void Reset() { buffer_offset_ = decoder_->buffer_offset_; }

    uint32_t pc_offset() const {
      return static_cast<uint32_t>(decoder_->pc_ - decoder_->start_) +
             buffer_offset_;
    }

    void FlushFill(size_t cur_column, size_t fill_column,
                   const char* separator) {
      while (cur_column++ < fill_column) PrintF(" ");
      PrintF("%s", separator);
    }

    void Write(Buffer& buffer, const char* format, va_list& va_args) {
      size_t remaining_len = Buffer::kMaxLen - buffer.len;
      Vector<char> remaining_msg_space(buffer.buf + buffer.len, remaining_len);
      int added_len = VSNPrintF(remaining_msg_space, format, va_args);
      buffer.len += added_len < 0 ? remaining_len : added_len;
      buffer.buf[buffer.len < Buffer::kMaxLen ? buffer.len : -1] = 0;
    }

    PRINTF_FORMAT(3, 4)
    void Write(Buffer& buffer, const char* format, ...) {
      va_list va_args;
      va_start(va_args, format);
      Write(buffer, format, va_args);
      va_end(va_args);
    }

    size_t Flush(Buffer& buffer, size_t max_chars = Buffer::kMaxLen) {
      size_t chunk = buffer.len < max_chars ? buffer.len : max_chars;
      PrintF("%.*s", static_cast<int>(chunk), buffer.buf);
      buffer.len -= chunk;
      if (buffer.len > 0) {
        memmove(buffer.buf, buffer.buf + chunk, buffer.len);
      }
      return chunk;
    }

    void FlushMessage() {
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
            FlushFill(Flush(messaddr_buf_, kTraceAddressSize),
                      kTraceAddressSize, kTraceMessagePrefix);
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

    void FlushInstruction() {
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
            FlushFill(
                Flush(instaddr_buf_, kTraceAddressSize), kTraceAddressSize,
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

    void MaybeWriteMessageAddress() {
      if (message_state_ != State::AtNewline) return;
      Write(messaddr_buf_, "%u", pc_offset());
      message_state_ = State::InMessageAddress;
    }

    void MaybeWriteInstAddress() {
      if (inst_state_ != State::AtNewline) return;
      Write(instaddr_buf_, "%u", pc_offset());
      inst_state_ = State::InInstAddress;
    }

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

    State message_state_ = State::AtNewline;
    Buffer messaddr_buf_;
    Buffer message_buf_;

    State inst_state_ = State::AtNewline;
    Buffer instaddr_buf_;
    Buffer inst_buf_;
    Buffer control_buf_;
    Buffer stack_buf_;

    Decoder* decoder_;

    uint32_t buffer_offset_ = 0;
    const char* pc_prefix_ = "+";
  };

  enum ValidateFlag : bool { kValidate = true, kNoValidate = false };

  enum AdvancePCFlag : bool { kAdvancePc = true, kNoAdvancePc = false };

  enum TraceFlag : bool { kTrace = true, kNoTrace = false };

  typedef std::function<int(Vector<char> buffer)> PrintFunction;

  Decoder(const byte* start, const byte* end, uint32_t buffer_offset = 0)
      : Decoder(start, start, end, buffer_offset) {}
  Decoder(const byte* start, const byte* pc, const byte* end,
          uint32_t buffer_offset = 0)
      : start_(start),
        pc_(pc),
        end_(end),
        buffer_offset_(buffer_offset),
        trace_msg(this) {
    DCHECK_LE(start, pc);
    DCHECK_LE(pc, end);
    DCHECK_EQ(static_cast<uint32_t>(end - start), end - start);
  }

  virtual ~Decoder() {}

  void Traceln() { PrintF("\n"); }

  PRINTF_FORMAT(2, 3)
  void TraceMessage(const char* format, ...) {
    trace_msg.MaybeWriteMessageAddress();
    va_list va_args;
    va_start(va_args, format);
    trace_msg.Write(trace_msg.message_buf_, format, va_args);
    va_end(va_args);
  }

  PRINTF_FORMAT(2, 3)
  void TracelnMessage(const char* format = nullptr, ...) {
    trace_msg.MaybeWriteMessageAddress();
    if (format) {
      va_list va_args;
      va_start(va_args, format);
      trace_msg.Write(trace_msg.message_buf_, format, va_args);
      va_end(va_args);
    }
    trace_msg.FlushMessage();
  }

  PRINTF_FORMAT(2, 3)
  void TraceInst(const char* format, ...) {
    trace_msg.MaybeWriteInstAddress();
    va_list va_args;
    va_start(va_args, format);
    trace_msg.Write(trace_msg.inst_buf_, format, va_args);
    va_end(va_args);
  }

  PRINTF_FORMAT(2, 3)
  void TracelnInst(const char* format = nullptr, ...) {
    trace_msg.MaybeWriteInstAddress();
    if (format) {
      va_list va_args;
      va_start(va_args, format);
      trace_msg.Write(trace_msg.inst_buf_, format, va_args);
      va_end(va_args);
    }
    trace_msg.FlushInstruction();
  }

  PRINTF_FORMAT(2, 3)
  void TraceControl(const char* format, ...) {
    trace_msg.MaybeWriteInstAddress();
    va_list va_args;
    va_start(va_args, format);
    trace_msg.Write(trace_msg.control_buf_, format, va_args);
    va_end(va_args);
  }

  PRINTF_FORMAT(2, 3)
  void TracelnControl(const char* format = nullptr, ...) {
    trace_msg.MaybeWriteInstAddress();
    if (format) {
      va_list va_args;
      va_start(va_args, format);
      trace_msg.Write(trace_msg.control_buf_, format, va_args);
      va_end(va_args);
    }
    trace_msg.FlushInstruction();
  }

  PRINTF_FORMAT(2, 3)
  void TraceStack(const char* format, ...) {
    trace_msg.MaybeWriteInstAddress();
    va_list va_args;
    va_start(va_args, format);
    trace_msg.Write(trace_msg.stack_buf_, format, va_args);
    va_end(va_args);
  }

  PRINTF_FORMAT(2, 3)
  void TracelnStack(const char* format = nullptr, ...) {
    trace_msg.MaybeWriteInstAddress();
    if (format) {
      va_list va_args;
      va_start(va_args, format);
      trace_msg.Write(trace_msg.stack_buf_, format, va_args);
      va_end(va_args);
    }
    trace_msg.FlushInstruction();
  }

  void TraceMessagePrint(PrintFunction print) {
    trace_msg.message_buf_.len += print(
        Vector<char>(trace_msg.message_buf_.buf + trace_msg.message_buf_.len,
                     TraceLine::Buffer::kMaxLen - trace_msg.message_buf_.len));
  }

  void TraceInstPrint(PrintFunction print) {
    trace_msg.inst_buf_.len += print(
        Vector<char>(trace_msg.inst_buf_.buf + trace_msg.inst_buf_.len,
                     TraceLine::Buffer::kMaxLen - trace_msg.inst_buf_.len));
  }

  void TraceControlPrint(PrintFunction print) {
    trace_msg.control_buf_.len += print(
        Vector<char>(trace_msg.control_buf_.buf + trace_msg.control_buf_.len,
                     TraceLine::Buffer::kMaxLen - trace_msg.control_buf_.len));
  }

  void TraceStackPrint(PrintFunction print) {
    trace_msg.stack_buf_.len += print(
        Vector<char>(trace_msg.stack_buf_.buf + trace_msg.stack_buf_.len,
                     TraceLine::Buffer::kMaxLen - trace_msg.stack_buf_.len));
  }

  inline bool validate_size(const byte* pc, uint32_t length, const char* msg) {
    DCHECK_LE(start_, pc);
    DCHECK_LE(pc, end_);
    if (V8_UNLIKELY(length > static_cast<uint32_t>(end_ - pc))) {
      error(pc, msg);
      return false;
    }
    return true;
  }

  // Reads an 8-bit unsigned integer.
  template <ValidateFlag validate>
  inline uint8_t read_u8(const byte* pc, const char* msg = "expected 1 byte") {
    return read_little_endian<uint8_t, validate>(pc, msg);
  }

  // Reads a 16-bit unsigned integer (little endian).
  template <ValidateFlag validate>
  inline uint16_t read_u16(const byte* pc,
                           const char* msg = "expected 2 bytes") {
    return read_little_endian<uint16_t, validate>(pc, msg);
  }

  // Reads a 32-bit unsigned integer (little endian).
  template <ValidateFlag validate>
  inline uint32_t read_u32(const byte* pc,
                           const char* msg = "expected 4 bytes") {
    return read_little_endian<uint32_t, validate>(pc, msg);
  }

  // Reads a 64-bit unsigned integer (little endian).
  template <ValidateFlag validate>
  inline uint64_t read_u64(const byte* pc,
                           const char* msg = "expected 8 bytes") {
    return read_little_endian<uint64_t, validate>(pc, msg);
  }

  // Reads a variable-length unsigned integer (little endian).
  template <ValidateFlag validate>
  uint32_t read_u32v(const byte* pc, uint32_t* length,
                     const char* name = "LEB32") {
    return read_leb<uint32_t, validate, kNoAdvancePc, kNoTrace>(pc, length,
                                                                name);
  }

  // Reads a variable-length signed integer (little endian).
  template <ValidateFlag validate>
  int32_t read_i32v(const byte* pc, uint32_t* length,
                    const char* name = "signed LEB32") {
    return read_leb<int32_t, validate, kNoAdvancePc, kNoTrace>(pc, length,
                                                               name);
  }

  // Reads a variable-length unsigned integer (little endian).
  template <ValidateFlag validate>
  uint64_t read_u64v(const byte* pc, uint32_t* length,
                     const char* name = "LEB64") {
    return read_leb<uint64_t, validate, kNoAdvancePc, kNoTrace>(pc, length,
                                                                name);
  }

  // Reads a variable-length signed integer (little endian).
  template <ValidateFlag validate>
  int64_t read_i64v(const byte* pc, uint32_t* length,
                    const char* name = "signed LEB64") {
    return read_leb<int64_t, validate, kNoAdvancePc, kNoTrace>(pc, length,
                                                               name);
  }

  // Reads a 8-bit unsigned integer (byte) and advances {pc_}.
  uint8_t consume_u8(const char* name = "uint8_t") {
    return consume_little_endian<uint8_t>(name);
  }

  // Reads a 16-bit unsigned integer (little endian) and advances {pc_}.
  uint16_t consume_u16(const char* name = "uint16_t") {
    return consume_little_endian<uint16_t>(name);
  }

  // Reads a single 32-bit unsigned integer (little endian) and advances {pc_}.
  uint32_t consume_u32(const char* name = "uint32_t") {
    return consume_little_endian<uint32_t>(name);
  }

  // Reads a LEB128 variable-length unsigned 32-bit integer and advances {pc_}.
  uint32_t consume_u32v(const char* name = nullptr) {
    uint32_t length = 0;
    return read_leb<uint32_t, kValidate, kAdvancePc, kTrace>(pc_, &length,
                                                             name);
  }

  // Reads a LEB128 variable-length signed 32-bit integer and advances {pc_}.
  int32_t consume_i32v(const char* name = nullptr) {
    uint32_t length = 0;
    return read_leb<int32_t, kValidate, kAdvancePc, kTrace>(pc_, &length, name);
  }

  // Consume {size} bytes and send them to the bit bucket, advancing {pc_}.
  void consume_bytes(uint32_t size, const char* name = "skip") {
    // Only trace if the name is not null.
    TRACE_IF(name, TracelnMessage("%-20s: %u bytes", name, size));
    if (checkAvailable(size)) {
      pc_ += size;
    } else {
      pc_ = end_;
    }
  }

  // Check that at least {size} bytes exist between {pc_} and {end_}.
  bool checkAvailable(uint32_t size) {
    DCHECK_LE(pc_, end_);
    if (V8_UNLIKELY(size > static_cast<uint32_t>(end_ - pc_))) {
      errorf(pc_, "expected %u bytes, fell off end", size);
      return false;
    }
    return true;
  }

  void error(const char* msg) { errorf(pc_, "%s", msg); }

  void error(const byte* pc, const char* msg) { errorf(pc, "%s", msg); }

  // Sets internal error state.
  void PRINTF_FORMAT(3, 4) errorf(const byte* pc, const char* format, ...) {
    // Only report the first error.
    if (!ok()) return;
#if DEBUG
    if (FLAG_wasm_break_on_decoder_error) {
      base::OS::DebugBreak();
    }
#endif
    constexpr int kMaxErrorMsg = 256;
    EmbeddedVector<char, kMaxErrorMsg> buffer;
    va_list arguments;
    va_start(arguments, format);
    int len = VSNPrintF(buffer, format, arguments);
    CHECK_LT(0, len);
    va_end(arguments);
    error_msg_.assign(buffer.start(), len);
    DCHECK_GE(pc, start_);
    error_offset_ = static_cast<uint32_t>(pc - start_) + buffer_offset_;
    onFirstError();
  }

  // Behavior triggered on first error, overridden in subclasses.
  virtual void onFirstError() {}

  // Debugging helper to print a bytes range as hex bytes.
  void traceByteRange(const byte* start, const byte* end) {
    DCHECK_LE(start, end);
    for (const byte* p = start; p < end; ++p) {
      TRACE(TraceMessage("%02x ", *p));
    }
  }

  // Debugging helper to print bytes up to the end.
  void traceOffEnd() {
    traceByteRange(pc_, end_);
    TRACE(TracelnMessage("<end>"));
  }

  // Converts the given value to a {Result}, copying the error if necessary.
  template <typename T, typename U = typename std::remove_reference<T>::type>
  Result<U> toResult(T&& val) {
    Result<U> result(std::forward<T>(val));
    if (failed()) {
      TRACE(TracelnMessage("Result error: %s", error_msg_.c_str()));
      result.error(error_offset_, std::move(error_msg_));
    }
    return result;
  }

  // Resets the boundaries of this decoder.
  void Reset(const byte* start, const byte* end, uint32_t buffer_offset = 0) {
    DCHECK_LE(start, end);
    DCHECK_EQ(static_cast<uint32_t>(end - start), end - start);
    start_ = start;
    pc_ = start;
    end_ = end;
    buffer_offset_ = buffer_offset;
    error_offset_ = 0;
    error_msg_.clear();
    trace_msg.Reset();
  }

  void Reset(Vector<const uint8_t> bytes, uint32_t buffer_offset = 0) {
    Reset(bytes.begin(), bytes.end(), buffer_offset);
  }

  bool ok() const { return error_msg_.empty(); }
  bool failed() const { return !ok(); }
  bool more() const { return pc_ < end_; }

  const byte* start() const { return start_; }
  const byte* pc() const { return pc_; }
  uint32_t pc_offset() const {
    return static_cast<uint32_t>(pc_ - start_) + buffer_offset_;
  }
  uint32_t buffer_offset() const { return buffer_offset_; }
  // Takes an offset relative to the module start and returns an offset relative
  // to the current buffer of the decoder.
  uint32_t GetBufferRelativeOffset(uint32_t offset) const {
    DCHECK_LE(buffer_offset_, offset);
    return offset - buffer_offset_;
  }
  const byte* end() const { return end_; }

 protected:
  const byte* start_;
  const byte* pc_;
  const byte* end_;
  // The offset of the current buffer in the module. Needed for streaming.
  uint32_t buffer_offset_;
  uint32_t error_offset_ = 0;
  std::string error_msg_;
  TraceLine trace_msg;

 private:
  template <typename IntType, bool validate>
  inline IntType read_little_endian(const byte* pc, const char* msg) {
    if (!validate) {
      DCHECK(validate_size(pc, sizeof(IntType), msg));
    } else if (!validate_size(pc, sizeof(IntType), msg)) {
      return IntType{0};
    }
    return ReadLittleEndianValue<IntType>(pc);
  }

  template <typename IntType>
  inline IntType consume_little_endian(const char* name) {
    TRACE(TraceMessage("%-20s: ", name));
    if (!checkAvailable(sizeof(IntType))) {
      traceOffEnd();
      pc_ = end_;
      return IntType{0};
    }
    IntType val = read_little_endian<IntType, false>(pc_, name);
    traceByteRange(pc_, pc_ + sizeof(IntType));
    TRACE(TracelnMessage("= %d", val));
    pc_ += sizeof(IntType);
    return val;
  }

  template <typename IntType, ValidateFlag validate, AdvancePCFlag advance_pc,
            TraceFlag trace>
  inline IntType read_leb(const byte* pc, uint32_t* length,
                          const char* name = "varint") {
    DCHECK_IMPLIES(advance_pc, pc == pc_);
    TRACE_IF(trace, this->TraceMessage("%-20s: ", name));
    return read_leb_tail<IntType, validate, advance_pc, trace, 0>(pc, length,
                                                                  name, 0);
  }

  template <typename IntType, ValidateFlag validate, AdvancePCFlag advance_pc,
            TraceFlag trace, int byte_index>
  IntType read_leb_tail(const byte* pc, uint32_t* length, const char* name,
                        IntType result) {
    constexpr bool is_signed = std::is_signed<IntType>::value;
    constexpr int kMaxLength = (sizeof(IntType) * 8 + 6) / 7;
    static_assert(byte_index < kMaxLength, "invalid template instantiation");
    constexpr int shift = byte_index * 7;
    constexpr bool is_last_byte = byte_index == kMaxLength - 1;
    DCHECK_LE(pc, end_);
    const bool at_end = validate && pc == end_;
    byte b = 0;
    if (!at_end) {
      DCHECK_LT(pc, end_);
      b = *pc;
      TRACE_IF(trace, this->TraceMessage("%02x ", b));
      result = result | ((static_cast<IntType>(b) & 0x7f) << shift);
    }
    if (!is_last_byte && (b & 0x80)) {
      // Make sure that we only instantiate the template for valid byte indexes.
      // Compilers are not smart enough to figure out statically that the
      // following call is unreachable if is_last_byte is false.
      constexpr int next_byte_index = byte_index + (is_last_byte ? 0 : 1);
      return read_leb_tail<IntType, validate, advance_pc, trace,
                           next_byte_index>(pc + 1, length, name, result);
    }
    if (advance_pc) pc_ = pc + (at_end ? 0 : 1);
    *length = byte_index + (at_end ? 0 : 1);
    if (validate && (at_end || (b & 0x80))) {
      TRACE_IF(trace,
               this->TraceMessage(at_end ? "<end> " : "<length overflow> "));
      errorf(pc, "expected %s", name);
      result = 0;
    }
    if (is_last_byte) {
      // A signed-LEB128 must sign-extend the final byte, excluding its
      // most-significant bit; e.g. for a 32-bit LEB128:
      //   kExtraBits = 4  (== 32 - (5-1) * 7)
      // For unsigned values, the extra bits must be all zero.
      // For signed values, the extra bits *plus* the most significant bit must
      // either be 0, or all ones.
      constexpr int kExtraBits = (sizeof(IntType) * 8) - ((kMaxLength - 1) * 7);
      constexpr int kSignExtBits = kExtraBits - (is_signed ? 1 : 0);
      const byte checked_bits = b & (0xFF << kSignExtBits);
      constexpr byte kSignExtendedExtraBits = 0x7f & (0xFF << kSignExtBits);
      bool valid_extra_bits =
          checked_bits == 0 ||
          (is_signed && checked_bits == kSignExtendedExtraBits);
      if (!validate) {
        DCHECK(valid_extra_bits);
      } else if (!valid_extra_bits) {
        error(pc, "extra bits in varint");
        result = 0;
      }
    }
    constexpr int sign_ext_shift =
        is_signed ? Max(0, int{8 * sizeof(IntType)} - shift - 7) : 0;
    // Perform sign extension.
    result = (result << sign_ext_shift) >> sign_ext_shift;
    TRACE_IF(trace,
             if (is_signed) {
               TracelnMessage("= %" PRIi64, static_cast<int64_t>(result));
             } else {
               TracelnMessage("= %" PRIu64, static_cast<uint64_t>(result));
             });
    return result;
  }
};

// Reference to a string in the wire bytes.
class WireBytesRef {
 public:
  WireBytesRef() : WireBytesRef(0, 0) {}
  WireBytesRef(uint32_t offset, uint32_t length)
      : offset_(offset), length_(length) {
    DCHECK_IMPLIES(offset_ == 0, length_ == 0);
    DCHECK_LE(offset_, offset_ + length_);  // no uint32_t overflow.
  }

  uint32_t offset() const { return offset_; }
  uint32_t length() const { return length_; }
  uint32_t end_offset() const { return offset_ + length_; }
  bool is_empty() const { return length_ == 0; }
  bool is_set() const { return offset_ != 0; }

 private:
  uint32_t offset_;
  uint32_t length_;
};

#undef TRACE
#undef TRACE_IF

}  // namespace wasm
}  // namespace internal
}  // namespace v8

#endif  // V8_WASM_DECODER_H_
