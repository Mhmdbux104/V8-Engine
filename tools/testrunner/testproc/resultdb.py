# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import json
import logging
import pprint
import re
import requests
import os

from . import base
from testrunner.testproc.indicators import (
    base_test_record,
    formatted_result_output,
    ProgressIndicator,
)


def strip_ascii_control_characters(unicode_string):
  return re.sub(r'[^\x20-\x7E]', '?', str(unicode_string))


class ResultDBIndicator(ProgressIndicator):

  def __init__(self, context, options, test_count):
    super(ResultDBIndicator, self).__init__(context, options, test_count)
    self._requirement = base.DROP_PASS_OUTPUT
    self.rpc = ResutDB_RPC()

  def on_test_result(self, test, result):
    for run, sub_result in enumerate(result.as_list):
      self.send_result(test, sub_result, run)

  def send_result(self, test, result, run):
    # We need to recalculate the observed (but lost) test behaviour.
    # Here `result.has_unexpected_output` just means that we did not get the 
    # expected behaviour which might be to pass or to fail. The expected 
    # behaviour is stored in `test.is_fail`. If the 2 differ we have an actual
    # test failure (expected or not). 
    test_overved_as_failing = (result.has_unexpected_output != test.is_fail)
    rdb_result = dict(
        testId=strip_ascii_control_characters(test),
        status='FAIL' if test_overved_as_failing else 'PASS',
        expected=(not result.has_unexpected_output),
    )

    if result.output and result.output.duration:
      rdb_result.update(duration=f'{result.output.duration}ms')
    if result.has_unexpected_output:
      formated_output = formatted_result_output(result)
      sanitized = strip_ascii_control_characters(formated_output)
      # TODO(liviurau): do we have a better presentation data for this?
      # Let's make sure we are not sending huge amounts of data as well.
      rdb_result.update(summaryHtml=f'<pre>{sanitized}</pre>')
    record = base_test_record(test, result, run)
    rdb_result.update(tags=self.extract_tags(record))
    self.rpc.send(rdb_result)

  def extract_tags(self, record):
    tags = []
    for k, v in record.items():
      if type(v) == list:
        for item in v:
          tags.append(dict(key=k, value=strip_ascii_control_characters(item)))
      else:
        tags.append(dict(key=k, value=strip_ascii_control_characters(v)))
    return tags
    


class ResutDB_RPC:

  def __init__(self):
    self.session = None
    luci_context = os.environ.get('LUCI_CONTEXT')
    # TODO(liviurau): use a factory method and return None in absence of
    # necessary context.
    if not luci_context:
      logging.warning(f'No LUCI_CONTEXT found. No results will be sent to ResutDB.')
      return
    with open(luci_context, mode="r", encoding="utf-8") as f:
      config = json.load(f)
    sink = config.get('result_sink', None)
    if not sink:
      logging.warning(f'No ResultDB sink found. No results will be sent to ResutDB.')
      return
    self.session = requests.Session()
    self.session.headers = {
        'Content-Type': 'application/json',
        'Accept': 'application/json',
        'Authorization': f'ResultSink {sink.get("auth_token")}',
    }
    self.url = f'http://{sink.get("address")}/prpc/luci.resultsink.v1.Sink/ReportTestResults'

  def send(self, result):
    if self.session:
      payload = dict(testResults=[result])
      try:
        self.session.post(self.url, json=payload).raise_for_status()
      except Exception as e:
        logging.error(f'Request failed: {payload}')
        raise e

  def __del__(self):
    if self.session:
      self.session.close()
