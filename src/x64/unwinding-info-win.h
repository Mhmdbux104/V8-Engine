// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_X64_UNWINDING_INFO_WIN_H_
#define V8_X64_UNWINDING_INFO_WIN_H_

#include "include/v8config.h"
#include "src/globals.h"

#if defined(V8_OS_WIN) && defined(V8_TARGET_ARCH_X64)
#include "src/base/win32-headers.h"

namespace v8 {
namespace internal {

#define UWOP_PUSH_NONVOL 0
#define UWOP_SET_FPREG 3

namespace Win64UnwindInfo {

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
  UNWIND_CODE UnwindCode[1];
  /*  UNWIND_CODE MoreUnwindCode[((CountOfCodes+1)&~1)-1];
   *  union {
   *      OPTIONAL unsigned long ExceptionHandler;
   *      OPTIONAL unsigned long FunctionEntry;
   *  };
   *  OPTIONAL unsigned long ExceptionData[];
   */
} UNWIND_INFO, *PUNWIND_INFO;

struct V8UnwindData {
  UNWIND_INFO unwind_info;
  UNWIND_CODE more_unwind_codes[1];

  V8UnwindData() {
    unwind_info.Version = 1;
    unwind_info.Flags = 0;
    unwind_info.SizeOfProlog = 4;
    unwind_info.CountOfCodes = 2;
    unwind_info.FrameRegister = 5;  // rbp
    unwind_info.FrameOffset = 0;

    unwind_info.UnwindCode[0].CodeOffset = 4;  // movq rbp, rsp
    unwind_info.UnwindCode[0].UnwindOp = UWOP_SET_FPREG;
    unwind_info.UnwindCode[0].OpInfo = 0;

    more_unwind_codes[0].CodeOffset = 1;  // push rbp
    more_unwind_codes[0].UnwindOp = UWOP_PUSH_NONVOL;
    more_unwind_codes[0].OpInfo = 5;  // rbp
  }
};

#pragma pack(pop)

void RegisterNonABICompliantCodeRange(void* start, size_t size_in_bytes);
void UnregisterNonABICompliantCodeRange(void* start);

}  // namespace Win64UnwindInfo

}  // namespace internal
}  // namespace v8

#endif  // defined(V8_OS_WIN) && defined(V8_TARGET_ARCH_X64)

#endif  // V8_X64_UNWINDING_INFO_WIN_H_
