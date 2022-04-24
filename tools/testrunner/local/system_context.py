# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import collections
import os
import sys

from contextlib import contextmanager

BASE_DIR = os.path.normpath(
    os.path.join(os.path.dirname(os.path.abspath(__file__)), '..' , '..', '..'))
FUCHSIA_DIR = os.path.join(BASE_DIR, 'build', 'fuchsia')

sys.path.insert(0, FUCHSIA_DIR)

import device_target
import fvdl_target
import run_test_package

Args = collections.namedtuple('Args', ['out_dir', 'target_cpu', 'require_kvm',
                      'enable_graphics', 'hardware_gpu',
                      'with_network', 'cpu_cores', 'ram_size_mb',
                      'logs_dir', 'custom_image', 'code_coverage', 'host',
                      'node_name', 'port', 'ssh_config', 'fuchsia_out_dir',
                      'os_check', 'system_image_dir'])

PACKAGE_PATHS = ['out/fuchsia/gen/test/unittests/v8_unittests/v8_unittests.far']

class CommandContext():
  def execute(cmd):
    return cmd.execute()


class SystemContext():

  @contextmanager
  def main_process_context(self):
    yield CommandContext()

  def worker_process_args(self, main_context):
    # Arguments are pickeled and sent to subprocess workers.
    return []

  @contextmanager
  def worker_process_context(self):
    yield CommandContext()


ARGS  = Args(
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
  host=None,
  node_name=None,
  port=None,
  ssh_config=None,
  fuchsia_out_dir='/home/machenbach/v8/v8/v8/out/fuchsia',
  os_check='ignore',
  system_image_dir=None,
)


class FuchsiaCommandContext():
  def __init__(self, target, kernel_logger):
    self.target = target
    self.kernel_logger = kernel_logger
    self.run_package_args = run_test_package.RunTestPackageArgs.FromCommonArgs(ARGS)

  def execute(self, cmd):
    return cmd.execute(self)


class FuchsiaSystemContext(SystemContext):

  @contextmanager
  def main_process_context(self):
    with fvdl_target.FvdlTarget.CreateFromArgs(ARGS) as target:
      target.Start()
      target.StartSystemLog('out/fuchsia/gen/test/unittests/v8_unittests/v8_unittests.far')

      with run_test_package.InstallTestPackage(target, PACKAGE_PATHS) as kernel_logger:
        yield FuchsiaCommandContext(target, kernel_logger)

  def worker_process_args(self, main_context):
    return [main_context.target._host_ssh_port] # TODO: Make public

  @contextmanager
  def worker_process_context(self, port):
    args = Args(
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
      host='127.0.0.1',
      node_name=None,
      port=port,
      ssh_config='/home/machenbach/.fuchsia/sshconfig',
      fuchsia_out_dir=None,
      os_check='ignore',
      system_image_dir=None,
    )
    with device_target.DeviceTarget.CreateFromArgs(args) as target:
      target.Start()
      target.StartSystemLog('out/fuchsia/gen/test/unittests/v8_unittests/v8_unittests.far')
      with run_test_package.KernelLogger(target) as kernel_logger:
        yield FuchsiaCommandContext(target, kernel_logger)
