// Copyright 2021 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Flags: --harmony-error-cause

// Basic error
{
  let err = Error("message", { cause: "a cause" });
  assertEquals(err.cause, "a cause");
}

// Chained errors
{
  async function fail() { throw new Error("caused by fail") }

  async function doJob() {
    await fail()
      .catch(err => {
        throw new Error("Found an error", { cause: err });
      });
  }

  async function main() {
    try {
      await doJob();
    } catch (e) {
      assertEquals(e.message, "Found an error");
      assertEquals(e.cause.message, "caused by fail");
    }
  }

  main();
}
