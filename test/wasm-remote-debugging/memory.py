# Copyright 2019 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

# Flags: -expose-wasm --wasm_gdb_remote --wasm-pause-waiting-for-debugger --wasm-interpret-all test/wasm-remote-debugging/test_files/test_memory.js

import os
import re
import struct
import subprocess
import sys
import unittest

import gdb_rsp
import test_memory

# These are set up by Main().
COMMAND = None

def AssertEquals(x, y):
  if x != y:
    raise AssertionError('%r != %r' % (x, y))


class Tests(unittest.TestCase):
  # Test that reading from an unreadable address gives a sensible error.
  def CheckReadMemoryAtInvalidAddr(self, connection):
    mem_addr = 0xffffffff
    result = connection.RspRequest('m%x,%x' % (mem_addr, 1))
    self.assertEquals(result, 'E02')

  def test_reading_and_writing_memory(self):
    with gdb_rsp.LaunchDebugStub(COMMAND) as connection:
      module_load_addr = gdb_rsp.GetLoadedModuleAddress(connection)
      module_id = module_load_addr >> 32

      self.CheckReadMemoryAtInvalidAddr(connection)

      # Check reading code memory space.
      #modules = GetLoadedModules(self, connection)
      expected_data = '\0asm'
      result = gdb_rsp.ReadCodeMemory(connection, module_load_addr, len(expected_data))
      AssertEquals(result, expected_data)

      # Check reading instance memory at a valid range.
      reply = connection.RspRequest('qWasmMem:%d;0;%x;%x' % (module_id, 32, 4))
      value = struct.unpack('I', gdb_rsp.DecodeHex(reply))[0]
      self.assertEquals(int(value), 0)

      # Check reading instance memory at an invalid range.
      reply = connection.RspRequest('qWasmMem:%d;0;%x;%x' % (module_id, 0xf0000000, 4))
      AssertEquals(reply, 'E03')

  def test_wasm_global(self):
    with gdb_rsp.LaunchDebugStub(COMMAND) as connection:
      module_load_addr = gdb_rsp.GetLoadedModuleAddress(connection)
      module_id = module_load_addr >> 32

      # Check reading valid global.
      reply = connection.RspRequest('qWasmGlobal:%d;0;0' % module_id)
      value = struct.unpack('Q', gdb_rsp.DecodeHex(reply))[0]
      AssertEquals(0, value)

      # Check reading invalid global.
      reply = connection.RspRequest('qWasmGlobal:%d;0;9' % module_id)
      AssertEquals("E03", reply)

  def test_wasm_call_stack(self):
    with gdb_rsp.LaunchDebugStub(COMMAND) as connection:
      module_load_addr = gdb_rsp.GetLoadedModuleAddress(connection)
      breakpoint_addr = module_load_addr + test_memory.FUNC0_START_ADDR
      reply = connection.RspRequest('Z0,%x,1' % breakpoint_addr)
      AssertEquals("OK", reply)
      reply = connection.RspRequest('c')
      gdb_rsp.AssertReplySignal(reply, gdb_rsp.NACL_SIGTRAP)

      reply = connection.RspRequest('qWasmCallStack')
      stack = gdb_rsp.DecodeUInt64Array(reply)
      assert(len(stack) > 2) # At least two Wasm frames, plus one or more JS frames.
      AssertEquals(stack[0], module_load_addr + test_memory.FUNC0_START_ADDR)
      AssertEquals(stack[1], module_load_addr + test_memory.FUNC1_CALL_ADDR)


def Main():
  index = sys.argv.index('--')
  args = sys.argv[index + 1:]
  # The remaining arguments go to unittest.main().
  global COMMAND
  COMMAND = args
  unittest.main(argv=sys.argv[:index])

if __name__ == '__main__':
  Main()
