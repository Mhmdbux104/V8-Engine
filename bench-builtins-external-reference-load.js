const iters = 2 ** 22;
const start = performance.now();
for (let i = 0; i < iters; i++) {
  RegExp.prototype.test_builtin_external_reference_load();
  RegExp.prototype.test_builtin_external_reference_load();
  RegExp.prototype.test_builtin_external_reference_load();
  RegExp.prototype.test_builtin_external_reference_load();
  RegExp.prototype.test_builtin_external_reference_load();
  RegExp.prototype.test_builtin_external_reference_load();
  RegExp.prototype.test_builtin_external_reference_load();
  RegExp.prototype.test_builtin_external_reference_load();
  RegExp.prototype.test_builtin_external_reference_load();
  RegExp.prototype.test_builtin_external_reference_load();
}
print(performance.now() - start);
