// Copyright 2024 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/*---
description: Test exported decorated classes.
features: [decorators]
---*/

(async function TestImportNamedDefault() {
  let C;
  let D;
  await import('./modules/named-export_FIXTURE.js').then((module) => {
    C = module.C;
    D = module.D;
  });
  assert.sameValue(C.extra, 'extra');
  assert.sameValue(D.extra, 'extra');
})();

(async function TestImportExportDefaultDecoratorAfter() {
  let C;
  await import('./modules/default-export-decorator-after_FIXTURE.js')
      .then((module) => {
        C = module.default;
      });
  assert.sameValue(C.extra, 'extra');
})();

(async function TestImportExportDefaultDecoratorBefore() {
  let C;
  await import('./modules/default-export-decorator-before_FIXTURE.js')
      .then((module) => {
        C = module.default;
      });
  assert.sameValue(C.extra, 'extra');
})();

(async function TestImportExportDefault() {
  let C;
  await import('./modules/default-export-decorator-after_FIXTURE.js')
      .then((module) => {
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
