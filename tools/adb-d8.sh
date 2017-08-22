# Copyright 2017 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

set -euo pipefail

if [ "${#@}" -lt 1 ] ; then
  echo >&2 "Usage: adb-d8.sh BUILDDIR [D8 ARGS]"
  exit 1
fi

SCRIPT_DIR=$(dirname "$0")
ADB="${SCRIPT_DIR}/../third_party/android_tools/sdk/platform-tools/adb"

if [ ! -x "$ADB" ] ; then
  echo "Error: adb not found in '$ADB'"
  exit 1
fi

LOCAL_PORT=4444
DEVICE_PORT=4444
BUILDDIR="$1"
shift 1

# Copy d8 onto the device, if the device d8's md5 hash does not match the one
# in the build directory.
LOCAL_D8_DIR="${BUILDDIR}"
DEVICE_D8_DIR="/data/local/tmp/v8"

LOCAL_MD5_SUM="$(
    md5sum "$LOCAL_D8_DIR/"{d8,natives_blob.bin,snapshot_blob.bin} \
    | cut -d' ' -f1
)"
DEVICE_MD5_SUM="$("$ADB" shell "
    mkdir -p '$DEVICE_D8_DIR'
    md5sum '$DEVICE_D8_DIR/'{d8,natives_blob.bin,snapshot_blob.bin} \
    | cut -d' ' -f1
")"

if [ "$LOCAL_MD5_SUM" != "$DEVICE_MD5_SUM" ] ; then
    echo >&2 "Copying d8 to device..."
    for f in {d8,natives_blob.bin,snapshot_blob.bin} ; do
        "$ADB" push "$LOCAL_D8_DIR/$f" "$DEVICE_D8_DIR" >&2
    done
fi

# Set up reverse port forwarding from the device to the computer.
"$ADB" reverse "tcp:$DEVICE_PORT" "tcp:$LOCAL_PORT"

# Start a file server which serves files from a given directory on request.
# There is some basic security which disallows serving files from outside the
# current directory.
python -c '
import os
import sys
import struct
import SocketServer

root_path = os.path.abspath(os.curdir)

class SimpleFileHandler(SocketServer.BaseRequestHandler):
    def handle(self):
        data = self.request.recv(1024);
        while data[-1] != "\0":
            data += self.request.recv(1024);

        filename = data[0:-1]

        #print("Request for {}".format(filename))

        try:
            filename = os.path.abspath(filename)

            if not filename.startswith(root_path):
                raise Exception("{} not in root {}".format(filename, root_path))
            if not os.path.isfile(filename):
                raise Exception("{} is not a file".format(filename))

            print("Sending {}".format(filename))
            with open(filename) as f:
                contents = f.read();
                self.request.sendall(struct.pack(">I", len(contents)))
                self.request.sendall(contents)

        except Exception as e:
            print("Request failed ({})".format(e))
            self.request.sendall(struct.pack(">I", 0))


server = SocketServer.TCPServer(
    ("localhost", int(sys.argv[1])),
    SimpleFileHandler,
    bind_and_activate=False
)

try:
    server.allow_reuse_address = True
    print("Binding...")
    server.server_bind()
    print("Activating...")
    server.server_activate()
    print("Started server.")
    server.serve_forever()
finally:
    server.server_close()
    server.shutdown()

' "$LOCAL_PORT" &
PYTHON_PID="$?"
trap "echo >&2 'Killing python file server' ; kill $PYTHON_PID" EXIT

# Do some bash hackery to pass the arguments to this script through adb to d8
# as quoted arguments.
"$ADB" shell "'$DEVICE_D8_DIR/d8' \
    --read-from-tcp-port='$DEVICE_PORT' \
    $(for x in "$@" ; do printf "'$x' " ; done)"