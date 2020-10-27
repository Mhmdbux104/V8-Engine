// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef V8_TEST_INSPECTOR_UTILS_H_
#define V8_TEST_INSPECTOR_UTILS_H_

#include <vector>

#include "include/v8-inspector.h"
#include "include/v8.h"
#include "src/base/macros.h"

namespace v8 {
namespace internal {

V8_EXPORT_PRIVATE std::vector<uint8_t> ToBytes(v8::Isolate*,
                                               v8::Local<v8::String>);

V8_EXPORT_PRIVATE v8::Local<v8::String> ToV8String(v8::Isolate*, const char*);

V8_EXPORT_PRIVATE v8::Local<v8::String> ToV8String(v8::Isolate*,
                                                   const std::vector<uint8_t>&);

V8_EXPORT_PRIVATE v8::Local<v8::String> ToV8String(v8::Isolate*,
                                                   const std::string&);

V8_EXPORT_PRIVATE v8::Local<v8::String> ToV8String(
    v8::Isolate*, const std::vector<uint16_t>&);

V8_EXPORT_PRIVATE v8::Local<v8::String> ToV8String(
    v8::Isolate*, const v8_inspector::StringView&);

V8_EXPORT_PRIVATE std::vector<uint16_t> ToVector(v8::Isolate*,
                                                 v8::Local<v8::String>);

V8_EXPORT_PRIVATE std::vector<uint16_t> ToVector(
    const v8_inspector::StringView&);

}  // namespace internal
}  // namespace v8

#endif  //  V8_TEST_INSPECTOR_UTILS_H_
