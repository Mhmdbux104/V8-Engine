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
// STDERR:
// #
// # Fatal error in ../../src/compiler/verifier.cc, line 1508
// # Check failed: NodeProperties::GetType(node).Equals( NodeProperties::GetType(input)).
// #
// #
// #
// #FailureMessage Object: 0xff809750
// ==== C stack trace ===============================
//     /home/varas/fuzzbuild/d8(+0x4fa7d5) [0x56b447d5]
//     /home/varas/fuzzbuild/d8(+0x4f9203) [0x56b43203]
//     /home/varas/fuzzbuild/d8(+0x4eb556) [0x56b35556]
//     /home/varas/fuzzbuild/d8(+0x2166a63) [0x587b0a63]
//     /home/varas/fuzzbuild/d8(+0x2168b88) [0x587b2b88]
//     /home/varas/fuzzbuild/d8(+0x1def68a) [0x5843968a]
//     /home/varas/fuzzbuild/d8(+0x1def16e) [0x5843916e]
//     /home/varas/fuzzbuild/d8(+0x1debc52) [0x58435c52]
//     /home/varas/fuzzbuild/d8(+0x1deb58b) [0x5843558b]
//     /home/varas/fuzzbuild/d8(+0x681857) [0x56ccb857]
//     /home/varas/fuzzbuild/d8(+0x68e193) [0x56cd8193]
//     /home/varas/fuzzbuild/d8(+0x692f00) [0x56cdcf00]
//     /home/varas/fuzzbuild/d8(+0x134b6bb) [0x579956bb]
//     /home/varas/fuzzbuild/d8(+0x13422e9) [0x5798c2e9]
//     /home/varas/fuzzbuild/d8(+0x1341d30) [0x5798bd30]
//     /home/varas/fuzzbuild/d8(+0x226d957) [0x588b7957]
//     /home/varas/fuzzbuild/d8(+0x22084f2) [0x588524f2]
//     /home/varas/fuzzbuild/d8(+0x22083d2) [0x588523d2]
//     /home/varas/fuzzbuild/d8(+0x22065b8) [0x588505b8]
//     /home/varas/fuzzbuild/d8(+0x22063e5) [0x588503e5]
//     /home/varas/fuzzbuild/d8(+0x8cf87a) [0x56f1987a]
//     /home/varas/fuzzbuild/d8(+0x8cefdb) [0x56f18fdb]
//     /home/varas/fuzzbuild/d8(+0x5231d2) [0x56b6d1d2]
//     /home/varas/fuzzbuild/d8(+0x42a122) [0x56a74122]
//     /home/varas/fuzzbuild/d8(+0x4466aa) [0x56a906aa]
//     /home/varas/fuzzbuild/d8(+0x44b815) [0x56a95815]
//     /home/varas/fuzzbuild/d8(+0x44eaf6) [0x56a98af6]
//     /lib32/libc.so.6(__libc_start_main+0xf1) [0xf7c98f21]
