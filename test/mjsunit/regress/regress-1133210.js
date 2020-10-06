// Copyright 2008 the V8 project authors. All rights reserved.
// Redistribution and use in source and binary forms, with or without
// modification, are permitted provided that the following conditions are
// met:
//
//     * Redistributions of source code must retain the above copyright
//       notice, this list of conditions and the following disclaimer.
//     * Redistributions in binary form must reproduce the above
//       copyright notice, this list of conditions and the following
//       disclaimer in the documentation and/or other materials provided
//       with the distribution.
//     * Neither the name of Google Inc. nor the names of its
//       contributors may be used to endorse or promote products derived
//       from this software without specific prior written permission.
//
// THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
// "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
// LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
// A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
// OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
// SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
// LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
// DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
// THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
// (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
// OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

function main() {
    const v2 = Object.values(globalThis);
    const v6 = {__proto__:v2,b:-101101101101,c:"-1.00",constructor:"ass"};
    for (const v7 of v6) {
        v7[3] = v7;
        try {
            const v14 = Object.values(v7);
            const v15 = v14[5];
            const v16 = v15();
        } catch(v17) {
        }
    }
    const v22 = {__proto__:-101101101101,b:11.11};
    const v25 = Object.values(globalThis);
    const v27 = {__proto__:v25,b:-101101101101,c:101101101101,constructor:v22};
   for (const v28 of v27) {
        try {
            const v36 = Object.values(v28);
            const v37 = v36[8];
            for (let v39 = 1; v39 !== 16; v39 = v39 % 1) {
                const v40 = v37(v39);
                const v43 = {__proto__:v36,b:-101101101101,c:"-1.00",constructor:Object};
                for (const v44 of v43) {
                    try {
                        const v46 = Symbol.species;
                        const v47 = v44(1);
                        const v48 = {b:Object,valueOf:-101101101101,...v46,...v43,...v47,...v28};
                    } catch(v49) {
                    }
                }
            }
        } catch(v50) {
        }
    }
}
main();
