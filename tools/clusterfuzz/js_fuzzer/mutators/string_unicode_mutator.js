// Copyright 2020 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

/**
 * @fileoverview String Unicode mutator.
 * This mutator randomly replaces characters in string literals with
 * their corresponding \uXXXX Unicode escape sequence.
 * E.g., "a" becomes "\u0061"
 */

'use strict';

const babelTypes = require('@babel/types');
const mutator = require('./mutator.js');
const random = require('../random.js');

function pad(hex) {
  return hex.length < 4 ? pad("0" + hex) : hex;
}

function toUnicodeEscape(char) {
  const hex = char.charCodeAt(0).toString(16);
  return '\\u' + pad(hex);
}

class StringUnicodeMutator extends mutator.Mutator {
  get visitor() {
    console.log("string unicode mutator");
    console.log(this.settings.ENABLE_UNICODE_ESCAPE_MUTATOR);
    if (!random.choose(this.settings.ENABLE_UNICODE_ESCAPE_MUTATOR)) {
      return {};
    }
    console.log("string unicode mutator after");
    const settings = this.settings;

    return {
      Identifier(path) {
        const node = path.node;
        const name = node.name;

        if (babelTypes.isMemberExpression(path.parent) && path.parent.property === node) {
          return;
        }

        if (babelTypes.isObjectProperty(path.parent) && path.parent.key === node) {
          return;
        }

        if (name.startsWith('__') || name.startsWith('%')) {
          return;
        }

        if (random.choose(settings.MUTATE_IDENTIFIER_PROB)) {
          let newRawName = "";
          let mutated = false;
          for (const char of name) {
            if (random.choose(settings.MUTATE_UNICODE_ESCAPE_PROB)) {
              newRawName += toUnicodeEscape(char);
              mutated = true;
            } else {
              newRawName += char;
            }
          }

          if (mutated && newRawName !== name) {
            node.name = newRawName;
            path.skip();
          }
        }
      }
    }
  }
}

module.exports = {
  StringUnicodeMutator: StringUnicodeMutator,
};
