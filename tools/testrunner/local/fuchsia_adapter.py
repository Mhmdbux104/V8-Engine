

import collections
import os
import sys

from contextlib import contextmanager


BASE_DIR = os.path.normpath(
    os.path.join(os.path.dirname(os.path.abspath(__file__)), '..' , '..', '..'))
FUCHSIA_DIR = os.path.join(BASE_DIR, 'build', 'fuchsia')

sys.path.insert(0, FUCHSIA_DIR)

import fvdl_target
import run_test_package


PACKAGE_PATHS = ['out/fuchsia/gen/test/unittests/v8_unittests/v8_unittests.far']

Args = collections.namedtuple('Args', ['out_dir', 'target_cpu', 'require_kvm',
                      'enable_graphics', 'hardware_gpu',
                      'with_network', 'cpu_cores', 'ram_size_mb',
                      'logs_dir', 'custom_image', 'code_coverage'])
ARGS = Args(
  out_dir='/home/machenbach/v8/v8/v8/out/fuchsia',
  target_cpu='x64',
  require_kvm=True,
  enable_graphics=False,
  hardware_gpu=False,
  with_network=False,
  cpu_cores=4,
  ram_size_mb=8192,
  logs_dir=None, 
  custom_image=None,
  code_coverage=None,
)

@contextmanager
def create_target():

  with fvdl_target.FvdlTarget.CreateFromArgs(ARGS) as target:

    target.Start()
    target.StartSystemLog('out/fuchsia/gen/test/unittests/v8_unittests/v8_unittests.far')


    with run_test_package.InstallTestPackage(target, PACKAGE_PATHS) as kernel_logger:
      yield target, kernel_logger


def call_unittest(target, name, kernel_logger):
  # TODO: Get stdout from fuchsia test runner.
  run_package_args = run_test_package.RunTestPackageArgs.FromCommonArgs(ARGS)
  run_test_package.RunTest(
    target, None, PACKAGE_PATHS, 'v8_unittests', '1',
    ['--gtest_filter=%s' % name],
    run_package_args, kernel_logger)
