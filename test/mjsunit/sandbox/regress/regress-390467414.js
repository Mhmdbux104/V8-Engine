// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --sandbox-testing

const v1 = [1e-15];
function F2(a4) {
    a4.link(v1);
}
corrupt(v1);
new F2("p");
function corrupt(obj) {
    class Memory {
        constructor() {
            let buffer = new Sandbox.MemoryView(0, 0x100000000);
            this.dataView = new DataView(buffer);
        }
        read8(addr) {
            return BigInt(this.dataView.getUint8(addr));
        }
        write8(addr, value) {
            this.dataView.setUint8(addr, Number(value));
        }
    }
    let memory = new Memory;
    function mutateBitflip(value, numBits, bitPosition) {
        let bit = 1n << bitPosition;
        return value ^ bit;
    }
    function corruptObjectAt(addr) {
        let size = Sandbox.getSizeOfObjectAt(addr);

        let oldValue = memory.read8(addr);
        newValue = mutateBitflip(oldValue, 8, 5n);
        memory.write8(addr, newValue);
        oldValue = memory.read8(addr + 14);
        newValue = mutateBitflip(oldValue, 8, 3n);
        memory.write8(addr + 14, newValue);

    }
    addr = Sandbox.getAddressOf(obj);
    corruptObjectAt(addr);
}
