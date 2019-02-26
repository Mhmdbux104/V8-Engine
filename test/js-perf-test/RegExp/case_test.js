// Copyright 2019 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

function ConstCaseInsenstiveTest() {
  /[a-t]/i.test("abCdefgzabCdefgzabCdefgzabCdefgzabCdefgzabCdefgzabCdefgzabCdefgz");
}

const icre = /[a-t]/i;
function GlobalConstCaseInsenstiveRegExpTest() {
  icre.test("abCdefgzabCdefgzabCdefgzabCdefgzabCdefgzabCdefgzabCdefgzabCdefgz");
}

var benchmarks = [ [ConstCaseInsenstiveTest, () => {}],
                   [GlobalConstCaseInsenstiveRegExpTest, () => {}],
                 ];
createBenchmarkSuite("CaseInsenstiveTest");
