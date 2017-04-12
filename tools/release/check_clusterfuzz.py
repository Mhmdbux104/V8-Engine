#!/usr/bin/env python
# Copyright 2014 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""
Script to check for new clusterfuzz issues since the last rolled v8 revision.

Returns a json list with test case IDs if any.

Security considerations: The security key and request data must never be
written to public logs. Public automated callers of this script should
suppress stdout and stderr and only process contents of the results_file.
"""


import argparse
import httplib
import json
import os
import re
import sys
import urllib
import urllib2


# Constants for the clusterfuzz backend.
HOSTNAME = "backend-dot-cluster-fuzz.appspot.com"

# Crash patterns.
V8_INTERNAL_RE = re.compile(r"^v8::internal.*")
ANY_RE = re.compile(r".*")


def APIRequest(key, **params):
  """Send a request to the clusterfuzz api.

  Returns a json dict of the response.
  """

  params["api_key"] = key
  params = urllib.urlencode(params)

  headers = {"Content-type": "application/x-www-form-urlencoded"}

  try:
    conn = httplib.HTTPSConnection(HOSTNAME)
    conn.request("POST", "/_api/", params, headers)

    response = conn.getresponse()

    # Never leak "data" into public logs.
    data = response.read()
  except:
    raise Exception("ERROR: Connection problem.")

  try:
    return json.loads(data)
  except:
    raise Exception("ERROR: Could not read response. Is your key valid?")

  return None


def Main():
  parser = argparse.ArgumentParser()
  parser.add_argument("-k", "--key-file", required=True,
                      help="A file with the clusterfuzz api key.")
  parser.add_argument("-r", "--results-file",
                      help="A file to write the results to.")
  options = parser.parse_args()

  # Get api key. The key's content must never be logged.
  assert options.key_file
  with open(options.key_file) as f:
    key = f.read().strip()
  assert key

  results = []
  args = {
    "job_type": "linux_asan_d8_dbg",
    "reproducible": "True",
    "open": "True",
  }

  # Never print issue details in public logs.
  issues = APIRequest(key, **args)
  assert issues is not None
  for issue in issues:
    #if V8_INTERNAL_RE.match(issue["crash_state"]):
      print issue["id"]
      print issue["regression"] # V8 cp range like 12345:12346

  args = {
    "job_type": "linux_asan_chrome_mp",
    "reproducible": "True",
    "open": "True",
  }

  # Never print issue details in public logs.
  issues = APIRequest(key, **args)
  assert issues is not None
  for issue in issues:
    #if V8_INTERNAL_RE.match(issue["crash_state"]):
      print issue["id"]
      print issue["regression"] # Chromium cp range like 123456:123459


if __name__ == "__main__":
  sys.exit(Main())
