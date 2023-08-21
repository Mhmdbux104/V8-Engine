# Copyright 2023 the V8 project authors. All rights reserved.
# Redistribution and use in source and binary forms, with or without
# modification, are permitted provided that the following conditions are
# met:
#
#     * Redistributions of source code must retain the above copyright
#       notice, this list of conditions and the following disclaimer.
#     * Redistributions in binary form must reproduce the above
#       copyright notice, this list of conditions and the following
#       disclaimer in the documentation and/or other materials provided
#       with the distribution.
#     * Neither the name of Google Inc. nor the names of its
#       contributors may be used to endorse or promote products derived
#       from this software without specific prior written permission.
#
# THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
# "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
# LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR
# A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT
# OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL,
# SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT
# LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
# DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY
# THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT
# (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE
# OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.

"""Contains all project-specific configuration and entities for V8/Tets262 host."""

import logging

from blinkpy.w3c.local_wpt import LocalRepo
from blinkpy.w3c.wpt_github import GitHubRepo, PROVISIONAL_PR_LABEL
from blinkpy.w3c.chromium_finder import absolute_chromium_dir
from blinkpy.w3c.chromium_configs import ProjectConfig

_log = logging.getLogger(__name__)

class Test262GitHub(GitHubRepo):
    def __init__(self,
                 host,
                 user=None,
                 token=None,
                 pr_history_window=1000):
        super(Test262GitHub, self).__init__(
            gh_org='tc39',
            gh_repo_name='test262',
            export_pr_label='v8-export',
            provisional_pr_label=PROVISIONAL_PR_LABEL,
            host=host,
            user=user,
            token=token,
            pr_history_window=pr_history_window,
            main_branch='main',
            min_expected_prs=0)

    @property
    def skipped_revisions(self):
        return []

class LocalTest262(LocalRepo):
    def __init__(self, host, gh_token=None):
        super(LocalTest262, self).__init__(
            name='Test262',
            gh_org='tc39',
            gh_repo_name='test262',
            gh_ssh_url_template='https://{}@github.com/%s/%s.git' % ('tc39', 'test262'),
            mirror_url=None,
            default_committer_email='V8 Test262 Sync',
            default_committer_name='v8-test262-autoroller@chromium.org',
            relative_tests='test/test262/data',
            host=host,
            gh_token=gh_token,
            main_branch='main')

class V8Test262Config(ProjectConfig):
    def __init__(self, filesystem):
        super().__init__(filesystem)
        self.relative_tests_path = 'test/test262/local-tests/test/staging'
        self.revision_footer = 'Test262-Export-Revision: '
        self.gerrit_project = 'v8/v8'
        self.gerrit_branch = 'main'
        self.github_factory = Test262GitHub
        self.local_repo_factory  = LocalTest262

    @property
    def project_root(self):
        return absolute_chromium_dir(self.filesystem) + '/v8'

    @property
    def test_root(self):
        return self.project_root + '/' + self.relative_tests_path

    @property
    def pr_updated_comment_template(self):
        return ('Successfully updated Test262 GitHub pull request with '
                'new revision "{subject}": {pr_url}')

    @property
    def inflight_cl_comment_template(self):
        return (
            'Exportable changes to test262 were detected in this CL '
            'and a pull request in the upstream repo has been made: {pr_url}.\n\n'
            'When this CL lands, the bot will automatically merge the PR '
            'on GitHub if the required GitHub checks pass.')
