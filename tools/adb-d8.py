# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

# Runs an android build of d8 over adb, with any given arguments. Files
# requested by d8 are transferred on-demand from the caller, by reverse port
# forwarding a simple TCP file server from the computer to the android device.
#
# Usage:
#    adb-d8.py <build_dir> [<d8_args>...]
#
#    <build_dir>    The directory containing the android build of d8.
#    <d8_args>...   The arguments passed through to d8, including the script
#                   to execute.

from __future__ import print_function

import os
import sys
import struct
import threading
import subprocess
import SocketServer # TODO(leszeks): python 3 compatibility

def CreateFileHandlerClass(root_path):
  class FileHandler(SocketServer.BaseRequestHandler):
    def handle(self):
      data = self.request.recv(1024);
      while data[-1] != "\0":
        data += self.request.recv(1024);

      filename = data[0:-1]

      try:
        filename = os.path.abspath(filename)

        if not filename.startswith(root_path):
          raise Exception("{} not in root {}".format(filename, root_path))
        if not os.path.isfile(filename):
          raise Exception("{} is not a file".format(filename))

        with open(filename) as f:
          contents = f.read();
          self.request.sendall(struct.pack(">I", len(contents)))
          self.request.sendall(contents)

      except Exception as e:
        print("Request failed ({})".format(e), file=sys.stderr)
        self.request.sendall(struct.pack(">I", -1))

  return FileHandler


def TransferD8ToDevice(adb, build_dir, device_d8_dir):
  files_to_copy = ["d8", "natives_blob.bin", "snapshot_blob.bin"]

  # Pipe the output of md5sum from the local computer to the device, checking
  # the md5 hashes on the device.
  local_md5_sum_proc = subprocess.Popen(
    ["md5sum"] + files_to_copy,
    cwd=build_dir,
    stdout=subprocess.PIPE
  )
  device_md5_check_proc = subprocess.Popen(
    [
      adb, "shell",
      "mkdir -p '{0}' ; cd '{0}' ; md5sum -c -".format(device_d8_dir)
    ],
    stdin=local_md5_sum_proc.stdout,
    stdout=subprocess.PIPE,
    stderr=subprocess.PIPE
  )

  # Push any files which failed the md5 check.
  (stdoutdata, stderrdata) = device_md5_check_proc.communicate()
  for line in stdoutdata.split('\n'):
    if line.endswith(": FAILED"):
      filename = line[:-len(": FAILED")]
      print("Updating {}...".format(filename), file=sys.stderr)
      subprocess.check_call([
        adb, "push",
        os.path.join(build_dir, filename),
        device_d8_dir
      ], stdout=sys.stderr)


def AdbForwardDeviceToLocal(adb, device_port, server_port):
  print(
    "Forwarding device:{} to localhost:{}...".format(device_port, server_port),
    file=sys.stderr
  )
  subprocess.check_call([
    adb, "reverse",
    "tcp:{}".format(device_port),
    "tcp:{}".format(server_port)
  ])


def AdbRunD8(adb, device_d8_dir, device_port, d8_args):
  # Single-quote the arguments to d8, and concatenate them into a string.
  d8_arg_str = " ".join("'{}'".format(a) for a in d8_args)
  d8_arg_str = "--read-from-tcp-port='{}' ".format(device_port) + d8_arg_str

  # Don't use os.path.join for d8 because we care about the device's os, not
  # the host os.
  d8_str = "{}/d8 {}".format(device_d8_dir, d8_arg_str)

  # Run adb shell with -t to have a tty if we run d8 without a script.
  subprocess.check_call([adb, "shell", "-t", d8_str])


def Main():
  if len(sys.argv) < 2:
    print("Usage: %s <build_dir> [<d8 args>...]" % sys.argv[0],
      file=sys.stderr)
    return 1

  script_dir = os.path.dirname(sys.argv[0])
  # Use the platform-tools version of adb so that we know it has the reverse
  # command.
  adb = os.path.join(
    script_dir,
    "../third_party/android_tools/sdk/platform-tools/adb"
  )

  # Transfer d8 (and dependencies) to the device.
  build_dir = os.path.abspath(sys.argv[1])
  device_d8_dir = '/data/local/tmp/v8'

  TransferD8ToDevice(adb, build_dir, device_d8_dir)

  # Start a file server for the files d8 might need.
  script_root_dir = os.path.abspath(os.curdir)
  server = SocketServer.TCPServer(
    ("localhost", 0), # 0 means an arbitrary unused port.
    CreateFileHandlerClass(script_root_dir)
  )

  try:
    # Start the file server in its own thread.
    server_thread = threading.Thread(target=server.serve_forever)
    server_thread.daemon = True
    server_thread.start()

    # Port-forward the given device port to the file server.
    # TODO(leszeks): Pick an unused device port.
    # TODO(leszeks): Remove the port forwarding on exit.
    server_ip, server_port = server.server_address
    device_port = 4444
    AdbForwardDeviceToLocal(adb, device_port, server_port)

    # Run d8 over adb with the remaining arguments, using the given device
    # port to forward file reads.
    AdbRunD8(adb, device_d8_dir, device_port, sys.argv[2:])

  finally:
    server.shutdown()
    server.server_close()

if __name__ == '__main__':
  sys.exit(Main())
