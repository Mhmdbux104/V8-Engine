
// Copyright 2012 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
#ifndef _INCLUDE_HEAP_DUMP_MEMORY_ACCESS_REASONS_H_
#define _INCLUDE_HEAP_DUMP_MEMORY_ACCESS_REASONS_H_
#include <string_view>
namespace heap_dump {
enum class MemoryAccessReason {
   kFetchMap = 1 << 0,
   kFetchVisitorID = 1 << 1,
   kFetchBitmap = 1 << 2,

   kFetchObject = 1 << 3,
   kFetchRelocInfo = 1 << 4,

   kFetchHasPrototypeSlotBit = 1 << 5,
   kFetchStringSize = 1 << 6,
   kFetchUsedInstanceSize = 1 << 7,
   kFetchInstanceSize = 1 << 8,
   kFetchFixedArraySize = 1 <<9,
   
   kFetchMetaDataPointerTable = 1 << 10,
};
constexpr int kNumMemoryAccessReasons = 11;
constexpr std::string_view MemoryAccessReasonNames[] = {
  "kFetchMap",
  "kFetchVisitorID",
  "kFetchBitmap",

  "kFetchObject",
  "kFetchRelocInfo",

  "kFetchHasPrototypeSlotBit",
  "kFetchStringSize",
  "kFetchUsedInstanceSize",
  "kFetchInstanceSize",
  "kFetchFixedArraySize",

  "kFetchMetaDataPointerTable",
};
}
#endif /* #ifndef _INCLUDE_HEAP_DUMP_MEMORY_ACCESS_REASONS_H_ */

