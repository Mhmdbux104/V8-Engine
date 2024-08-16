#!/usr/bin/env python3
# Copyright 2024 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import argparse
import math
import os
import random
import sys

from collections import deque


DEPTH_LIMIT = 5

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
    if next(gen, STOP) == STOP:
      return
  yield GO
  while gens:
    gen = random_choice(gens)
    if next(gen, STOP) == STOP:
      gens.remove(gen)
    else:
      yield GO


class Node:
  def __init__(self, domain, depth):
    self.domain = domain
    self.depth = depth

  def get_value(self):
    return self.domain.get_value(self)

  def print_indent(self):
    return '-' * self.depth

  def print(self):
    return self.print_indent() + str(self.domain)

  def __str__(self):
    return self.print()


class LeafNode(Node):
  pass


class UnaryNode(Node):
  def __init__(self, domain, depth, inner):
    super().__init__(domain, depth)
    self.inner = inner

  def print(self):
    return self.print_indent() + 'Unary\n' + self.inner.print()


class BinaryNode(Node):
  def __init__(self, domain, depth, left, right):
    super().__init__(domain, depth)
    self.left = left
    self.right = right

  def print(self):
    return self.print_indent() + 'Binary1\n' + self.left.print() + '\n' + self.print_indent() + 'Binary2\n' + self.right.print()


class Choice(Node):
  def __init__(self, domain, depth, domains):
    super().__init__(domain, depth)
    self.domains = domains
    self.inner = None

  def print(self):
    inner = self.inner.print() if self.inner else self.print_indent() + 'no inner'
    return self.print_indent() + f'Choice\n' + inner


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
      #if skip(node.depth):
      #  continue
      inner = domain.init(node.depth)
      for x in domain.advance(inner):
        #if skip():
        #  continue
        node.advance_yielded = True
        node.inner = inner
        yield GO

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
      node.advance_yielded = True
      yield GO

  def get_value(self, node):
    assert node.domain == self
    assert node.advance_yielded
    return node.inner.get_value()



class Unary(Domain):
  def __init__(self, tmpl, inner):
    super().__init__()
    self.tmpl = tmpl
    self.inner = inner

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
      #if skip():
      #  continue
      node.advance_yielded = True
      yield GO

  def get_value(self, node):
    assert node.domain == self
    assert node.advance_yielded
    return self.tmpl % (node.inner.get_value())


class Binary(Domain):
  def __init__(self, tmpl, left, right):
    super().__init__()
    self.tmpl = tmpl
    self.left = left
    self.right = right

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
      #if skip():
      #  continue
      node.advance_yielded = True
      yield GO

  def get_value(self, node):
    assert node.domain == self
    assert node.advance_yielded
    return self.tmpl % (node.left.get_value(), node.right.get_value())


class Identifier(Domain):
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
    yield GO

  def get_value(self, node):
    return self.id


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


def main():
  exp = RecWrapper()
  complex_exp = RecWrapper()
  def infix(op):
    return Binary(f'%s {op} %s', exp, exp)
  def prefix(op):
    return Unary(f'{op} %s', exp)

  id = Identifier('a')
  ids = SomeOf(Identifier('a'), Identifier('b'))

  complex_choices = []
  for op in [
    '*', '/', '%%', '+', '-', '??', '<<', '>>', '>>>', '<', '>', '<=', '>=',
    '==', '!=', '===', '!==', '&', '^', '|', '&&', '||', '**',
  ]:
    complex_choices.append(infix(op))

  choices = [ids]
  choices += complex_choices
  for op in [
    '+', '-', '~', '!', 'typeof'
  ]:
    choices.append(prefix(op))

  for op in [
    '++', '--',
  ]:
    choices.append(Unary(f' {op} %s', id))
    choices.append(Unary(f'%s {op} ', id))

  choices.append(Unary(f'(%s)', complex_exp))

  complex_exp.finalize(MostOf(*complex_choices))
  exp.finalize(MostOf(*choices))

  root = exp.init(0)
  count = 0
  for i, _ in enumerate(exp.advance(root)):
    count += 1
    if i % 10 == 0:
      try:
        print(exp.get_value(root))
      except AssertionError:
        print(str(root))
        raise
  print(count)
  print(exp.count(0))


if __name__ == "__main__":
  main()
  sys.exit(0)
