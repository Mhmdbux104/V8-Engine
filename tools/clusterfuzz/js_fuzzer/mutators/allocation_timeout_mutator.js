// Copyright 2025 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview Allocation-timeout mutator.
 */

'use strict';

const babelTemplate = require('@babel/template').default;
const babelTypes = require('@babel/types');

const common = require('./common.js');
const mutator = require('./mutator.js');
const random = require('../random.js');

const setAllocationTimeout = babelTemplate('__callSetAllocationTimeout(TIMEOUT, INLINE);');

// Higher likelihood for setting an allocation timeout before a freshly
// optimized function is called.
const PROP_FACTOR_FOR_OPTIMIZED_FUNS = 5;

function _setTimeout(timeout, inline) {
  return babelTypes.expressionStatement(
    babelTypes.callExpression(
      babelTypes.identifier('__callSetAllocationTimeout'),
      [babelTypes.numericLiteral(timeout), babelTypes.booleanLiteral(inline)]));
}

function isOptimizationRuntimeFunction(path) {
  return path.node.callee.name.startsWith('__V8BuiltinOptimize');
}

class AllocationTimeoutMutator extends mutator.Mutator {
  mutation() {
    const mutation = _setTimeout(
        random.randInt(0, 3000), random.single([true, false]));
    this.annotate(mutation, 'Random timeout');
    return mutation;
  }

  get visitor() {
    if (!random.choose(this.settings.ENABLE_ALLOCATION_TIMEOUT)) {
      return [];
    }
    const settings = this.settings;
    const thisMutator = this;

    return {
      CallExpression(path) {
        if (!babelTypes.isIdentifier(path.node.callee) ||
            !babelTypes.isExpressionStatement(path.parent)) {
          return;
        }

        let scale = 1.0;
        if (isOptimizationRuntimeFunction(path)) {
          scale *= PROP_FACTOR_FOR_OPTIMIZED_FUNS;
        }
        if (!random.choose(settings.MUTATE_ALLOCATION_TIMEOUT * scale)) {
          return;
        }

        // If it's calling an optimization runtime function, we want the
        // timeout afterwards (i.e. before calling the optimized function).
        // If it's any other function, we want it before the call.
        if (isOptimizationRuntimeFunction(path)) {
          thisMutator.insertAfterSkip(path, thisMutator.mutation());
        } else {
          thisMutator.insertBeforeSkip(path, thisMutator.mutation());
        }
      },
      ExpressionStatement(path) {
        if (!random.choose(settings.MUTATE_ALLOCATION_TIMEOUT)) {
          return;
        }

        if (random.choose(0.5)) {
          thisMutator.insertBeforeSkip(path, thisMutator.mutation());
        } else {
          thisMutator.insertAfterSkip(path, thisMutator.mutation());
        }

        path.skip();
      },
      ForStatement(path) {
        // GCs in large loops often lead to timeouts.
        if (common.isLargeLoop(path.node) &&
            random.choose(mutator.SKIP_LARGE_LOOP_MUTATION_PROB)) {
          path.skip();
        }
      },
    };
  }
}

module.exports = {
  AllocationTimeoutMutator: AllocationTimeoutMutator,
};
