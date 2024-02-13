// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const originalFetch = globalThis.fetch;
export async function fetch(url, settings) {
  const timeout = settings?.timeout ?? 1000;
  return new Promise((resolve, reject) => {
    setTimeout(() => reject(new Error("fetch timed out")), timeout);
    originalFetch(url, settings).then(resolve, reject)
  })
}
