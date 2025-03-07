// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview Closure remover.
 */

const babelTemplate = require('@babel/template').default;
const babelTypes = require('@babel/types');

const common = require('./common.js');
const mutator = require('./mutator.js');
const random = require('../random.js');

class ClosureRemover extends mutator.Mutator {

  get visitor() {
    const thisMutator = this;
    return {
      
    };
  }
}

module.exports = {
  ClosureRemover: ClosureRemover,
}
