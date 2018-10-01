// Copyright 2018 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// flags: --no-liftoff --no-wasm-tier-up

load("test/mjsunit/wasm/wasm-constants.js");
load("test/mjsunit/wasm/wasm-module-builder.js");

const kSequenceLength = 100;
const kSequenceStart = 0;

function toUleb32(val) {
    let bytes = [];
    while (true) {
        let v = val & 0xff;
        val = val >>> 7;
        if (val == 0) {
            bytes.push(v);
            break;
        }
        bytes.push(v | 0x80);
    }
    return bytes;
}

function toSleb32(val) {
    let result = [];
    while (true) {
        let v = val & 0x7f;
        val = val >> 7;
        let msbIsSet = (v & 0x40) || false;
        if (((val == 0) && !msbIsSet) || ((val == -1) && msbIsSet)) {
            result.push(v);
            break;
        }
        result.push(v | 0x80);
    }
    return result;
}

function generateSwitchFunction(builder, name, no_cases, no_int_locals, no_fp_locals) {
    const kArgSequenceStart = 0;
    const kArgSequenceLenght = 1;
    const kLocalEndPosition = 2;
    const kIntLocalOffset = 3;
    const kFpLocalOffset = kIntLocalOffset + no_int_locals;

    function generateSwitchCase(no_cases, codegen_case) {
        let code = [];
        // Generate enough blocks as jump targets, including default.
        for (let i = 0; i < no_cases + 1; i++) {
            code.push(kExprBlock, kWasmStmt);
        }
        // Actual block with switch.
        code.push(kExprBlock, kWasmStmt,
            // Load switch case to take.
            kExprGetLocal, kArgSequenceStart,
            kExprI32LoadMem8U, 0, 0,
            kExprBrTable, ...toUleb32(no_cases));
        for (let i = 0; i < no_cases + 1; i++) {
            code.push(...toUleb32(i));
        }
        code.push(kExprEnd);
        for (let i = 0; i < no_cases; i++) {
            code.push(kExprI32Const, ...toSleb32(kSequenceLength + 1), kExprI32LoadMem, 0, 0, ...codegen_case(i), kExprBr, ...toUleb32(no_cases - i), kExprEnd);
        }
        // Default case.
        code.push(kTrapUnreachable, kExprEnd);
        return code;
    }

    function sumLocals(start, count, addcode) {
        let code = [];
        for (let i = start; i < start + count; i++) {
            code.push(kExprGetLocal, ...toUleb32(i), ...addcode);
        }
        return code;
    }

    function generateCase(case_no) {
        if (case_no % (no_int_locals + no_fp_locals) > no_int_locals) {
            // Float case
            let local = kFpLocalOffset + case_no % no_fp_locals;
            return [kExprF32UConvertI32, kExprGetLocal, ...toUleb32(local), kExprF32Add, kExprF32Const, 0x3f, 0x80, 0x00, 0x00, kExprF32Add, kExprSetLocal, ...toUleb32(local)];
        } else {
            // Integer case
            let local = kIntLocalOffset + case_no % no_int_locals
            return [kExprGetLocal, ...toUleb32(local), kExprI32Const, 1, kExprI32Add, kExprI32Add, kExprSetLocal, ...toUleb32(local)];
        }
    }

    let body = [
        kExprBlock, kWasmI32,
        ...[kExprBlock, kWasmStmt,
            kExprGetLocal, kArgSequenceStart,
            kExprGetLocal, kArgSequenceLenght,
            kExprI32Add,
            kExprSetLocal, kLocalEndPosition,
            ...[kExprLoop, kWasmStmt,
                // Check for end of loop condition.
                kExprGetLocal, kArgSequenceStart,
                kExprGetLocal, kLocalEndPosition,
                kExprI32GeU,
                kExprBrIf, 1,
                // Generate switch
                ...generateSwitchCase(no_cases, generateCase),
                // Increment to next position.
                kExprGetLocal, kArgSequenceStart,
                kExprI32Const, 1,
                kExprI32Add,
                kExprSetLocal, kArgSequenceStart,
                // Next round of loop
                kExprBr, 0,
                kExprEnd
            ],
            kExprEnd
        ],
        // Sum the locals up to use them
        kExprI32Const, 0,
        ...sumLocals(kIntLocalOffset, no_int_locals, [kExprI32Add]),
        ...sumLocals(kFpLocalOffset, no_fp_locals, [kExprI32UConvertF32, kExprI32Add]),
        kExprEnd
    ];
    builder.addFunction(name, kSig_i_ii)
        .addLocals({
            i32_count: 1 + no_int_locals,
            f32_count: no_fp_locals
        })
        .addBody(body)
        .exportAs(name);
}

function runConfiguration(cases, repeats, no_int_locals, no_float_locals, sequenceGen) {
    let builder = new WasmModuleBuilder();

    builder.addMemory(1, 1, false);
    builder.exportMemoryAs("mem");

    generateSwitchFunction(builder, "switch_test", cases, no_int_locals, no_float_locals);

    let module = new WebAssembly.Module(builder.toBuffer());
    let instance = new WebAssembly.Instance(module);
    let ta = new Uint8Array(instance.exports.mem.buffer);
    sequenceGen(ta, cases, no_int_locals, no_float_locals);

    let perf = [];
    for (let t = 0; t < repeats; t++) {
        let start = performance.now();
        for (let k = 0; k < 1000000; k++) {
            instance.exports.switch_test(kSequenceStart, kSequenceLength);
        }
        perf.push(performance.now() - start);
    }
    return perf.reduce((a, b) => a + b) / perf.length;
}

function all(ta, no_cases, no_int_locals, no_float_locals) {
    for (let i = 0; i < kSequenceLength; i++) {
        ta[i] = i % no_cases;
    }
}


function allInt(ta, no_cases, no_int_locals, no_float_locals) {
    let case_no = 0;
    for (let i = 0; i < kSequenceLength; i++, case_no++) {
        if (case_no % (no_int_locals + no_float_locals) >= no_int_locals) {
            case_no += no_float_locals;
        }
        if (case_no >= no_cases) {
            case_no = 0;
        }
        ta[i] = case_no;
    }
}

function oneInt(ta, no_cases, no_int_locals, no_float_locals) {
    for (let i = 0; i < kSequenceLength; i++) {
        ta[i] = 0;
    }
}

function allFloat(ta, no_cases, no_int_locals, no_float_locals) {
    let case_no = 0;
    for (let i = 0; i < kSequenceLength; i++, case_no++) {
        if (case_no % (no_int_locals + no_float_locals) < no_int_locals) {
            case_no += no_int_locals;
        }
        if (case_no >= no_cases) {
            case_no = no_int_locals;
        }
        ta[i] = case_no;
    }
}

function oneFloat(ta, no_cases, no_int_locals, no_float_locals) {
    for (let i = 0; i < kSequenceLength; i++) {
        ta[i] = no_int_locals;
    }
}

// runConfiguration(255, 10, 16, 16, all);
// runConfiguration(255, 10, 16, 16, allInt);
// runConfiguration(255, 10, 16, 16, oneInt);
// runConfiguration(255, 10, 16, 16, allFloat);
// runConfiguration(255, 10, 16, 16, oneFloat);

// let data = [];
// for (let i = 1; i <= 16; i++) {
//     data[i] = [];
//     for (let f = 1; f <= 16; f++) {
//         data[i][f] = runConfiguration(255, 3, i, f, allFloat);
//     }
//     print(data[i]);
// }

// let data = [];
// let i = 16;
// data[i] = [];
// for (let f = 0; f <= 32; f++) {
//     data[i][f] = runConfiguration(255, 3, i, f, allFloat);
// }
// print(data[i]);

runConfiguration(16, 1, 11, 0, allInt)
