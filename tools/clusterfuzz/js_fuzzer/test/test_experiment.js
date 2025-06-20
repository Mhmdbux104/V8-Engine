// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview Tests for mutating variables
 */

'use strict';

const assert = require('assert');
const babelGenerator = require('@babel/generator').default;
const babelTraverse = require('@babel/traverse').default;
const babelTypes = require('@babel/types');
const sinon = require('sinon');

const common = require('../mutators/common.js');
const helpers = require('./helpers.js');
const sourceHelpers = require('../source_helpers.js');

const sandbox = sinon.createSandbox();


function transitiveClosure(node, nodes) {
  if (nodes.has(node)) {
    return;
  }
  nodes.add(node);

  for (const pred of node.ins) {
    assert(pred);
    transitiveClosure(pred, nodes);
  }
}

class StatementInfo {
  constructor (stmt, toplevel) {
    this.stmt = stmt;
    this.ins = new Set();
    this.outs = new Set();
    this.uses = new Set();
    this.toplevel = toplevel;
  }

  dependsOn(other) {
    if (this == other) return;
    this.ins.add(other);
    other.outs.add(this);
  }

  toString() {
    return this.stmt.type;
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
        path.node.__info = new StatementInfo(
            path.node, path.parentPath.isProgram());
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

        if (babelTypes.isCallExpression(path.parent) &&
            path.parent.callee == path.node &&
            babelTypes.isFunctionDeclaration(binding.path.node)) {
          return;
        }
        stmt.__info.uses.add(path.node.name);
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
      BlockStatement: {
        enter(path) {
          const block = path.node; 
          const stmt = enclosingStatement();
          block.__info.dependsOn(stmt.__info);
          for (const statement of block.body) {
            statement.__info.dependsOn(block.__info);
          }

          //console.log(path.node.body.length)
          // TODO
        },
        exit(path) {
          const users = {};
          const block = path.node;
          const stmt = enclosingStatement();
          for (const statement of block.body) {
            const info = statement.__info;
            for (const id of info.uses) {
              block.__info.uses.add(id);
              stmt.__info.uses.add(id);
              const last = users[id];
              if (last) info.dependsOn(last);
              users[id] = info;
            }
          }
        },
      },

      Program: {
        exit(path) {
          const users = {};
          const block = path.node;
          for (const statement of block.body) {
            const info = statement.__info;
            for (const id of info.uses) {
              const last = users[id];
              if (last) info.dependsOn(last);
              users[id] = info;
            }
          }
        },
      },

      // TODO: Return, continue, etc? Is this actually needed?
      ThisExpression(path) {
        const stmt = enclosingStatement();
        const scope = enclosingScope();
        const dependentStmt = scope.__stmt;
        assert(dependentStmt);
        stmt.__info.dependsOn(dependentStmt.__info);
      }
    });

    const roots = [];
    //console.log(infos.length);
    for (const elem of infos) {
      if (!elem.outs.size && elem.toplevel) {
        roots.push(elem);
      }
    }
    console.log('Roots:')
    for (const root of roots) {
      console.log(root.stmt.loc.start.line)
    }

    const root = roots[4];
    const nodes = new Set();
    //console.log(root);
    transitiveClosure(root, nodes);
    const prog = Array.from(nodes);
    prog.sort((a, b) => {
      if (a.stmt.loc.start.line == b.stmt.loc.start.line) {
        return a.stmt.loc.start.column - b.stmt.loc.start.column;
      }
      return a.stmt.loc.start.line - b.stmt.loc.start.line;
    });

    console.log('Nodes:')
    for (const node of prog) {
      console.log(node.stmt.loc.start);
    }
    const toplevel = prog.map(
        (a) => a.stmt,
        prog.filter((a) => a.toplevel));

    const program = babelTypes.program(toplevel);
    let code = babelGenerator(program).code;

    console.log('Program:')
    console.log(code);

    
    const result = {};
    for (const elem of infos) {
      const dependencies = [];
      for (const d of elem.ins) {
        dependencies.push(d.stmt.loc.start.line);
      }
      const existing = result[elem.stmt.loc.start.line] || [];
      result[elem.stmt.loc.start.line] = Array.from(
          new Set(existing.concat(dependencies)));
      result[`uses ${elem.stmt.loc.start.line}`] = elem.uses;
    }
    console.log(result);
    helpers.assertExpectedResult(
        expected, JSON.stringify(result, null, 2));
        
  }
  // TODO: ids of function calls should not depend on each other

  it('test', () => {
    testExperiment('experiment3.js', 'experiment_expected.js');
  });
});
