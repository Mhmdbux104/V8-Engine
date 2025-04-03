// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview Collect JS nodes.
 */

const program = require('commander');

const corpus = require('./corpus.js');
const db = require('./db.js');
const fs = require('fs');
const fsPath = require('path');
const tempfile = require('tempfile');

const { execSync } = require("child_process");

const babelTraverse = require('@babel/traverse').default;
const babelTypes = require('@babel/types');

const sourceHelpers = require('./source_helpers.js');

const { CrossOverMutator } = require('./mutators/crossover_mutator.js');

function execute(code) {
  const output_file = tempfile('.js');
  fs.writeFileSync(output_file, code);
  try {
    execSync("node " + output_file, {stdio: ['pipe']});
    return false;
  } catch(e) {
    return e.message;
  }
}

function main() {
  program
    .version('0.0.1')
    .option('-i, --input_dir <path>', 'DB directory.')
    .option('-o, --output_index <path>', 'path to new index.')
    .parse(process.argv);

  if (!program.input_dir || !program.output_index) {
    console.log('Need to specify DB dir and output index.');
    return;
  }

  const mutateDb = new db.MutateDb(program.input_dir);
  const crossover = new CrossOverMutator(undefined, mutateDb, 0.0);

  index = [];
  for (const expression of mutateDb.iterateStatements()) {
    let templates;
    if (expression.needsSuper) {
      // One template for an insertion in a constructor and one in a method.
      templates = ['cross_over_template_2.js', 'cross_over_template_3.js'];
    } else {
      // Sloppy and strict.
      templates = ['cross_over_template_1.js', 'cross_over_template_4.js'];
    }

    let errors = false;
    let syntaxErrors = false;
    for (const tmplName of templates) {
      const tmpl = sourceHelpers.loadSource(
        sourceHelpers.BASE_CORPUS, fsPath.join('resources', tmplName));
      let done = false;
      babelTraverse(tmpl.ast, {
        ExpressionStatement(path) {
          if (done || !path.node.expression ||
              !babelTypes.isCallExpression(path.node.expression)) {
            return;
          }
          // Avoid infinite loops if there's an expression statement in the
          // inserted expression.
          done = true;
          path.insertAfter(crossover.createInsertion(path, expression));
        }
      });
      const code = sourceHelpers.generateCode(tmpl, []);
      const error = execute(code);
      if (error) {
        errors = true;
        if (error.includes("SyntaxError")) {
          syntaxErrors = false;
        }
      }
    }
    if (syntaxErrors) {
      continue;
    }
    if (errors) {
      
    }

  }

  fs.writeFileSync(
      fsPath.join(program.output_index),
      JSON.stringify(index, null, 2));
}

main();
