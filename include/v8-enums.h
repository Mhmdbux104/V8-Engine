// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

#ifndef INCLUDE_V8_ENUMS_H_
#define INCLUDE_V8_ENUMS_H_

namespace v8 {

enum MessageErrorLevel {
  kMessageLog = (1 << 0),
  kMessageDebug = (1 << 1),
  kMessageInfo = (1 << 2),
  kMessageError = (1 << 3),
  kMessageWarning = (1 << 4),
  kMessageAll = kMessageLog | kMessageDebug | kMessageInfo | kMessageError |
                kMessageWarning,
};

}  // namespace v8

#endif  // INCLUDE_V8_ENUMS_H_
