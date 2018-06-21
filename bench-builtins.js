const iters = 2 ** 22;
const start = performance.now();
for (let i = 0; i < iters; i++) {
  RegExp.prototype.test_builtin_empty();
  RegExp.prototype.test_builtin_empty();
  RegExp.prototype.test_builtin_empty();
  RegExp.prototype.test_builtin_empty();
  RegExp.prototype.test_builtin_empty();
  RegExp.prototype.test_builtin_empty();
  RegExp.prototype.test_builtin_empty();
  RegExp.prototype.test_builtin_empty();
  RegExp.prototype.test_builtin_empty();
  RegExp.prototype.test_builtin_empty();
}
print(performance.now() - start);
