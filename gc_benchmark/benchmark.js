// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

const kNumberOfClasses = 10;
const kNumberOfFields = 10;
const kNumberOfLevels = 2;
const kNumberOfObjects = 2000000;
const kNumberOfReferences = 10000000;
const kNumberOfGCs = 150;

function generateGraph(nodes, edges) {
  let classes = [];
  let objects = [];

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
        objects.push(this);
      }
    };
  }

  function generateObject(level) {
    if (level == 0) return randomString(8);
    return new classes[randomInt(classes.length)](level);
  }

  generateClasses(kNumberOfClasses, kNumberOfFields);

  let roots = [];
  while (objects.length < nodes) {
    roots.push(generateObject(kNumberOfLevels));
  }
  for (let i = 0; i < roots.length; i++) {
    for (let j = 1; j < roots.length; j *= 2) {
      roots[i].refs.push(roots[(i + j) % roots.length]);
    }
  }
  for (let i = 0; i < edges; i++) {
    let fr = randomInt(objects.length);
    let to = randomInt(objects.length);
    objects[fr].refs.push(to);
  }
  return roots;
}

let roots = generateGraph(kNumberOfObjects, kNumberOfReferences);

function benchmark() {
  console.log('Number of roots: ' + roots.length);
  console.log('Ready to start. Confirm by entering something:');
  readline();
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

runWithStack(1000, 0, roots[0]);

// Utils

function randomInt(n) {
  return Math.floor(Math.random() * n);
}

function randomString(n) {
  let chars = [];
  for (let i = 0; i < n; i++) {
    chars.push(String.fromCharCode('a'.charCodeAt(0) + randomInt(26)));
  }
  return chars.join('');
}

function logTime() {
  function pad(x) {
    return x.toString().padStart(2, "0");
  }
  let now = new Date();
  console.log(`Time ${pad(now.getHours())}:${pad(now.getMinutes())}:${pad(now.getSeconds())}`);
}
