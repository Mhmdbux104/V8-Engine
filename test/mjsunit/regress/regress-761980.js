// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --preparser-scope-analysis

// The bug was that the conditions triggering a bailout occur in a context where
// we're not generating data anyway (inside an arrow function). (This needs to
// be at top level.)
x => { (y=eval()) => {} }
