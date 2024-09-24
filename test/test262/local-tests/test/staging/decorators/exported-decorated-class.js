// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/*---
description: Test decorator functionality.
features: [decorators]
---*/

(async function TestImportNamedDefault() {
  let C;
  await import('./modules/named-export_FIXTURE.js').then((module) => {
    C = module.C;
  });
  assert.sameValue(C.extra, 'extra');
})();

(async function TestImportExportDefault() {
  let C;
  await import('./modules/default-export_FIXTURE.js').then((module) => {
    C = module.default;
  });
  assert.sameValue(C.extra, 'extra');
})();

(async function TestImportExportNamedDoubleDecoratorError() {
  let C;
  let moduleError;
  await import('./modules/named-export-double-decorator-error_FIXTURE.js')
      .then(() => {})
      .catch((error) => {
        moduleError = error;
      })
      .then(() => {
        isError = moduleError instanceof Error;
        assert(isError);
      });
})();

(async function TestImportExportDefaultDoubleDecoratorError() {
  let C;
  let moduleError;
  await import('./modules/default-export-double-decorator-error_FIXTURE.js')
      .then(() => {})
      .catch((error) => {
        moduleError = error;
      })
      .then(() => {
        isError = moduleError instanceof Error;
        assert(isError);
      });
})();
