// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_X64_UNWINDING_INFO_WIN_H_
#define V8_X64_UNWINDING_INFO_WIN_H_

#include "include/v8.h"
#include "include/v8config.h"
#include "src/globals.h"

#if defined(V8_OS_WIN) && defined(V8_TARGET_ARCH_X64)
#include "src/base/win32-headers.h"

namespace v8 {
namespace internal {

#define UWOP_PUSH_NONVOL 0
#define UWOP_SET_FPREG 3

namespace Win64UnwindInfo {

static const int kPushRbpInstructionLength = 1;
static const int kMovRbpRspInstructionLength = 3;
static const int kRbpPrefixCodes = 2;
static const int kRbpPrefixLength =
    kPushRbpInstructionLength + kMovRbpRspInstructionLength;

#pragma pack(push, 1)

typedef union _UNWIND_CODE {  // from Windows SDK ehdata.h
  struct {
    unsigned char CodeOffset;
    unsigned char UnwindOp : 4;
    unsigned char OpInfo : 4;
  };
  uint16_t FrameOffset;
} UNWIND_CODE, *PUNWIND_CODE;

typedef struct _UNWIND_INFO {  // from Windows SDK ehdata.h
  unsigned char Version : 3;
  unsigned char Flags : 5;
  unsigned char SizeOfProlog;
  unsigned char CountOfCodes;
  unsigned char FrameRegister : 4;
  unsigned char FrameOffset : 4;
} UNWIND_INFO, *PUNWIND_INFO;

struct V8UnwindData {
  UNWIND_INFO unwind_info;
  UNWIND_CODE unwind_codes[2];

  V8UnwindData();
};

#pragma pack(pop)

void SetUnhandledExceptionCallback(
    v8::UnhandledExceptionCallback unhandled_exception_callback);
void RegisterNonABICompliantCodeRange(void* start, size_t size_in_bytes);
void UnregisterNonABICompliantCodeRange(void* start);

class XdataEncoder {
 public:
  explicit XdataEncoder(const Assembler& assembler)
      : assembler_(assembler), current_push_rbp_offset_(-1) {}

  void onPushRbp();
  void onMovRbpRsp();

  uint8_t* unwinding_info() {
    return reinterpret_cast<uint8_t*>(fp_offsets_.data());
  }

  int unwinding_info_size() const {
    return static_cast<int>(sizeof(int) * fp_offsets_.size());
  }

 private:
  const Assembler& assembler_;
  std::vector<int> fp_offsets_;
  int current_push_rbp_offset_;
};

}  // namespace Win64UnwindInfo

}  // namespace internal
}  // namespace v8

#endif  // defined(V8_OS_WIN) && defined(V8_TARGET_ARCH_X64)

#endif  // V8_X64_UNWINDING_INFO_WIN_H_
