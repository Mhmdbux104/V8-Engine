// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

(new Intl.DateTimeFormat("en", { hour: 'numeric', timeZone: 'UTC' }))
.formatRangeToParts(-1e-15, 1);
