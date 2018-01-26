# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import random

from . import base


# TODO(majeski): Maybe we should not use the same seed multiple times when the
# seed is not None?
class SeedProc(base.TestProcProducer):
  def __init__(self, count, seed=None):
    """
    Args:
      count: How many subtests with different seeds to create for each test.
        0 means infinite.
      seed: seed to append to the first subtest. For other subtests or in case
        of None seed is randomized.
    """
    super(SeedProc, self).__init__('Seed')
    self._count = count
    self._seed = seed
    self._gens = {}

    self._seeds = []
    if self._count:
      if self._seed:
        self._seeds = [self._seed] * self._count
      while len(self._seeds) < self._count:
        self._seeds.append(self._random_seed())

  def setup(self, requirement=base.DROP_RESULT):
    super(SeedProc, self).setup(requirement)

    # SeedProc is optimized for dropping the result
    assert requirement == base.DROP_RESULT

  def _next_test(self, test):
    self._gens[test.procid] = self._create_gen(test)
    self._try_send_next_test(test)

  def _result_for(self, test, subtest, result):
    self._try_send_next_test(test)

  def _create_gen(self, test):
    def create_subtest(idx, val):
      return self._create_subtest(test, idx, flags=['--random-seed=%d' % val])

    if self._seeds:
      for i, seed in enumerate(self._seeds):
        yield create_subtest(i, seed)
      return

    # Infinite generator
    count = 0
    if self._seed:
      while True:
        yield create_subtest(count, self._seed)
        count += 1

    while not self._count or count < self._count:
      yield create_subtest(count, self._random_seed())
      count += 1

  def _random_seed(self):
    seed = 0
    while not seed:
      seed = random.SystemRandom().randint(-2147483648, 2147483647)
    return seed

  def _try_send_next_test(self, test):
    if not self.is_stopped:
      for subtest in self._gens[test.procid]:
        self._send_test(subtest)
        return

    del self._gens[test.procid]
    self._send_result(test, None)
