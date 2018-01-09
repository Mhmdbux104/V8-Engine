# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

from . import base

from ..local.variants import ALL_VARIANTS, ALL_VARIANT_FLAGS, FAST_VARIANT_FLAGS


FAST_VARIANTS = set(["default", "turbofan"])
STANDARD_VARIANT = set(["default"])


class VariantProcDispatcher(base.TestProc):
  def __init__(self, variants):
    super(VariantProcDispatcher, self).__init__()
    self._variant_procs = {}
    self._variants = set(variants)

  def next_test(self, test):
    return self._get_variant_proc(test).next_test(test)

  def result_for(self, test, result, is_last):
    self._get_variant_proc(test).result_for(test, result, is_last)

  def _get_variant_proc(self, test):
    key = test.suite.name
    proc = self._variant_procs.get(key, None)
    if proc is None:
      proc = test.suite.create_variant_proc(self._variants)
      proc._next_proc = self._next_proc
      proc._prev_proc = self._prev_proc
      self._variant_procs[key] = proc
    return proc


class VariantProcBase(base.TestProcProducer):
  def __init__(self, name):
    super(VariantProcBase, self).__init__(name)
    self._next_test_iter = {}

  def _next_test(self, test):
    self._init_test(test)
    return self._try_send_new_subtest(test)

  def _result_for(self, test, subtest, result, is_last):
    if not is_last:
      self._send_result(test, result, is_last=False)
      return

    has_sent = self._try_send_new_subtest(test)
    self._send_result(test, result, is_last=not has_sent)

  def _init_test(self, test):
    self._next_test_iter[test.procid] = iter(self._variants_gen(test))

  def _try_send_new_subtest(self, test):
    while True:
      try:
        variant, flags, suffix = next(self._next_test_iter[test.procid])
      except StopIteration:
        del self._next_test_iter[test.procid]
        return False

      subtest = self._create_subtest(test, '%s-%s' % (variant, suffix),
                                     variant=variant, flags=flags)
      if self._send_test(subtest):
        return True

  def _variants_gen(self, test):
    """Generator producing (variant, flags, procid suffix) tuples."""
    raise NotImplementedError()


class VariantProc(VariantProcBase):
  def __init__(self, variants):
    super(VariantProc, self).__init__('VariantProc')

    self._all_variants = ALL_VARIANTS & variants
    self._fast_variants = FAST_VARIANTS & variants
    self._standard_variant = STANDARD_VARIANT & variants

  def _variants_gen(self, test):
    flags_set = self._get_flags_set(test)
    for n, variant in enumerate(self._get_variants(test)):
      yield (variant, flags_set[variant][0], n)

  def _get_flags_set(self, test):
    if test.only_fast_variants:
      return FAST_VARIANT_FLAGS
    else:
      return ALL_VARIANT_FLAGS

  def _get_variants(self, test):
    if test.only_standard_variant:
      return self._standard_variant
    if test.only_fast_variants:
      return self._fast_variants
    return self._all_variants
