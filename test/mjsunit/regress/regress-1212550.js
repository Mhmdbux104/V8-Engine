// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --allow-natives-syntax

function main() {
  const v3 = [13.37];
  const v5 = `
          let v6 = 0;
      let v7 = 7;
          do {
                    %VerifyType(v7);
                            const v8 = v7++;
                                    const v9 = v6++;
                                        } while (v6 < 1337);
              v3;
          `;
          const v10 = v5.slice(String,-4.0);
          const v12 = eval(v10);
}
%PrepareFunctionForOptimization(main);
main();
%OptimizeFunctionOnNextCall(main);
main();
