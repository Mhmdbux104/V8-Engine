// Original: differential_fuzz/suppressions.js
print(
/* DifferentialFuzzSuppressions: Replaced magic string */
"v***************e: some/file/name");
print(
/* DifferentialFuzzSuppressions: Replaced magic string */
"v***************e: some/file/name");

function foo(__v_0) {
  return 1 in
  /* DifferentialFuzzSuppressions: Replaced .arguments */
  __v_0;
}

print(
/* DifferentialFuzzSuppressions: Replaced ** */
192 + -0.5);

__f_0 = function () {
  return __f_0.caller;
};