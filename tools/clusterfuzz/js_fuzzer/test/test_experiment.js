// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview Tests for mutating variables
 */

'use strict';

const assert = require('assert');
const babelTraverse = require('@babel/traverse').default;
const sinon = require('sinon');

const common = require('../mutators/common.js');
const helpers = require('./helpers.js');

const sandbox = sinon.createSandbox();


class StatementInfo {
  constructor (stmt) {
    this.stmt = stmt;
    this.ins = new Set();
    this.outs = new Set();
  }

  dependsOn(other) {
    if (this == other) return;
    this.ins.add(other);
    other.outs.add(this);
  }

  toString() {
    return '';
  }
}

describe('Experiment', () => {
  afterEach(() => {
    sandbox.restore();
  });

  function testExperiment(input, expected) {
    const source = helpers.loadTestData(input);

    const infos = new Array();

    babelTraverse(source.ast, {
      Statement(path) {
        path.node.__info = new StatementInfo(path.node);
        infos.push(path.node.__info);
      },
    });

    const statementStack = [];
    const maintainStatementStack = {
      enter(path) {
        statementStack.push(path.node);
      },
      exit(path) {
        assert(statementStack.pop() === path.node);
      }
    };
    const enclosingStatement = () => {
      const result = statementStack.at(-1);
      assert(result);
      return result;
    };
    const mapEnclosingStatement = {
      enter(path) {
        if (path.isStatement()) {
          path.node.__stmt = path.node;
        } else {
          path.node.__stmt = enclosingStatement();
        }
      },
    };

    babelTraverse(source.ast, {
      Statement: maintainStatementStack,
      AssignmentExpression: mapEnclosingStatement,
      AssignmentPattern: mapEnclosingStatement,
      ClassDeclaration: mapEnclosingStatement,
      ClassExpression: mapEnclosingStatement,
      ClassMethod: mapEnclosingStatement,
      ClassProperty: mapEnclosingStatement,
      FunctionDeclaration: mapEnclosingStatement,
      FunctionExpression: mapEnclosingStatement,
      Identifier: mapEnclosingStatement,
      ObjectPattern: mapEnclosingStatement,
      RestElement: mapEnclosingStatement,
      VariableDeclarator: mapEnclosingStatement,
    });


    const scopeStack = [];
    const maintainScopeStack = {
      enter(path) {
        //console.log("push")
        //console.log(path.node.id)
        scopeStack.push(path.node);
      },
      exit(path) {
        //console.log("pop")
        //console.log(path.node.id)
        assert(scopeStack.pop() === path.node);
      }
    };
    const enclosingScope = () => {
      const result = scopeStack.at(-1);
      assert(result);
      return result;
    };

    babelTraverse(source.ast, {
      Identifier(path) {
        let binding = path.scope.getBinding(path.node.name);
        if (!binding) {
          console.log("No binding " + path.node.name);
          //console.log(path.node.name);
          return;
        }
        if (binding.path == path) {
          // Function parameter declaration.
          return;
        }
        const stmt = enclosingStatement();
        const dependentStmt = binding.path.node.__stmt;
        assert(dependentStmt);
        stmt.__info.dependsOn(dependentStmt.__info);

        //console.log(binding.path.node.__stmt.loc.start.line)

        //console.log("Binding " + path.node.name);
        //console.log("Type: " + binding.path.node.type);
        //console.log(binding.path.node);
      },
      Statement: maintainStatementStack,
      ClassMethod: maintainScopeStack,
      FunctionDeclaration: maintainScopeStack,
      FunctionExpression: maintainScopeStack,

      // TODO: Dependency on nested functions and classes?
      BlockStatement(path) {
        // TODO
      },
      AssignmentExpression(path) {
        // TODO
      },

      ThisExpression(path) {
        const stmt = enclosingStatement();
        const scope = enclosingScope();
        const dependentStmt = scope.__stmt;
        assert(dependentStmt);
        stmt.__info.dependsOn(dependentStmt.__info);
      }
    });
    const result = {};
    for (const elem of infos) {
      const dependencies = [];
      for (const d of elem.ins) {
        dependencies.push(d.stmt.loc.start.line);
      }
      result[elem.stmt.loc.start.line] = dependencies;
    }
    console.log(result);
    helpers.assertExpectedResult(
        expected, JSON.stringify(result, null, 2));
  }

  it('test', () => {
    testExperiment(
        'experiment.js', 'experiment_expected.js');
  });
});
