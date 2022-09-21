# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import requests
import json
import os

from . import base
from testrunner.testproc.indicators import (
    formated_result_output,
    test_record,
    ProgressIndicator,
)


class ResultDBIndicator(ProgressIndicator):

  def __init__(self, context, options, test_count):
    super(ResultDBIndicator, self).__init__(context, options, test_count)
    self._requirement = base.DROP_PASS_OUTPUT
    self.rpc = ResutDB_RPC()

  def on_test_result(self, test, result):
    if result.is_rerun:
      results = result.results
    else:
      results = [result]
    for run, sub_result in enumerate(results):
      self.send_result(test, sub_result, run)

  def send_result(self, test, result, run):
    test_failed = (result.has_unexpected_output != test.is_fail)
    rdb_result = dict(
        testId=f'{test}/{test.variant}',
        status='FAIL' if test_failed else 'PASS',
        expected=(not result.has_unexpected_output),
    )

    if result.output and result.output.duration:
      rdb_result.update(duration=f'{result.output.duration}ms')
    if result.has_unexpected_output:
      rdb_result.update(
          summaryHtml=f'<pre>{formated_result_output(result)}</pre>')
    tags = []
    for k, v in test_record(test, result, run).items():
      if type(v) == list:
        for item in v:
          tags.append(dict(key=k, value=str(item)))
      else:
        tags.append(dict(key=k, value=str(v)))
    rdb_result.update(tags=tags)
    import pprint
    #pprint.pprint(rdb_result)
    if False:
      print("---")
      pprint.pprint(result.__dict__)
      print("---")
      pprint.pprint(test.__dict__)
      print("---")
    self.rpc.send(rdb_result)


class ResutDB_RPC():

  def __init__(self):
    luci_context = os.environ.get('LUCI_CONTEXT')
    if not luci_context:
      print(f'No LUCI_CONTEXT found. No results will be sent to ResutDB.')
      self.session = None
      return
    with open(luci_context, mode="r", encoding="utf-8") as f:
      config = json.load(f)
    sink = config.get('result_sink', None)
    if not sink:
      print(f'No ResultDB sink found. No results will be sent to ResutDB.')
      self.session = None
      return
    self.session = requests.Session()
    self.session.headers = {
        'Content-Type': 'application/json',
        'Accept': 'application/json',
        'Authorization': f'ResultSink {sink.get("auth_token")}',
    }
    self.url = f'http://{sink.get("address")}/prpc/luci.resultsink.v1.Sink/ReportTestResults'
    self.count = 0

  def send(self, result):
    if self.session:
      self.session.post(
          self.url, json={
              'testResults': [result]
          }).raise_for_status()
      self.count += 1

  def __del__(self):
    if self.session:
      self.session.close()
