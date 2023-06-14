

from collections.abc import Callable
from http.server import BaseHTTPRequestHandler, HTTPServer
import socket
from threading import Thread
from typing import Any

# Third-party imports...
import requests
import unittest


import os
import sys

# Needed because the test runner contains relative imports.
TOOLS_PATH = os.path.dirname(
    os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
sys.path.append(TOOLS_PATH)

# Standard library imports...
from testrunner.testproc.resultdb import ResultDBIndicator
from testrunner.local.command import BaseCommand
from testrunner.objects.output import Output

class RDBRequestHandler(BaseHTTPRequestHandler):
  def do_POST(self):
    content_length = int(self.headers['Content-Length'])
    post_data = self.rfile.read(content_length)
    self.server.register_post_data(post_data)
    self.send_response(requests.codes.ok)
    self.end_headers()
    return

def get_free_port():
  s = socket.socket(socket.AF_INET, type=socket.SOCK_STREAM)
  s.bind(('localhost', 0))
  _, port = s.getsockname()
  s.close()
  return port

class RDBMockServer(HTTPServer):
  def __init__(self) -> None:
    self.port = get_free_port()
    super().__init__(('localhost', self.port), RDBRequestHandler)
    self.thread = Thread(target=self.serve_forever)
    self.thread.daemon = True
    self.thread.start()
    self.post_data = []

  def register_post_data(self, data):
    self.post_data.append(data)

  @property
  def address(self):
    return f'localhost:{self.port}'


class TestSequenceProc(unittest.TestCase):
    def test_wrong_usage(self):
      server = RDBMockServer()
      self.rdb = ResultDBIndicator(context=None, options=None, test_count=0,
          sink=dict(auth_token='none', address=server.address))

      from collections import namedtuple
      Test = namedtuple('Test', [
          'is_fail', 'rdb_test_id', 'expected_outcomes', 'framework_name',
          'full_name', 'random_seed', 'shard_id', 'shard_count', 'shell',
          'variant', 'variant_flags', 'processor_name', 'subtest_id','path'
          ])
      Result = namedtuple('Result', [
          'has_unexpected_output', 'output', 'cmd'
          ])

      self.rdb.send_result(
          Test(True, '//test262/123', [], 'unittest', 'test-123', 0, 1, 2,
              '', 'default', [], 'none', None, '/tmp/test/some_test/123'),
          Result(False, Output(), BaseCommand('echo')), 1)

      self.assertEqual(len(server.post_data), 1)
      import json
      data = json.loads(server.post_data[0])
      self.assertEqual(data['testResults'][0]['testId'], '//test262/123')


if __name__ == '__main__':
    unittest.main()
