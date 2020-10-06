// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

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
