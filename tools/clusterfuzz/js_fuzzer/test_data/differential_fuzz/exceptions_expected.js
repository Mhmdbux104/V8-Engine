// Original: differential_fuzz/exceptions.js
try {
  let __v_0 = boom;
} catch (e) {
  __caught++;
}

/* DifferentialFuzzMutator: Print variables and exceptions from section */
try {
  print("Hash: " + __hash);
  print("Caught: " + __caught);
} catch (e) {}