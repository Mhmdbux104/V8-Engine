// Copyright 2023 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

"use strict";

const RUN_COUNT = 52;
const WARMUP_RUN_COUNT = 2;
const NODE_COUNT = 2 ** 15;
// Make sure the set of generated trees is stable on each execution.
const SEED = 0;
console = console || {
  log: (arg) => debug(arg)
}

class Node {
  constructor(value) {
    this.value = value;
    this.left = null;
    this.right = null;
  }
}

class BinaryTree {
  constructor() {
    this.root = null;
  }

  insert(value) {
    if (this.root) {
      this.#insert(this.root, value);
    } else {
      this.root = new Node(value);
    }
  }

  #insert(node, value) {
    if (value < node.value) {
      if (node.left) {
        this.#insert(node.left, value);
      } else {
        node.left = new Node(value);
      }
    } else {
      if (node.right) {
        this.#insert(node.right, value);
      } else {
        node.right = new Node(value);
      }
    }
  }

  search(value) {
    return this.#search(this.root, value);
  }

  #search(node, value) {
    if (node === null) {
      return null;
    }
    if (value === node.value) {
      return node;
    } else if (value < node.value) {
      return this.#search(node.left, value);
    } else {
      return this.#search(node.right, value);
    }
  }
}

// https://stackoverflow.com/questions/521295/seeding-the-random-number-generator-in-javascript
function mulberry32(a) {
  return function() {
    var t = a += 0x6D2B79F5;
    t = Math.imul(t ^ t >>> 15, t | 1);
    t ^= t + Math.imul(t ^ t >>> 7, t | 61);
    return ((t ^ t >>> 14) >>> 0) / 4294967296;
  }
}

const random = mulberry32(SEED);

// https://stackoverflow.com/questions/2450954/how-to-randomize-shuffle-a-javascript-array
function shuffle(array) {
  let currentIndex = array.length, randomIndex;

  // While there remain elements to shuffle.
  while (currentIndex != 0) {
    // Pick a remaining element.
    randomIndex = Math.floor(random() * currentIndex);
    currentIndex--;

    // And swap it with the current element.
    [array[currentIndex], array[randomIndex]] =
        [array[randomIndex], array[currentIndex]];
  }

  return array;
}

let values = [...Array(NODE_COUNT).keys()].map(BigInt);

function run() {
  let tree = new BinaryTree();
  for (const value of values) {
    tree.insert(value);
  }

  for (const value of values) {
    tree.search(value);
  }
}

function measure() {
  shuffle(values);
  const startTime = +new Date().getTime();
  run();
  const endTime = +new Date().getTime();
  return (endTime - startTime) * 1000;
}

const times = [...Array(RUN_COUNT).keys()].map(measure).slice(WARMUP_RUN_COUNT);
const mean = times.reduce((s, x) => s + x) / times.length;
const variance =
    times.reduce((s, x) => s + (x - mean) ** 2) / (times.length - 1);
const std = Math.sqrt(variance);
console.log(`${mean} us +- ${std} us`);
