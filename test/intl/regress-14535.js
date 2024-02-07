// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

let hc = new Intl.DateTimeFormat("en", {hour12: false, hour: "numeric"}).resolvedOptions().hourCycle;
assertEquals("h23", hc);
