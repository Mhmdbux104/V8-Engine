# Copyright 2019 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

# Flags: -expose-wasm --wasm_gdb_remote --wasm-pause-waiting-for-debugger --wasm-interpret-all test/wasm-remote-debugging/test_files/test_basic.js

import os
import re
import struct
import subprocess
import sys
import unittest
import xml.etree.ElementTree

import gdb_rsp
import test_basic

# These are set up by Main().
COMMAND = None

def AssertEquals(x, y):
  if x != y:
    raise AssertionError('%r != %r' % (x, y))


class Tests(unittest.TestCase):
  def test_single_step(self):
    with gdb_rsp.LaunchDebugStub(COMMAND) as connection:
      module_load_addr = gdb_rsp.GetLoadedModuleAddress(connection)
      bp_addr = module_load_addr + test_basic.BREAK_ADDRESS_1
      reply = connection.RspRequest('Z0,%x,1' % bp_addr)
      AssertEquals("OK", reply)
      reply = connection.RspRequest('c')
      gdb_rsp.AssertReplySignal(reply, gdb_rsp.NACL_SIGTRAP)

      # We expect test_single_step() to stop at the next instruction.
      reply = connection.RspRequest('s')
      gdb_rsp.AssertReplySignal(reply, gdb_rsp.NACL_SIGTRAP)
      tid = gdb_rsp.ParseThreadStopReply(reply)['thread_id']
      AssertEquals(tid, 1)
      regs = gdb_rsp.DecodeRegs(connection.RspRequest('g'))
      AssertEquals(regs['pc'], module_load_addr + test_basic.BREAK_ADDRESS_2)

      # Check that we can continue after single-stepping.
      reply = connection.RspRequest('c')
      gdb_rsp.AssertReplySignal(reply, gdb_rsp.NACL_SIGTRAP)


def Main():
  index = sys.argv.index('--')
  args = sys.argv[index + 1:]
  # The remaining arguments go to unittest.main().
  global COMMAND
  COMMAND = args
  unittest.main(argv=sys.argv[:index])

if __name__ == '__main__':
  Main()
