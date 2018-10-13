// Copyright 2017 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.
//
// TODO(eholk): Once we have stable test IDs, use those as the key instead.
// See https://github.com/WebAssembly/spec/issues/415
//
// Flags: --expose-wasm --allow-natives-syntax

const known_failures = {
  // Enter failing tests like follows:
  // "'WebAssembly.Instance.prototype.exports' accessor property":
  //  'https://bugs.chromium.org/p/v8/issues/detail?id=5507',
  'memory/grow.any.js - Missing arguments' : 'BUG',
  'memory/grow.any.js - Branding' : 'BUG',
  'memory/grow.any.js - Out-of-range argument: undefined' : 'BUG',
  'memory/grow.any.js - Out-of-range argument: NaN' : 'BUG',
  'memory/grow.any.js - Out-of-range argument: Infinity' : 'BUG',
  'memory/grow.any.js - Out-of-range argument: -Infinity' : 'BUG',
  'memory/grow.any.js - Out-of-range argument: -1' : 'BUG',
  'memory/grow.any.js - Out-of-range argument: 4294967296' : 'BUG',
  'memory/grow.any.js - Out-of-range argument: 68719476736' : 'BUG',
  'memory/grow.any.js - Out-of-range argument: 0x100000000' : 'BUG',
  'memory/grow.any.js - Out-of-range argument: [object Object]' : 'BUG',
  'memory/constructor.any.js - Invalid descriptor argument' : 'BUG',
  'memory/constructor.any.js - Undefined initial value in descriptor' : 'BUG',
  'memory/constructor.any.js - Out-of-range initial value in descriptor: NaN' : 'BUG',
  'memory/constructor.any.js - Out-of-range maximum value in descriptor: NaN' : 'BUG',
  'memory/constructor.any.js - Out-of-range initial value in descriptor: Infinity' : 'BUG',
  'memory/constructor.any.js - Out-of-range maximum value in descriptor: Infinity' : 'BUG',
  'memory/constructor.any.js - Out-of-range initial value in descriptor: -Infinity' : 'BUG',
  'memory/constructor.any.js - Out-of-range maximum value in descriptor: -Infinity' : 'BUG',
  'memory/constructor.any.js - Out-of-range initial value in descriptor: -1' : 'BUG',
  'memory/constructor.any.js - Out-of-range maximum value in descriptor: -1' : 'BUG',
  'memory/constructor.any.js - Out-of-range initial value in descriptor: 4294967296' : 'BUG',
  'memory/constructor.any.js - Out-of-range maximum value in descriptor: 4294967296' : 'BUG',
  'memory/constructor.any.js - Out-of-range initial value in descriptor: 68719476736' : 'BUG',
  'memory/constructor.any.js - Out-of-range maximum value in descriptor: 68719476736' : 'BUG',
  'memory/constructor.any.js - Proxy descriptor' : 'BUG',
  'interface.any.js - WebAssembly.validate' : 'BUG',
  'interface.any.js - WebAssembly.compile' : 'BUG',
  'interface.any.js - WebAssembly.instantiate' : 'BUG',
  'interface.any.js - WebAssembly.Module.exports' : 'BUG',
  'interface.any.js - WebAssembly.Module.imports' : 'BUG',
  'interface.any.js - WebAssembly.Module.customSections' : 'BUG',
  'interface.any.js - WebAssembly.Instance.exports' : 'BUG',
  'interface.any.js - WebAssembly.Memory.grow' : 'BUG',
  'interface.any.js - WebAssembly.Memory.buffer' : 'BUG',
  'interface.any.js - WebAssembly.Table.grow' : 'BUG',
  'interface.any.js - WebAssembly.Table.get' : 'BUG',
  'interface.any.js - WebAssembly.Table.set' : 'BUG',
  'interface.any.js - WebAssembly.Table.length' : 'BUG',
  'interface.any.js - WebAssembly.Global.valueOf' : 'BUG',
  'interface.any.js - WebAssembly.Global.value' : 'BUG',
  'table/grow.any.js - Missing arguments' : 'BUG',
  'table/grow.any.js - Branding' : 'BUG',
  'table/grow.any.js - Basic' : 'BUG',
  'table/grow.any.js - Reached maximum' : 'BUG',
  'table/grow.any.js - Exceeded maximum' : 'BUG',
  'table/grow.any.js - Out-of-range argument: undefined' : 'BUG',
  'table/grow.any.js - Out-of-range argument: NaN' : 'BUG',
  'table/grow.any.js - Out-of-range argument: Infinity' : 'BUG',
  'table/grow.any.js - Out-of-range argument: -Infinity' : 'BUG',
  'table/grow.any.js - Out-of-range argument: -1' : 'BUG',
  'table/grow.any.js - Out-of-range argument: 4294967296' : 'BUG',
  'table/grow.any.js - Out-of-range argument: 68719476736' : 'BUG',
  'table/grow.any.js - Out-of-range argument: 0x100000000' : 'BUG',
  'table/grow.any.js - Out-of-range argument: [object Object]' : 'BUG',
  'table/grow.any.js - Stray argument' : 'BUG',
  'table/get-set.any.js - Missing arguments: get' : 'BUG',
  'table/get-set.any.js - Branding: get' : 'BUG',
  'table/get-set.any.js - Branding: set' : 'BUG',
  'table/get-set.any.js - Basic' : 'BUG',
  'table/get-set.any.js - Growing' : 'BUG',
  'table/get-set.any.js - Setting out-of-bounds' : 'BUG',
  'table/get-set.any.js - Setting non-function' : 'BUG',
  'table/get-set.any.js - Setting non-wasm function' : 'BUG',
  'table/get-set.any.js - Setting non-wasm arrow function' : 'BUG',
  'table/get-set.any.js - Getting out-of-range argument: undefined' : 'BUG',
  'table/get-set.any.js - Setting out-of-range argument: undefined' : 'BUG',
  'table/get-set.any.js - Getting out-of-range argument: NaN' : 'BUG',
  'table/get-set.any.js - Setting out-of-range argument: NaN' : 'BUG',
  'table/get-set.any.js - Getting out-of-range argument: Infinity' : 'BUG',
  'table/get-set.any.js - Setting out-of-range argument: Infinity' : 'BUG',
  'table/get-set.any.js - Getting out-of-range argument: -Infinity' : 'BUG',
  'table/get-set.any.js - Setting out-of-range argument: -Infinity' : 'BUG',
  'table/get-set.any.js - Getting out-of-range argument: -1' : 'BUG',
  'table/get-set.any.js - Setting out-of-range argument: -1' : 'BUG',
  'table/get-set.any.js - Getting out-of-range argument: 4294967296' : 'BUG',
  'table/get-set.any.js - Setting out-of-range argument: 4294967296' : 'BUG',
  'table/get-set.any.js - Getting out-of-range argument: 68719476736' : 'BUG',
  'table/get-set.any.js - Setting out-of-range argument: 68719476736' : 'BUG',
  'table/get-set.any.js - Getting out-of-range argument: 0x100000000' : 'BUG',
  'table/get-set.any.js - Setting out-of-range argument: 0x100000000' : 'BUG',
  'table/get-set.any.js - Getting out-of-range argument: [object Object]' : 'BUG',
  'table/get-set.any.js - Setting out-of-range argument: [object Object]' : 'BUG',
  'table/constructor.any.js - Undefined initial value in descriptor' : 'BUG',
  'table/constructor.any.js - Out-of-range initial value in descriptor: NaN' : 'BUG',
  'table/constructor.any.js - Out-of-range maximum value in descriptor: NaN' : 'BUG',
  'table/constructor.any.js - Out-of-range initial value in descriptor: Infinity' : 'BUG',
  'table/constructor.any.js - Out-of-range maximum value in descriptor: Infinity' : 'BUG',
  'table/constructor.any.js - Out-of-range initial value in descriptor: -Infinity' : 'BUG',
  'table/constructor.any.js - Out-of-range maximum value in descriptor: -Infinity' : 'BUG',
  'table/constructor.any.js - Out-of-range initial value in descriptor: -1' : 'BUG',
  'table/constructor.any.js - Out-of-range maximum value in descriptor: -1' : 'BUG',
  'table/constructor.any.js - Out-of-range initial value in descriptor: 4294967296' : 'BUG',
  'table/constructor.any.js - Out-of-range maximum value in descriptor: 4294967296' : 'BUG',
  'table/constructor.any.js - Out-of-range initial value in descriptor: 68719476736' : 'BUG',
  'table/constructor.any.js - Out-of-range maximum value in descriptor: 68719476736' : 'BUG',
  'table/constructor.any.js - Proxy descriptor' : 'BUG',
  'module/customSections.any.js - Missing arguments' : 'BUG',
  'module/customSections.any.js - Custom sections with U+FFFD' : 'BUG',
  'global/constructor.any.js - i64 with default' : 'BUG',
  'global/value-get-set.any.js - i64 with default' : 'BUG',
  'global/value-get-set.any.js - Calling setter without argument' : 'BUG',
};

const root = 'test/wasm-js/test/js-api/';

const tests = [
  'memory/toString.any.js',
  'memory/grow.any.js',
  'memory/buffer.any.js',
  'memory/constructor.any.js',
  'interface.any.js',
  'table/length.any.js',
  'table/toString.any.js',
  'table/grow.any.js',
  'table/get-set.any.js',
  'table/constructor.any.js',
  'constructor/instantiate.any.js',
  'constructor/validate.any.js',
  'constructor/instantiate-bad-imports.any.js',
  'constructor/compile.any.js',
  'module/imports.any.js',
  'module/toString.any.js',
  'module/exports.any.js',
  'module/customSections.any.js',
  'module/constructor.any.js',
  'global/valueOf.any.js',
  'global/toString.any.js',
  'global/constructor.any.js',
  'global/value-get-set.any.js',
  'instance/constructor-bad-imports.any.js',
  'instance/toString.any.js',
  'instance/exports.any.js',
  'instance/constructor.any.js',
];

function insertTestName(realm, filename) {
  Realm.eval(realm, `const testname = '${filename}';`);
}

function insertKnownFailures(realm) {
  const script = 'const known_failures = ' + JSON.stringify(known_failures);
  Realm.eval(realm, script);
}

function evalFileInRealm(realm, filename) {
  print(`   Loading script: ${filename}`);
  Realm.eval(realm, read(filename), filename);
}

let all_failures = [];
let all_unexpected_successes = [];

const all_tests_promise = tests.reduce((promise, filename) => {
  return promise.then(async () => {
    try {
      const full_path = root + filename;
      print(`+++ Running ${filename}`);
      const realm = Realm.create();

      insertTestName(realm, filename);
      insertKnownFailures(realm);
      evalFileInRealm(realm, 'test/mjsunit/mjsunit.js');
      evalFileInRealm(realm, 'test/mjsunit/wasm/testharness.js');

      const contents = read(full_path);
      const regex = /META: script=(.*)/g;
      let match;
      while ((match = regex.exec(contents)) !== null) {
        const wpt_root = '/wasm/jsapi/';
        let script = match[1];
        if (match[1].indexOf(wpt_root) === 0) {
          // Matched an absolute path, strip the root and replace it with our
          // local root.
          script = root + script.slice(wpt_root.length);
        } else if (script !== '/') {
          // Matched a relative path, prepend this test's directory.
          const lastSlash = full_path.lastIndexOf('/');
          const directory = full_path.slice(0, lastSlash + 1);
          script = directory + script;
        } else {
          throw new Error(`Unexpected absolute path for script: ${script}`);
        }

        evalFileInRealm(realm, script);
      }

      print('   Running main test script...');
      Realm.eval(realm, contents, filename);

      const {failures, unexpected_successes} =
          await Realm.eval(realm, 'waitForLastPromise()');

      print(`--- Finished ${filename}`);
      Realm.dispose(realm);

      all_failures = [...all_failures, ...failures];
      all_unexpected_successes =
          [...all_unexpected_successes, ...unexpected_successes];
    } catch(error) {
      print(`Exception thrown running test: ${error}`);
    }
  });
}, Promise.resolve());

assertPromiseResult(all_tests_promise, _ => {
  if (all_failures.length > 0) {
    let unexpected = false;
    print("Some tests FAILED:");
    for (const failure of all_failures.values()) {
      if (known_failures[failure]) {
        print(`  ${failure} [KNOWN: ${known_failures[failure]}]`);
      } else {
        print(`  ${failure}`);
        unexpected = true;
      }
    }
    if (all_unexpected_successes.length > 0) {
      unexpected = true;
      print("");
      print("Unexpected successes:");
      for (const unexpected_success of all_unexpected_successes.values()) {
        print(`  ${unexpected_success}`);
      }
      print("Some tests SUCCEEDED but were known failures. If you've fixed " +
            "the bug, please remove the test from the known failures list.")
    }
    if (unexpected) {
      print("\n");
      print("   #############################################################");
      print("   #                                                           #");
      print("   # Unexpected outcome. Did you forget to run 'gclient sync'? #");
      print("   #                                                           #");
      print("   #############################################################");
      print("\n");
      assertUnreachable("Unexpected outcome");
    }
  }
});
