// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const kNumberOfClasses = 10;
const kNumberOfFields = 10;
const kNumberOfLevels = 2;
const kNumberOfObjects = 2000000;
const kNumberOfReferences = 10000000;
const kNumberOfGCs = 10;
const kInteractive = arguments ? arguments.indexOf("interactive") != -1 : false;
const kYoungGC = arguments ? arguments.indexOf("young") != -1 : false;

// Utils

let randomInt = (function() {
  let randomSequence = 1;
  return function (n) {
    randomSequence = (randomSequence * 42) % 1202471;
    return randomSequence % n;
  };
})();

function randomString(n) {
  let result = '';
  for (let i = 0; i < n; i++) {
    result += (String.fromCharCode('a'.charCodeAt(0) + randomInt(26)));
  }
  return result;
}

function randomArray(n) {
  let result = new Array(n);
  for (let i = 0; i < n; i++) {
    result[i] = randomInt(26);
  }
  return result;
}

function logTime() {
  function pad(x) {
    return x.toString().padStart(2, "0");
  }
  let now = new Date();
  console.log(`Time ${pad(now.getHours())}:${pad(now.getMinutes())}:${pad(now.getSeconds())}`);
}

function generateGraph(nodes, edges) {
  let classes = [];
  let objects = new Array(nodes).fill(null);
  let objectCount = 0;

  function generateClasses(numberOfClasses, numberOfFields) {
    for (let i = 0; i < numberOfClasses; i++) {
      classes.push(generateClass(numberOfFields));
    }
  }

  function generateClass(numberOfFields) {
    let names = [];
    for (let i = 0; i < numberOfFields; i++) {
      names.push(randomString(10));
    }
    return class {
      constructor(level) {
        for (let name of names) {
          this[name] = generateObject(level - 1);
        }
        this.refs = [];
        objects[objectCount++] = this;
      }
    };
  }

  function generateObject(level) {
    if (level == 0) return randomArray(8);
    return new classes[randomInt(classes.length)](level);
  }

  generateClasses(kNumberOfClasses, kNumberOfFields);

  let roots = [];
  while (objectCount < nodes) {
    roots.push(generateObject(kNumberOfLevels));
  }
  return roots;
  /*
  for (let i = 0; i < roots.length; i++) {
    for (let j = 1; j < roots.length; j *= 2) {
      roots[i].refs.push(roots[(i + j) % roots.length]);
    }
  }
  for (let i = 0; i < edges; i++) {
    let fr = randomInt(roots.length);
    let to = randomInt(roots.length);
    roots[fr].refs.push(to);
  }
  return roots;*/
}

let roots = generateGraph(kNumberOfObjects, kNumberOfReferences);

function benchmark() {
  if (kInteractive) {
    console.log('Press enter to start full GCs');
    readline();
  }
  for (let i = 0; i < kNumberOfGCs; i++) {
    logTime();
    console.log(`GC #${i + 1}`);
    gc();
  }
  logTime();
}

function runWithStack(targetDepth, currentDepth, currentRoot) {
  if (targetDepth === currentDepth) {
    benchmark();
  } else {
    runWithStack(targetDepth, currentDepth + 1, roots[randomInt(roots.length)]);
  }
}

if (!kYoungGC) {
  runWithStack(1000, 0, roots[0]);
}
