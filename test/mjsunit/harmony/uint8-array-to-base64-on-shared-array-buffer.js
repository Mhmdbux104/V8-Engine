// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --js-base-64 --allow-natives-syntax

const workerScript = `
  // Copyright <year> the V8 project authors. All rights reserved.
  // Use of this source code is governed by a BSD-style license that can be
  // found in the LICENSE file.

  onMessage = function(event) {
    const sab = event.data.buffer;
    const uint8Array = new Uint8Array(sab);
    const started = event.data.started;
    const shouldTerminate = event.data.shouldTerminate;

    const dataToWrite = [102, 111, 111, 98, 97, 114];

    // Signal that the worker is ready to start writing
    Atomics.store(started, 0, 1);
    Atomics.notify(started, 0);

    while (Atomics.load(shouldTerminate, 0) === 0) {
      for (let i = 0; i < dataToWrite.length; ++i) {
        uint8Array[i] = dataToWrite[i];
      }
      // Introduce a small pause
      for (let i = 0; i < 1000; ++i) {}
    }
    // Worker exits the loop
  };
`;

function testConcurrentSharedArrayBufferUint8ArrayToBase64() {
  const sab = new SharedArrayBuffer(6);
  const uint8ArrayMain = new Uint8Array(sab);

  // Shared memory for signaling start and termination
  const startedBuffer = new SharedArrayBuffer(4);
  const started = new Int32Array(startedBuffer);
  const shouldTerminateBuffer = new SharedArrayBuffer(4);
  const shouldTerminate = new Int32Array(shouldTerminateBuffer);

  // Create a worker
  const worker = new Worker(workerScript, {type: 'string'});

  // Send the SharedArrayBuffer and signaling buffers to the worker
  worker.postMessage(
      {buffer: sab, started: started, shouldTerminate: shouldTerminate});

  // Wait for the worker to signal that it has started writing
  Atomics.wait(started, 0, 0);
  assertEquals(Atomics.load(started, 0), 1, 'Worker did not signal readiness');

  // Give the worker a little time to write
  for (let i = 0; i < 10000; ++i) {
  }

  // Call toBase64 on the main thread's view of the SAB
  const base64String = uint8ArrayMain.toBase64();
  assertEquals(
      'Zm9vYmFy', base64String,
      'toBase64 result mismatch with concurrent writes');

  // Signal the worker to terminate
  Atomics.store(shouldTerminate, 0, 1);
  Atomics.notify(shouldTerminate, 0);

  // Terminate the worker (now it should exit its loop)
  worker.terminate();
}

// Run the test function
testConcurrentSharedArrayBufferUint8ArrayToBase64();
