# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.
"""
Contains Fuchsia context classes
"""

from contextlib import contextmanager
import collections
import os
import time

from .run_test_package import (CreateFromArgs, InstallTestPackage,
    RunTest, RunTestPackageArgs)
from ..command import BaseCommand
from ..context import DefaultOSContext
from ..pool import SingleThreadedExecutionPool
from ...objects import output

class FStream():

  def __init__(self):
    self.buffer = []

  def print(self, text):
    self.buffer.append(text)


class FuchsiaCommand(BaseCommand):

  def __init__(self,
               target,
               package_paths,
               kernel_logger,
               shell,
               args=None,
               cmd_prefix=None,
               timeout=60,
               env=None,
               verbose=False,
               resources_func=None,
               handle_sigterm=False):
    super(FuchsiaCommand, self).__init__(
        shell,
        args=args,
        cmd_prefix=cmd_prefix,
        timeout=timeout,
        env=env,
        verbose=verbose,
        resources_func=None,
        handle_sigterm=handle_sigterm)
    self.target = target
    self.package_paths = package_paths
    self.package_args = RunTestPackageArgs()
    self.kernel_logger = kernel_logger

  def execute(self):
    start_time = time.time()
    st = FStream()

    # TODO: Use correct shell from test definition.
    return_code = RunTest(
        self.target,
        None,
        self.package_paths,
        'v8_unittests',
        '2',
        self.args,
        self.package_args,
        print_stream=st)
    duration = time.time() - start_time
    return output.Output(
        return_code,
        False,  # TODO: Figure out timeouts.
        '\n'.join(st.buffer),
        '',  # No stderr available.
        -1,  # No pid available.
        duration,
    )


Args = collections.namedtuple('Args', [
    'out_dir', 'target_cpu', 'require_kvm', 'enable_graphics', 'hardware_gpu',
    'with_network', 'cpu_cores', 'ram_size_mb', 'logs_dir', 'custom_image',
    'fuchsia_out_dir'
])

class FuchsiaOSContext(DefaultOSContext):

  def __init__(self):
    super(FuchsiaOSContext, self).__init__(None, SingleThreadedExecutionPool())

  @contextmanager
  def handle_context(self, options):
    self.options = options
    with CreateFromArgs(self._f_args()) as target:
      target.Start()
      far_locations = self.options.fuchsia_fars()
      with InstallTestPackage(target, far_locations) as kernel_logger:
        self.init_command_factory(target, far_locations, kernel_logger)
        yield

  def terminate_process(self, process):
    print('Unable to fulfill process termination request')

  def list_processes(self):
    return [(-1, 'Listing processes not available on Fuchsia')]

  def init_command_factory(self, target, package_paths, kernel_logger):
    def factory(shell,
                args=None,
                cmd_prefix=None,
                timeout=60,
                env=None,
                verbose=False,
                resources_func=None,
                handle_sigterm=False):
      return FuchsiaCommand(target, package_paths,
                            kernel_logger, shell, args, cmd_prefix, timeout,
                            env, verbose, resources_func, handle_sigterm)
    self.command = factory

  def _f_args(self):
    return Args(
        out_dir=self.options.outdir,
        target_cpu='x64',
        require_kvm=True,
        enable_graphics=False,
        hardware_gpu=False,
        with_network=False,
        cpu_cores=4,
        ram_size_mb=8192,
        logs_dir=None,
        custom_image=None,
        fuchsia_out_dir=self.options.outdir,
    )
