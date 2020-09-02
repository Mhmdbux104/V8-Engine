// These statements might come from a CrashTest.
print("v8-foozzie source: some/file/name");
print('v8-foozzie source: some/file/name');

function foo(__v_0) {
  // This is an unsupported language feature.
  return 1 in foo.arguments;
}

// This leads to precision differences in optimized code.
print(192 ** -0.5);

// Low priority bugs with too many dupes.
__f_0 = function() {
    return __f_0.caller;
};
