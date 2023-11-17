#!/usr/bin/env vpython3
# Copyright 2023 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import sys
import unittest

from mock import patch

import roll_merge_gerrit


V8_VERSION_FILE = """
#define V8_MAJOR_VERSION 1
#define V8_MINOR_VERSION 2
#define V8_BUILD_NUMBER 3
#define V8_PATCH_LEVEL 0
""".encode('utf-8')


class TestStats(unittest.TestCase):
  @patch('gerrit_util.QueryChanges',
         return_value=[{'subject': 'Update V8 to version 1.2.3'}])
  @patch('gerrit_util.CherryPick')
  @patch('gerrit_util.GetFileContents', return_value=V8_VERSION_FILE)
  @patch('gerrit_util.CallGerritApi', side_effect=[
      None,
      {'labels': {'Code-Review': {'all': [{'value': 1}]}}},
      {'ref': 'refs/heads/roll', 'revision': 'beefdead'},
      {'tags': ['1.2.1']},
      {'revision': 'beefdead'}])
  @patch('gerrit_util.ChangeEdit')
  @patch('gerrit_util.GetChangeCommit', side_effect=[
      {'commit': 'deadbeef', 'subject': 'Fix everything'},
      {'commit': 'beefdead'}])
  @patch('gerrit_util.SetChangeEditMessage')
  @patch('gerrit_util.PublishChangeEdit')
  @patch('gerrit_util.SetReview')
  @patch('gerrit_util.AddReviewers')
  @patch('gerrit_util.SubmitChange',
         return_value={'status': 'MERGED', 'project': 'v8/v8'})
  @patch('gerrit_util.CreateGerritTag')
  def test_happy_path(self, mock_changes, mock_cherry, mock_file, mock_api, *args):
    roll_merge_gerrit.main(['deadbeef'])


if __name__ == '__main__':
  unittest.main()
