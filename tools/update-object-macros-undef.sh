#!/bin/bash
#
# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

# Exit immediately if a command exits with a non-zero status.
set -e

# Treat unset variables as an error when substituting.
set -u

# return value of a pipeline is the status of the last command to exit with a
# non-zero status, or zero if no command exited with a non-zero status
set -o pipefail

[[ -f src/objects/object-macros-undef.h ]] || (echo Execute this script in the v8 checkout directory.; exit 1)

THIS_SCRIPT=$(basename $0)

(
  cat <<EOF
// Copyright 2016 the V8 project authors. All rights reserved.
// Use of this source code is governed by a BSD-style license that can be
// found in the LICENSE file.

// Generate this file using the $THIS_SCRIPT script.

// PRESUBMIT_INTENTIONALLY_MISSING_INCLUDE_GUARD

EOF

  perl -ne 'print "#undef $1\n" if /^#define (\w+)/ && !$seen{$1}++' src/objects/object-macros.h
) >src/objects/object-macros-undef.h

git diff --stat src/objects/object-macros-undef.h
