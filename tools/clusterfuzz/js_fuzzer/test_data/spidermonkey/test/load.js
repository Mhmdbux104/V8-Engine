load('load1.js');
loadRelativeToScript('load2.js');
console.log('load.js');

if (!ok)
  throw new Error(`Assertion failed: Some text`);

print("Assertion failed: Some text");
