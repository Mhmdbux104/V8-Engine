#!/usr/bin/env python3
# Copyright 2024 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import argparse
import math
import os
import pathlib
import random
import sys

from collections import deque


DEPTH_LIMIT = 5

NUMBER_LIMIT_CHOICES = [32, 256, 2**32]

STOP = object()
GO = object()


def cut_off(domains, depth):
  return domains[:math.ceil(len(domains) * 0.3)]


def random_choice(*args):
  return random.choice(*args)


def random_shuffle(*args):
  return random.shuffle(*args)


def random_iter(*gens):
  gens = list(gens)
  for gen in gens:
    result = next(gen, STOP)
    if result == STOP:
      return
  yield GO
  while gens:
    gen = random_choice(gens)
    if next(gen, STOP) == STOP:
      gens.remove(gen)
    else:
      yield GO


def random_int():
  return random.randint(0, random.choice(NUMBER_LIMIT_CHOICES))


def random_float():
  return random.uniform(0, random.choice(NUMBER_LIMIT_CHOICES))


def random_float_rounded():
  return round(random_float(), 2)


NUMBER_CHOICES = [
    random_int,
    random_int,
    random_int,
    random_int,
    random_int,
    random_float_rounded,
    random_float_rounded,
    random_float,
]


def random_number():
  return random.choice(NUMBER_CHOICES)()


class Node:
  def __init__(self, domain, depth):
    self.domain = domain
    self.depth = depth

  @property
  def is_literal(self):
    return False

  def get_literals(self):
    return []

  def get_value(self):
    return self.domain.get_value(self)

  def get_const_values(self):
    return []

  def _indent(self):
    return '-' * self.depth

  def __str__(self):
    return self._indent() + str(self.domain)


class LeafNode(Node):
  def get_const_values(self):
    return []


class UnaryNode(Node):
  def __init__(self, domain, depth, inner):
    super().__init__(domain, depth)
    self.inner = inner

  @property
  def is_literal(self):
    return self.domain.literal and self.inner.is_literal

  def get_literals(self):
    sub_literals = self.inner.get_literals()
    if self.is_literal:
      return [self.get_value()] + sub_literals
    return sub_literals

  def get_const_values(self):
    return self.inner.get_const_values()

  def __str__(self):
    return self._indent() + 'Unary\n' + str(self.inner)


class BinaryNode(Node):
  def __init__(self, domain, depth, left, right):
    super().__init__(domain, depth)
    self.left = left
    self.right = right

  @property
  def is_literal(self):
    return (self.is_composite_literal or
            self.domain.literal and
            self.left.is_literal and
            self.right.is_literal)

  @property
  def is_composite_literal(self):
    return (self.domain.composite_literal and
            self.left.is_literal and
            self.right.is_literal)

  def get_literals(self):
    sub_literals = self.left.get_literals() + self.right.get_literals()
    if self.is_literal and not self.is_composite_literal:
      return [self.get_value()] + sub_literals
    return sub_literals

  def get_const_values(self):
    return self.left.get_const_values() + self.right.get_const_values()

  def __str__(self):
    return (
        self._indent() + 'Binary1\n' + str(self.left) + '\n' +
        self._indent() + 'Binary2\n' + str(self.right))


class Choice(Node):
  def __init__(self, domain, depth, domains):
    super().__init__(domain, depth)
    self.domains = domains
    self.inner = None

  @property
  def is_literal(self):
    return self.inner.is_literal

  def get_literals(self):
    return self.inner.get_literals()

  def get_const_values(self):
    return self.inner.get_const_values()

  def __str__(self):
    return self._indent() + f'Choice\n' + str(self.inner)


class Elements(Node):
  def __init__(self, domain, depth, elements):
    super().__init__(domain, depth)
    self.elements = elements
    self.element = None

  @property
  def is_literal(self):
    return True

  def get_literals(self):
    assert self.element
    return [self.element]

  def get_const_values(self):
    assert self.element
    return [self.element]

  def __str__(self):
    return self._indent() + f'Elements ' + self.element


class Arbitrary(Node):
  def __init__(self, domain, depth, choice):
    super().__init__(domain, depth)
    self.choice = str(choice)

  @property
  def is_literal(self):
    return True

  def get_literals(self):
    assert self.choice
    return [self.choice]

  def get_const_values(self):
    assert self.choice
    return [self.choice]

  def __str__(self):
    return self._indent() + f'Arbitrary ' + self.choice


class Domain:
  def __init__(self):
    self.count_cache = [0] * (DEPTH_LIMIT * 2)

  def count_cached(self, depth):
    if not self.count_cache[depth]:
      self.count_cache[depth] = self.count(depth)
    return self.count_cache[depth]

  def count(self, depth):
    raise

  @property
  def is_leaf(self):
    return False

  def enumerate(self):
    root = self.init(0)
    for i, _ in enumerate(self.advance(root)):
      yield i, root

  def iterate(self):
    root = self.init(0)
    for _, _ in enumerate(self.advance(root)):
      yield root

  def init(self):
    pass

  def advance(self, node):
    pass


class MostOf(Domain):
  def __init__(self, *domains):
    super().__init__()
    assert domains
    self.domains = list(domains)
    self.leaf_domains = [d for d in domains if d.is_leaf]
    self.leaf_domains = self.leaf_domains or self.domains

  def __str__(self):
    return 'MostOf'

  def count(self, depth):
    if depth >= DEPTH_LIMIT:
      return sum(domain.count_cached(depth) for domain in self.leaf_domains)
    else:
      return sum(domain.count_cached(depth) for domain in self.domains)

  def init(self, depth):
    if depth >= DEPTH_LIMIT:
      domains = list(self.leaf_domains)
    else:
      domains = list(self.domains)
    random_shuffle(domains)
    return Choice(self, depth, cut_off(domains, depth))

  def advance(self, node):
    assert node.domain == self
    node.advance_yielded = False
    for domain in node.domains:
      inner = domain.init(node.depth)
      for x in domain.advance(inner):
        node.advance_yielded = True
        node.inner = inner
        yield x

  def get_value(self, node):
    assert node.domain == self
    assert node.advance_yielded
    return node.inner.get_value()

  # Explanation:
  # Combine 1 binary - 2 MostOf - 3 unary - 4 MostOf
  # 2 has a yield in one domain. that initializes the random iter in 1.
  # Now 2 chooses a new domain, 3. But 4 doesn't yield, so 3 doesn't yield.
  # Also the inner loop of 2 doesn't yield.
  # But it yielded before, so the invariante for random iter doesn't hold.
  # It got initialized, but now even though the iteration didn't yield,
  # the result can't be used.

  # Invariant: Before advance is called or if advance doesn't yield once,
  # a node is in an inconsistent state and can't be used.
  # Invariant: If advance yields at least once, the node must be in a
  # consistent state and can still be used after advance stops.
  # The first yield in the advance generator sets up the first combination.
  # The last yield, the last combination. After a stop iteration, the last
  # combination stays valid.


class SomeOf(Domain):
  def __init__(self, *domains, min=0):
    super().__init__()
    assert domains
    assert all(d for d in domains if d.is_leaf)
    self.leaf_domains = list(domains)

  def __str__(self):
    return 'SomeOf'

  @property
  def is_leaf(self):
    return True

  def count(self, depth):
    return sum(domain.count_cached(depth) for domain in self.leaf_domains)

  def init(self, depth):
    domains = list(self.leaf_domains)
    random_shuffle(domains)
    return Choice(self, depth, cut_off(domains, depth))

  def advance(self, node):
    assert node.domain == self
    node.advance_yielded = False
    for domain in node.domains:
      node.inner = domain.init(node.depth)
      for x in domain.advance(node.inner):
        node.advance_yielded = True
        yield x

  def get_value(self, node):
    assert node.domain == self
    assert node.advance_yielded
    return node.inner.get_value()


class Unary(Domain):
  def __init__(self, tmpl, inner, literal=False):
    super().__init__()
    self.tmpl = tmpl
    self.inner = inner
    self.literal = literal

  def __str__(self):
    return 'Unary'

  def count(self, depth):
    return self.inner.count_cached(depth)

  def init(self, depth):
    inner_node = self.inner.init(depth)
    return UnaryNode(self, depth, inner_node)

  def advance(self, node):
    node.advance_yielded = False
    for x in self.inner.advance(node.inner):
      node.advance_yielded = True
      yield x

  def get_value(self, node):
    assert node.domain == self
    assert node.advance_yielded
    return self.tmpl % (node.inner.get_value())


class Binary(Domain):
  def __init__(
        self, tmpl, left, right, literal=False,
        composite_literal=False):
    super().__init__()
    self.tmpl = tmpl
    self.left = left
    self.right = right
    self.literal = literal
    self.composite_literal = composite_literal

  def __str__(self):
    return 'Binary'

  def count(self, depth):
    return self.left.count_cached(depth) + self.right.count_cached(depth) - 1

  def init(self, depth):
    left_node = self.left.init(depth)
    right_node = self.right.init(depth)
    return BinaryNode(self, depth, left_node, right_node)

  def advance(self, node):
    node.advance_yielded = False
    for x in random_iter(
        self.left.advance(node.left), self.right.advance(node.right)):
      node.advance_yielded = True
      yield x

  def get_value(self, node):
    assert node.domain == self
    assert node.advance_yielded
    return self.tmpl % (node.left.get_value(), node.right.get_value())


class ElementOf(Domain):
  def __init__(self, *elements):
    super().__init__()
    assert elements
    self.elements = list(str(element) for element in elements)
    self._count = len(self.elements)

  def __str__(self):
    return 'ElementOf'

  @property
  def is_leaf(self):
    return True

  def count_cached(self, depth):
    return self._count

  def count(self, depth):
    return self._count

  def init(self, depth):
    elements = list(self.elements)
    random_shuffle(elements)
    return Elements(self, depth, cut_off(elements, depth))

  def advance(self, node):
    assert node.domain == self
    node.advance_yielded = False
    for element in node.elements:
      node.element = element
      node.advance_yielded = True
      yield []

  def get_value(self, node):
    assert node.domain == self
    assert node.advance_yielded
    return node.element


class Const(Domain):
  def __init__(self, id):
    self.id = id

  def __str__(self):
    return self.id

  @property
  def is_leaf(self):
    return True

  def count_cached(self, depth):
    return 1

  def count(self, depth):
    return 1

  def init(self, depth):
    return LeafNode(self, depth)

  def advance(self, node):
    yield [self.id]

  def get_value(self, node):
    return self.id


class Number(Domain):
  def __str__(self):
    return 'Number'

  @property
  def is_leaf(self):
    return True

  def count_cached(self, depth):
    return 1

  def count(self, depth):
    return 1

  def init(self, depth):
    return Arbitrary(self, depth, random_number())

  def advance(self, node):
    yield []

  def get_value(self, node):
    return node.choice


class RecWrapper(Domain):
  def __init__(self):
    super().__init__()
    self.inner = None

  def __str__(self):
    return 'Rec'

  def count(self, depth):
    return self.inner.count_cached(depth + 1)

  def finalize(self, inner):
    self.inner = inner

  def init(self, depth):
    return self.inner.init(depth + 1)

  def advance(self, node):
    node.advance_yielded = False
    for r in self.inner.advance(node):
      node.advance_yielded = True
      yield r

  def get_value(self, node):
    assert node.advance_yielded
    return node.get_value()


def setup():
  exp = RecWrapper()
  complex_exp = RecWrapper()
  def infix(op):
    return Binary(f'%s {op} %s', exp, exp)
  def prefix(op):
    return Unary(f'{op} %s', exp, literal=True)

  id = Const('a')
  ids = SomeOf(Const('a'), Const('b'))

  literals = ElementOf(
      'null', 'true', 'false')

  strings = ElementOf('""', '"0"', '"a"')

  numbers = SomeOf(
      ElementOf('0', '1', '0.01', '0.255e5'),
      Number(),
  )

  arrays = MostOf(
      ElementOf('[]', '[,]', '[,,]'),
      Unary('[%s]', exp, literal=True),
      Unary('[, %s]', exp, literal=True),
      Unary('[%s,,]', exp, literal=True),
      Binary('[%s, %s]', exp, exp, literal=True),
      Binary('[, %s, %s]', exp, exp, literal=True),
      Binary('[%s,, %s]', exp, exp, literal=True),
      Binary('[%s, %s,,]', exp, exp, literal=True),
  )

  property_name = MostOf(
    ids,
    strings,
    numbers,
    Unary('[%s]', exp, literal=True),
  )

  property_assignment = Binary(
      '%s: %s', property_name, exp, composite_literal=True)

  objects = MostOf(
      Const('{}'),
      Unary('{%s}', property_assignment, literal=True),
      Binary('{%s, %s}', property_assignment, property_assignment, literal=True),
  )

  complex_choices = []
  for op in [
    '*', '/', '%%', '+', '-', '<<', '>>', '>>>', '<', '>', '<=', '>=', # '??', 
    '==', '!=', '===', '!==', '&', '^', '|', '&&', '||', # '**', # need parens
  ]:
    complex_choices.append(infix(op))

  # For **
  # SyntaxError: Unary operator used immediately before exponentiation expression. Parenthesis must be used to disambiguate operator precedence
  
  # SyntaxError: Unexpected token '??'
  # SyntaxError: Unexpected token '&&'

  choices = [ids, literals, numbers, strings, arrays, objects]
  choices += complex_choices
  for op in [
    '+', '-', '~', '!', 'typeof'
  ]:
    choices.append(prefix(op))

  for op in [
    '++', '--',
  ]:
    choices.append(Unary(f' {op} %s', ids))
    choices.append(Unary(f'%s {op} ', ids))

  choices.append(Unary(f'(%s)', complex_exp))

  complex_exp.finalize(MostOf(*complex_choices))
  exp.finalize(MostOf(*choices))
  return exp


def run_all():
  exp = setup()
  count = 0
  for i, root in exp.enumerate():
    count += 1
    if i % 10 == 0:
      try:
        print(root.get_value())
        print(root.get_literals())
      except AssertionError:
        print(str(root))
        raise
  print(count)
  print(exp.count(0))


TMPL2 = """\
function f_%(num)d(a, b) {
  return %(exp)s;
}

%%PrepareFunctionForOptimization(f_%(num)d);
f_%(num)d(0, 1);
f_%(num)d(0, 1);
%%OptimizeFunctionOnNextCall(f_%(num)d);
//f_%(num)d(0, 1)
print(f_%(num)d(0, 1));
"""

TMPL = """\
function f_%(num)d(a, b) {
  return %(exp)s;
}

let inputs = [
%(inputs)s
];

for (let [a, b, c] of inputs) {
  %%PrepareFunctionForOptimization(f_%(num)d);
  f_%(num)d(...a);
  f_%(num)d(...b);
  %%OptimizeFunctionOnNextCall(f_%(num)d);
  print(f_%(num)d(...c));
  %%ClearFunctionFeedback(f_%(num)d);
}
"""

def run(out_dir):
  exp = setup()
  output_file = out_dir / 'fuzz-0.js'
  with output_file.open('w', encoding ='utf-8') as f:
    count = 0
    for i, root in exp.enumerate():
      count += 1
      if i % 10 == 0:
        expression = root.get_value()
        values = set(root.get_const_values())
        inputs = [
          '  [[0, 1], [0, 1], [1, 1]],',
          '  [[0, 1], [0, 1], [0, 1]],',
          '  [[0, 1], [0, 1], ["", ""]],',
        ]
        inputs = '\n'.join(inputs)
        f.write(TMPL % {'num': count, 'exp': expression, 'inputs': inputs})
        f.write('\n')
      if i >= 5:
        break


def main():
  parser = argparse.ArgumentParser()
  parser.add_argument(
    '-o', required=True)
  parser.add_argument(
    '-n', type=int, required=True)

  options = parser.parse_args()
  out_dir = pathlib.Path(options.o)
  assert out_dir.is_dir
  #run(out_dir)
  run_all()

if __name__ == "__main__":
  main()
  sys.exit(0)
