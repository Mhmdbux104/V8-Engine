const iters = 2 ** 16;
const start = performance.now();
for (let i = 0; i < iters; i++) {
  RegExp.prototype.test_builtin_recursive_call(10);
  RegExp.prototype.test_builtin_recursive_call(10);
  RegExp.prototype.test_builtin_recursive_call(10);
  RegExp.prototype.test_builtin_recursive_call(10);
  RegExp.prototype.test_builtin_recursive_call(10);
  RegExp.prototype.test_builtin_recursive_call(10);
  RegExp.prototype.test_builtin_recursive_call(10);
  RegExp.prototype.test_builtin_recursive_call(10);
  RegExp.prototype.test_builtin_recursive_call(10);
  RegExp.prototype.test_builtin_recursive_call(10);
}
print(performance.now() - start);
