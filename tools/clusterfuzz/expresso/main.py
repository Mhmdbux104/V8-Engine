#!/usr/bin/env python3
# Copyright 2024 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import argparse
import hashlib
import itertools
import json
import math
import os
import pathlib
import random
import sys

from collections import defaultdict
from collections import deque
from enum import Enum

CASES_PER_FILE = 100

MAX_DEPTH_LIMIT = 5

NUMBER_LIMIT_CHOICES = [9, 99, 99, 999, 2**32]

STOP = object()
GO = object()

Type = Enum('Type', ['OBJECT', 'ARRAY', 'STRING', 'NUMBER', 'OTHER'])


class DomainBuilder():
  def __init__(self, depth_limit):
    self.depth_limit = depth_limit

  def most_of(self, *args, **kwars):
    return MostOf(self, *args, **kwars)

  def some_of(self, *args, **kwars):
    return SomeOf(self, *args, **kwars)

  def template(self, *args, **kwars):
    return Template(self, *args, **kwars)

  def number(self, *args, **kwars):
    return Number(self, *args, **kwars)

  def element_of(self, *args, **kwars):
    return ElementOf(self, *args, **kwars)

  def recursive_expression(self, *args, **kwars):
    return RecWrapper(self, *args, **kwars)

  def const(self, *args, **kwars):
    return Const(self, *args, **kwars)

  def cut_off_factor(self, depth):
    return max(1.0 - (depth - 1) * 0.27, 0.1)

  def cut_off(self, domains, depth):
    return domains[:math.ceil(len(domains) * self.cut_off_factor(depth))]

  def random_choice(self, *args):
    return random.choice(*args)

  def random_shuffle(self, *args):
    return random.shuffle(*args)

  def random_iter(self, *gens):
    gens = list(gens)
    for gen in gens:
      result = next(gen, STOP)
      if result == STOP:
        return
    yield GO
    while gens:
      gen = self.random_choice(gens)
      if next(gen, STOP) == STOP:
        gens.remove(gen)
      else:
        yield GO

  def random_int(self):
    return random.randint(0, random.choice(NUMBER_LIMIT_CHOICES))

  def random_float(self):
    return random.uniform(0, random.choice(NUMBER_LIMIT_CHOICES))

  def random_float_rounded(self):
    return round(self.random_float(), 2)

  NUMBER_CHOICES = (
      [random_int] * 20 +
      [random_float_rounded] * 5 +
      [random_float]
  )

  def random_number(self):
    return random.choice(self.NUMBER_CHOICES)(self)


class UnlimitedDomainBuilder(DomainBuilder):
  def cut_off(self, domains, depth):
    return domains


class Node:
  def __init__(self, domain, depth):
    self.domain = domain
    self.depth = depth

  def get_num_leaves(self):
    return 0

  @property
  def is_literal(self):
    return False

  def get_literals(self):
    return []

  def get_value(self):
    return self.domain.get_value(self)

  def get_const_values(self):
    return []

  def advance(self):
    return self.domain.advance(self)

  def _indent(self):
    return '-' * self.depth

  def __str__(self):
    return self._indent() + str(self.domain)


class LeafNode(Node):
  def get_const_values(self):
    return []

  def get_num_leaves(self):
    return 1


class NaryNode(Node):
  def __init__(self, domain, depth, *inner):
    super().__init__(domain, depth)
    self.inner = inner

  def get_num_leaves(self):
    return sum((i.get_num_leaves() for i in self.inner))

  @property
  def is_inner_literal(self):
    return all(i.is_literal for i in self.inner)

  @property
  def is_literal(self):
    return (self.is_composite_literal or
            self.domain.literal and
            self.is_inner_literal)

  @property
  def is_composite_literal(self):
    return (self.domain.composite_literal and
            self.is_inner_literal)

  def get_literals(self):
    sub_literals = sum((i.get_literals() for i in self.inner), [])
    if self.is_literal and not self.is_composite_literal:
      return [self.get_value()] + sub_literals
    return sub_literals

  def get_const_values(self):
    return sum((i.get_const_values() for i in self.inner), [])

  def __str__(self):
    i_str = lambda i: self._indent() + 'Nary\n' + str(i)
    return '\n'.join(i_str(i) for i in self.inner)


class Choice(Node):
  def __init__(self, domain, depth, domains):
    super().__init__(domain, depth)
    self.domains = domains
    self.inner = None

  def get_num_leaves(self):
    return self.inner.get_num_leaves()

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

  def get_num_leaves(self):
    return 1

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

  def get_num_leaves(self):
    return 1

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
  def __init__(self, builder):
    self.builder = builder
    self.count_cache = [0] * (builder.depth_limit * 2)

  @property
  def depth_limit(self):
    return self.builder.depth_limit

  def count_cached(self, depth):
    if not self.count_cache[depth]:
      self.count_cache[depth] = self.count(depth)
    return self.count_cache[depth]

  def count(self, depth):
    raise

  def estimated_count(self):
    return self.count(0)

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
  def __init__(self, builder, *domains):
    super().__init__(builder)
    assert domains
    self.domains = list(domains)
    self.leaf_domains = [d for d in domains if d.is_leaf]
    self.leaf_domains = self.leaf_domains or self.domains

  def __str__(self):
    return 'MostOf'

  def count(self, depth):
    if depth >= self.depth_limit:
      estimate = sum(domain.count_cached(depth) for domain in self.leaf_domains)
    else:
      estimate = sum(domain.count_cached(depth) for domain in self.domains)
    return math.ceil(estimate * self.builder.cut_off_factor(depth))

  def init(self, depth):
    if depth >= self.depth_limit:
      domains = list(self.leaf_domains)
    else:
      domains = list(self.domains)
    self.builder.random_shuffle(domains)
    return Choice(self, depth, self.builder.cut_off(domains, depth))

  def advance(self, node):
    assert node.domain == self
    for domain in node.domains:
      inner = domain.init(node.depth)
      for _ in domain.advance(inner):
        node.inner = inner
        yield GO

  def get_value(self, node):
    assert node.domain == self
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
  def __init__(self, builder, *domains, min=0):
    super().__init__(builder)
    assert domains
    assert all(d for d in domains if d.is_leaf)
    self.leaf_domains = list(domains)

  def __str__(self):
    return 'SomeOf'

  @property
  def is_leaf(self):
    return True

  def count(self, depth):
    estimate = sum(domain.count_cached(depth) for domain in self.leaf_domains)
    return math.ceil(estimate * self.builder.cut_off_factor(depth))

  def init(self, depth):
    domains = list(self.leaf_domains)
    self.builder.random_shuffle(domains)
    return Choice(self, depth, self.builder.cut_off(domains, depth))

  def advance(self, node):
    assert node.domain == self
    for domain in node.domains:
      node.inner = domain.init(node.depth)
      for _ in domain.advance(node.inner):
        yield GO

  def get_value(self, node):
    assert node.domain == self
    return node.inner.get_value()


class Template(Domain):
  def __init__(
        self, builder, tmpl, *inner, literal=False,
        composite_literal=False):
    super().__init__(builder)
    self.tmpl = tmpl
    self.inner = inner
    self.literal = literal
    self.composite_literal = composite_literal

  def __str__(self):
    return 'Template'

  def count(self, depth):
    return sum(i.count_cached(depth) for i in self.inner) - len(self.inner) + 1

  def init(self, depth):
    nodes = [i.init(depth) for i in self.inner]
    return NaryNode(self, depth, *nodes)

  def advance(self, node):
    iters = [i.advance() for i in node.inner]
    return self.builder.random_iter(*iters)

  def get_value(self, node):
    assert node.domain == self
    return self.tmpl % tuple(i.get_value() for i in node.inner)


class ElementOf(Domain):
  def __init__(self, builder, *elements):
    super().__init__(builder)
    assert elements
    self.elements = list(str(element) for element in elements)
    self._count = len(self.elements)

  def __str__(self):
    return 'ElementOf'

  @property
  def is_leaf(self):
    return True

  def count_cached(self, depth):
    return math.ceil(self._count * self.builder.cut_off_factor(depth))

  def count(self, depth):
    return math.ceil(self._count * self.builder.cut_off_factor(depth))

  def init(self, depth):
    elements = list(self.elements)
    self.builder.random_shuffle(elements)
    return Elements(self, depth, self.builder.cut_off(elements, depth))

  def advance(self, node):
    assert node.domain == self
    for element in node.elements:
      node.element = element
      yield GO

  def get_value(self, node):
    assert node.domain == self
    return node.element


class Const(Domain):
  def __init__(self, builder, id):
    super().__init__(builder)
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
    return Arbitrary(self, depth, self.builder.random_number())

  def advance(self, node):
    yield GO

  def get_value(self, node):
    return node.choice


class RecWrapper(Domain):
  def __init__(self, builder):
    super().__init__(builder)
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
    return self.inner.advance(node)

  def get_value(self, node):
    return node.get_value()


def literals():
  b = UnlimitedDomainBuilder(2)
  exp = b.recursive_expression()
  literals = b.element_of('null', 'true', 'false')

  strings = b.element_of('""', '"0"', '"a"')

  numbers = b.some_of(
      b.element_of('0', '1', '0.1', '0.1e9'),
      b.number(),
  )

  arrays = b.most_of(
      b.element_of('[]', '[,]', '[,,]'),
      b.template('[%s]', exp),
      b.template('[, %s]', exp),
      b.template('[%s,,]', exp),
      b.template('[%s, %s]', exp, exp),
      b.template('[, %s, %s]', exp, exp),
      b.template('[%s,, %s]', exp, exp),
      b.template('[%s, %s,,]', exp, exp),
  )

  property_name = b.most_of(
    strings,
    numbers,
    b.template('[%s]', exp),
  )

  property_assignment = b.template('%s: %s', property_name, exp)

  objects = b.most_of(
      b.element_of('{}'),
      b.template('{%s}', property_assignment),
      b.template('{%s, %s}', property_assignment, property_assignment),
  )
  choices = [literals, numbers, strings, arrays, objects]
  exp.finalize(b.most_of(*choices))
  return exp


def setup():
  b = DomainBuilder(MAX_DEPTH_LIMIT)
  exp = b.recursive_expression()
  complex_exp = b.recursive_expression()
  def infix(op):
    return b.template(f'%s {op} %s', exp, exp)
  def prefix(op):
    return b.template(f'{op} %s', exp, literal=True)

  id = b.const('a')
  ids = b.some_of(b.const('a'), b.const('b'))

  literals = b.element_of('null', 'true', 'false')

  strings = b.element_of('""', '"0"', '"a"')

  numbers = b.some_of(
      b.element_of('0', '1', '0.1', '0.1e9'),
      b.number(),
  )

  arrays = b.most_of(
      b.element_of('[]', '[,]', '[,,]'),
      b.template('[%s]', exp, literal=True),
      b.template('[, %s]', exp, literal=True),
      b.template('[%s,,]', exp, literal=True),
      b.template('[%s, %s]', exp, exp, literal=True),
      b.template('[, %s, %s]', exp, exp, literal=True),
      b.template('[%s,, %s]', exp, exp, literal=True),
      b.template('[%s, %s,,]', exp, exp, literal=True),
  )

  property_name = b.most_of(
    ids,
    strings,
    numbers,
    b.template('[%s]', exp, literal=True),
  )

  property_assignment = b.template(
      '%s: %s', property_name, exp, composite_literal=True)

  objects = b.most_of(
      b.element_of('{}'),
      b.template('{%s}', property_assignment, literal=True),
      b.template('{%s, %s}', property_assignment, property_assignment, literal=True),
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
    choices.append(b.template(f' {op} %s', ids))
    choices.append(b.template(f'%s {op} ', ids))

  choices.append(b.template(f'(%s)', complex_exp))

  complex_exp.finalize(b.most_of(*complex_choices))
  exp.finalize(b.most_of(*choices))
  return exp


def run_all():
  exp = setup()
  count = 0
  for i, root in exp.enumerate():
    count += 1
    if i % 10 == 0:
      try:
        assert root.get_value()
        #print(root.get_value())
        #print(root.get_literals())
      except AssertionError:
        print(str(root))
        raise
  print(count)
  print(exp.estimated_count())


def type_of(value):
  assert isinstance(value, str)
  assert value
  if value[0].isnumeric() or value[0] in ['+', '-']:
    return Type.NUMBER
  if value[0] == '[':
    return Type.ARRAY
  if value[0] == '{':
    return Type.OBJECT
  if value[0] == '"':
    return Type.STRING
  return Type.OTHER


class Literal:
  def __init__(self, value):
    self.value = value
    self.type = type_of(value)


class PatternType:
  def __init__(self, ptype, pvalue):
    self.ptype = ptype
    self.pvalue = pvalue

  @property
  def pattern(self):
    return f'{self.ptype}{self.pvalue}'


class Pattern:
  def __init__(self, pattern):
    self.pattern = []
    while pattern:
      ptype = pattern[0]
      pvalue = pattern[1]
      pattern = pattern[2:]
      self.pattern.append(PatternType(ptype, pvalue))


PATTERNS = (
  ['a1a1a1'] * 1 +
  ['a1a1a2'] * 1 +
  ['a1a2a1'] * 1 +
  ['a1a2a3'] * 1 +
  ['a1a1b1'] * 10 +
  ['a1a2b1'] * 5 +
  ['a1b1b1'] * 1 +
  ['a1b1b2'] * 1 +
  ['a1b1a1'] * 1 +
  ['a1b1a2'] * 1 +
  ['a1b1c1'] * 5
)
PATTERNS = list(map(Pattern, PATTERNS))


def random_pattern():
  return random.choice(PATTERNS)


def inp():
  b = UnlimitedDomainBuilder(2)
  params = b.template('[, %s]', exp),


class TypeMap:
  def __init__(self, literals):
    self.literals = list(map(Literal, literals))
    self.d = defaultdict(list)
    self.top_type = None
    top_count = 0
    for literal in self.literals:
      type_container = self.d[literal.type]
      type_container.append(literal)
      if len(type_container) > top_count:
        top_count = len(type_container)
        self.top_type = literal.type

  @property
  def top_types(self):
    assert self.top_type
    return self.d[self.top_type]



class InputBuilder():
  def __init__(self):
    self.literals = [i.get_value() for i in literals().iterate()]
    self.glob_type_map = TypeMap(self.literals)

  def choose_type(self, own_type_map, ptype=None):
    assert not ptype or isinstance(ptype, Type)
    if (random.random() < 0.7 and
        own_type_map.literals and
        (own_type_map.d[ptype] or not ptype)):
      if ptype:
        return random.choice(own_type_map.d[ptype])
      if random.random() < 0.7:
        return random.choice(own_type_map.top_types)
      return random.choice(own_type_map.literals)
    if ptype:
      return random.choice(self.glob_type_map.d[ptype])
    if random.random() < 0.7 and own_type_map.top_type:
      return random.choice(self.glob_type_map.d[own_type_map.top_type])
    return random.choice(self.glob_type_map.literals)

  def pattern_set(self, own_type_map):
    pattern = random_pattern()
    chosen = {}
    result = self.pattern_set_rec(pattern.pattern, chosen, own_type_map)
    return [r.value for r in result]


  def pattern_set_rec(self, pattern, chosen, own_type_map):
    if not pattern:
      return []
    head = pattern[0]
    tail = pattern[1:]
    if head.pattern in chosen:
      t1 = chosen[head.pattern]
    elif head.ptype in chosen:
      t1 = self.choose_type(own_type_map, chosen[head.ptype].type)
    else:
      t1 = self.choose_type(own_type_map)
    chosen[head.pattern] = t1
    chosen[head.ptype] = t1
    return [t1] + self.pattern_set_rec(tail, chosen, own_type_map)


  def input_set(self, exp):
    own_literals = list(dict.fromkeys(exp.get_literals()).keys())
    own_type_map = TypeMap(own_literals)

    s1 = self.pattern_set(own_type_map)
    s2 = self.pattern_set(own_type_map)

    def input(t):
      params = ', '.join(t)
      return f'[{params}]'

    inputs = itertools.zip_longest(s1, s2)
    return input(list(input(params) for params in inputs))


HEADER_TMPL = """\
function t(f, i, h) {
  try {
    print("v8-foozzie source: " + h);
    for (let [a, b, c] of i) {
      %PrepareFunctionForOptimization(f);
      f(...a);
      f(...b);
      %OptimizeFunctionOnNextCall(f);
      print(f(...c));
      %ClearFunctionFeedback(f);
    }
  } catch (e) {
    print(e);
  }
}
"""

TMPL = """\
function f%(num)d(a, b) {
  return %(exp)s;
}
const i%(num)d = [
%(inputs)s
];
t(f%(num)d, i%(num)d, "%(hsh)s");
"""


def create_case(num, root, input_builder):
  expression = root.get_value()
  hsh_byte1 = hashlib.sha1(expression.encode('utf-8')).hexdigest()[:1]
  hsh_byte2 = f'{min(root.get_num_leaves() // 2, 15):x}'
  hsh = hsh_byte1 + hsh_byte2

  # TODO: maybe find better exhaustive iteration pattern?
  inputs = [input_builder.input_set(root) for _ in range(8)]
  inputs = [f'  {i}' for i in inputs]
  inputs = ',\n'.join(inputs)
  return TMPL % {'num': num, 'exp': expression, 'inputs': inputs, 'hsh': hsh}


def write_random_flags(flag_file, experiments, additional_flags):
  with flag_file.open('w', encoding ='utf-8') as f:
    flags = choose_extra_flags(experiments, additional_flags)
    f.write(' '.join(flags))


def next_x(x, it):
  result = None
  for i in range(x):
    try:
      result = next(it)
    except StopIteration:
      pass
  return result

# TODO: Improve handling when estimated cases are larger than requested.
def run(out_dir, num_files, experiments, additional_flags):
  input_builder = InputBuilder()
  exp = setup()
  total_requested = num_files * CASES_PER_FILE
  total_estimated = exp.estimated_count()
  skip_count = total_estimated // total_requested
  print(f'Estimated cases total: {total_estimated}, '
        f'requested cases total: {total_requested}')
  it = exp.iterate()
  for num_file in range(num_files):
    output_file = out_dir / f'fuzz-{num_file}.js'
    flag_file = out_dir / f'flags-{num_file}.js'
    write_random_flags(flag_file, experiments, additional_flags)
    with output_file.open('w', encoding ='utf-8') as f:
      f.write(HEADER_TMPL);
      f.write('\n')

      for num_case in range(CASES_PER_FILE):
        root = next_x(skip_count, it)
        if not root:
          return
        f.write(create_case(num_case, root, input_builder))
        f.write('\n')


def load_json(file_name):
  assert file_name.is_file, f'File {file_name} not found.'
  with file_name.open() as f:
    return json.load(f)


def choose_extra_flags(experiments, additional_flags):
  # Add additional flags to second config based on experiment percentages.
  extra_flags = [];
  for p, flags in additional_flags:
    if random.random() < p:
      for flag in flags.split(' '):
        extra_flags.append(f'--second-config-extra-flags={flag}')

  # Calculate flags determining the experiment.
  acc = 0;
  threshold = random.random() * 100;
  for prob, first_config, second_config, second_d8 in experiments:
    acc += prob;
    if acc > threshold:
      return [
        '--first-config=' + first_config,
        '--second-config=' + second_config,
        '--second-d8=' + second_d8,
      ] + extra_flags;

  # Unreachable.
  assert(False);


def main():
  parser = argparse.ArgumentParser()
  parser.add_argument(
    '-o', required=True)
  parser.add_argument(
    '-n', type=int, required=True)

  options = parser.parse_args()
  out_dir = pathlib.Path(options.o)
  assert out_dir.is_dir
  app_dir = os.environ.get('APP_DIR')
  assert app_dir
  app_dir = pathlib.Path(app_dir).resolve()
  assert app_dir, 'Expecting APP_DIR environment variable.'
  experiments = load_json(app_dir / 'v8_fuzz_experiments.json')
  additional_flags = load_json(app_dir / 'v8_fuzz_flags.json')

  run(out_dir, options.n, experiments, additional_flags)
  #run_all()

if __name__ == "__main__":
  main()
  sys.exit(0)
