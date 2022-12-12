// Copyright 2022 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview Tests ...
 */

'use strict';

const assert = require('assert');
const program = require('commander');
const sinon = require('sinon');

const common = require('../mutators/common.js');
const helpers = require('./helpers.js');
const scriptMutator = require('../script_mutator.js');
const sourceHelpers = require('../source_helpers.js');
const random = require('../random.js');

const sandbox = sinon.createSandbox();

describe('Mutate stuff', () => {
  afterEach(() => {
    sandbox.restore();
  });

  it('performs all mutations', () => {
    // Make random operations deterministic.
    //sandbox.stub(common, 'randomValue').callsFake(
    //    () => babylon.parseExpression('""'));
    helpers.deterministicRandom(sandbox);

    this.settings = {
      ADD_VAR_OR_OBJ_MUTATIONS: 0.0,
      MUTATE_CROSSOVER_INSERT: 0.0,
      MUTATE_EXPRESSIONS: 1.0,
      MUTATE_FUNCTION_CALLS: 1.0,
      MUTATE_NUMBERS: 1.0,
      MUTATE_VARIABLES: 1.0,
      SCRIPT_MUTATOR_SHUFFLE: 1.0,
      SCRIPT_MUTATOR_EXTRA_MUTATIONS: 1.0,
      engine: 'V8',
      testing: true,
    };

    const files = [
      'mutation_order/input.js',
    ];
    const sources = files.map(helpers.loadTestData);

    const mutator = new scriptMutator.ScriptMutator(this.settings, helpers.DB_DIR);
    const mutated = mutator.mutateInputs(sources);
    const code = sourceHelpers.generateCode(mutated);

    helpers.assertExpectedResult(
        'mutation_order/output_expected.js', code);

  });
});
