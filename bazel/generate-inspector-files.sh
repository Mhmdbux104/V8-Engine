# Copyright 2021 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

set -e
set -u

GENERATOR=$1
INPUT_PDL=$2
INPUT_DIR=$(dirname $(dirname "${INPUT_PDL}"))
INPUT_CONFIG=$3
OUTPUT_DIR=$4

sed -e 's@"path": "..\/..\/@"path": "'"${INPUT_DIR}"'\/@g' \
    -e 's@"output": "..\/..\/@"output": "@g' \
    -e 's@"output": "protocol"@"output": "src\/inspector\/protocol"@g' \
    "${INPUT_CONFIG}" \
    > modified_config.json

${GENERATOR} --jinja_dir . \
    --inspector_protocol_dir third_party/inspector_protocol \
    --config modified_config.json \
    --output_base "${OUTPUT_DIR}"

rm modified_config.json
