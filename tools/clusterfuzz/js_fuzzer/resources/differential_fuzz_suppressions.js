
// Don't breach stack limit in differential fuzzing as it leads to
// early bailout.
runNearStackLimit = function(f) {
  try {
    f();
  } catch (e) {}
};
