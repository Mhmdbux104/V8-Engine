#!/usr/bin/env bash
# Copyright 2022 The Chromium Authors
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

PERF_DATA_DIR="profiling"
PERF_DATA_PREFIX="chrome_renderer"
PERF_CLOCKID="mono"
PERF_CALL_GRAPH="fp"
PERF_FREQ=""
PERF_COUNT=""
PERF_RAW_ARGS=""
RENDERER_ID="0"
for i in "$@"; do
  case $i in
    -h|--help)
      echo "Usage: path/to/chrome --renderer-cmd-prefix='$0 [OPTION]' [CHROME OPTIONS]"
      echo "This script is mostly used in conjuction with linux_perf.py to run linux-perf"
      echo "for each renderer process."
      echo "It generates perf.data files that can be read by pprof or linux-perf."
      echo ""
      echo 'File naming: ${OUT_DIR}/${PREFIX}_${PARENT_PID}_${RENDERER_ID}.perf.data'
      echo ""
      echo "Options:"
      echo "  --perf-data-dir=OUT_DIR    Change the location where perf.data is written."
      echo "                             Default: '$PERF_DATA_DIR'"
      echo "  --perf-data-prefix=PREFIX  Set a custom prefix for all generated perf.data files."
      echo "                             Default: '$PERF_DATA_PREFIX'"
      echo ""
      echo "Pass-though Options:"
      echo "  --perf-count=SAMPLE_DELTA    Forwards options to 'perf record --count'"
      echo "                               Default: not used"
      echo "  --perf-freq=FREQUENCY        Forwards options to 'perf record --freq'"
      echo "                               Default: 10000"
      echo "  --perf-clockid=CLOCK_TYPE    Forwards options to 'perf record --clockid'"
      echo "                               Default: mono"
      echo "  --perf-call-graph=MODE       Forwards options to 'perf record --call-graph'"
      echo "                               Default: fp"
      echo "  --perf-args=ARGS             Forwards arbitrary options to 'perf record \$ARGS'"
      echo "                               Default: not used"
      exit
      ;;
    --perf-data-dir=*)
      PERF_DATA_DIR="${i#*=}"
      shift
    ;;
    --perf-data-prefix=*)
      PERF_DATA_PREFIX="${i#*=}"
      shift
    ;;
    --perf-freq=*)
      PERF_FREQ="${i#*=}"
      shift
    ;;
    --perf-count=*)
      PERF_COUNT="${i#*=}"
      shift
    ;;
    --perf-call-graph*)
      PERF_CALL_GRAPH="${i#*=}"
      shift
    ;;
    --perf-clockid*)
      PERF_CLOCKID="${i#*=}"
      shift
    ;;
    --perf-args*)
      PERF_RAW_ARGS="${i#*=}"
      shift
    ;;
    --renderer-client-id=*)
      # Don't shift this option since it is passed in (and used by) chrome.
      RENDERER_ID="${i#*=}"
    ;;
    *)
      ;;
  esac
done

SAMPLE_TRIGGER=""
if [ -n "${PERF_COUNT}" ]; then
  SAMPLE_TRIGGER+="--count=${PERF_COUNT}"
elif [ -n "${PERF_FREQ}" ]; then
  SAMPLE_TRIGGER+=" --freq=${PERF_FREQ}"
else
  SAMPLE_TRIGGER+=" --freq=10000"
fi


echo $ERF_RAW_ARGS
echo $SAMPLE_TRIGGER
echo "perf record --call-graph=${PERF_CALL_GRAPH} --clockid=${PERF_CLOCKID} ${SAMPLE_TRIGGER} ${PERF_RAW_ARGS}"

# Make sure `perf record` doesn't create `.debug/` in the home directory.
export JITDUMPDIR="$PERF_DATA_DIR";
PERF_OUTPUT="$PERF_DATA_DIR/${PERF_DATA_PREFIX}_${PPID}_${RENDERER_ID}.perf.data";
perf record --call-graph=${PERF_CALL_GRAPH} --clockid=${PERF_CLOCKID} ${SAMPLE_TRIGGER} ${PERF_RAW_ARGS} --output="${PERF_OUTPUT}" -- $@
