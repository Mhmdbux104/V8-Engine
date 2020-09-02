// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Low priority bugs with too many dupes.
__f_0 = function() {
    return __f_0.caller;
};
