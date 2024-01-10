# Copyright 2023 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import unittest
import mocks

from pyfakefs import fake_filesystem_unittest
from v8configs import to_object
from v8_importer import V8TestImporter, GitFileStatus


fake_host = to_object({
    'project_config': {
        'project_root': '.',
        'paths_to_sync' :[
            {
                "source": "test/staging",
                "destination": "test/test262/local-tests/test/staging"
            }
        ]
    },
})

class Test_TestV8Importer(fake_filesystem_unittest.TestCase):

    def test_phases(self):
        importer = V8TestImporter('ALL', fake_host)
        self.assertTrue(importer.run_prebuild_phase())
        self.assertTrue(importer.run_build_phase())
        self.assertTrue(importer.run_postbuild_phase())
        self.assertTrue(importer.run_upload_phase())

        importer = V8TestImporter('PREBUILD', fake_host)
        self.assertTrue(importer.run_prebuild_phase())
        self.assertFalse(importer.run_build_phase())
        self.assertFalse(importer.run_postbuild_phase())
        self.assertFalse(importer.run_upload_phase())

        importer = V8TestImporter('POSTBUILD', fake_host)
        self.assertFalse(importer.run_prebuild_phase())
        self.assertFalse(importer.run_build_phase())
        self.assertTrue(importer.run_postbuild_phase())
        self.assertFalse(importer.run_upload_phase())

        importer = V8TestImporter('UPLOAD', fake_host)
        self.assertFalse(importer.run_prebuild_phase())
        self.assertFalse(importer.run_build_phase())
        self.assertFalse(importer.run_postbuild_phase())
        self.assertTrue(importer.run_upload_phase())

    def test_sync_folders(self):
        self.setUpPyfakefs(allow_root_user=True)

        destination = 'test/test262/local-tests/test/staging'
        self.fs.create_file(f'{destination}/test1.js')
        self.fs.create_file(f'{destination}/features.txt')
        self.fs.create_file(f'{destination}/f1/test1.js')
        self.fs.create_file(f'{destination}/f1/test2.js')

        def get_git_file_status(*args):
            path = str(args[2])
            self.assertFalse(path.endswith('features.txt'))
            return GitFileStatus.ADDED if path.endswith('test1.js') else GitFileStatus.UNKNOWN

        importer = V8TestImporter('X', fake_host)
        importer.local_test262 = to_object({
            'path': '.',
        })
        importer.get_git_file_status = get_git_file_status


        importer.sync_folders('a', 'b')


        self.assertFalse(self.fs.exists(f'{destination}/test1.js'))
        self.assertTrue(self.fs.exists(f'{destination}/features.txt'))
        self.assertFalse(self.fs.exists(f'{destination}/f1/test1.js'))
        self.assertTrue(self.fs.exists(f'{destination}/f1/test2.js'))


    def test_remove_deleted_tests(self):
        self.setUpPyfakefs(allow_root_user=True)
        self.fs.create_file('test/test262/test262.status', contents=(
            "n'importe quoi\n"
            "...\n"
            "  'folder1/sometest1': [FAIL],\n"
            "  'deleted_testname': [FAIL],\n"
            "  'folder2/sometest1': [FAIL],\n"
            "  'folder2/sometest2': [FAIL],\n"
            "...\n"
        ))

        def run_git_command(*args):
            return 'test/deleted_testname.js\n'

        importer = V8TestImporter('X', fake_host)
        importer.test262_git = to_object({
            'run': run_git_command,
        })

        tests = importer.remove_deleted_tests('a', 'b')
        self.assertEquals([
                "n'importe quoi\n", '...\n',
                "  'folder1/sometest1': [FAIL],\n",
                "  'folder2/sometest1': [FAIL],\n",
                "  'folder2/sometest2': [FAIL],\n",
                '...\n'
            ], tests)

    def test_failed_tests_to_status_lines(self):
        importer = V8TestImporter('X', fake_host)
        result = importer.failed_tests_to_status_lines(['test1', 'test2'])
        self.assertSequenceEqual([
                "  'test1': [FAIL],\n",
                "  'test2': [FAIL],\n"
            ], result)

    def test_rewrite_status_file_content(self):
        updated_status = ['some_testname\n', 'some randome line\n',
                          'some other testname\n', '\n',
                          ']\n']
        added_lines = ['new test 1\n', 'new test 2\n']

        importer = V8TestImporter('X', fake_host)
        result = importer.rewrite_status_file_content(updated_status, added_lines, '12345678v8rev', 'ABCDEF01test262rev')

        self.assertEquals(['some_testname\n',
            'some randome line\n',
            'some other testname\n',
            '\n####',
            '# Import test262@ABCDEF01\n',
            '# '
            'https://chromium.googlesource.com/external/github.com/tc39/test262/+log/12345678..ABCDEF01\n',
            '[ALWAYS, {\n',
            'new test 1\n',
            'new test 2\n',
            '}],\n',
            '# End import test262@ABCDEF01\n',
            '####\n',
            '\n',
            ']\n'
        ], result)

    def test_get_updated_tests(self):
        def run_git_command(*args):
            return ('test/some_testname.js\n'
                    ' test/should_not_match.js\n'
                    'test/should_not_match2.js \n'
                    'practically garbage\n')

        importer = V8TestImporter('X', fake_host)
        importer.test262_git = to_object({
            'run': run_git_command,
        })

        tests = importer.get_updated_tests('a', 'b')
        self.assertEquals(['some_testname'], tests)


if __name__ == '__main__':
    unittest.main()
