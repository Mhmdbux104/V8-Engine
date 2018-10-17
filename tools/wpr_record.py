#!/usr/bin/env python
# Copyright 2018 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import sys
import os
import json
import argparse
import subprocess
import tempfile
import datetime
import platform


DATA_DIR = 'tools/perf/page_sets/data/'

COLOR_ANSI_CODE_MAP = {
  'black': 90,
  'red': 91,
  'green': 92,
  'yellow': 93,
  'blue': 94,
  'magenta': 95,
  'cyan': 96,
  'white': 97,
}


class Recorder(object):
  def __init__(self, name, deviceId=None, repeat=1, binary=None):
    self.name = name
    self.deviceId = deviceId
    self.repeat = repeat
    self.root = os.path.relpath(
      subprocess.check_output(['git', 'rev-parse', '--show-toplevel']).rstrip())
    self.binary = binary or 'chrome'

  def _colored(self, message, color):
    # This only works on Linux and OS X. Windows users must install ANSICON or
    # use VT100 emulation on Windows 10.
    return '\033[%dm%s\033[0m' % (COLOR_ANSI_CODE_MAP.get(color), message)

  def _comment(self, string):
    print self._colored(string, 'yellow')

  def _ask(self, question, answers={'yes': True, 'no': False}, default='yes'):
    inputs = {}
    common_prefixes = []
    for ans, retval in answers.iteritems():
      for i in range(0, len(ans)):
        inp = ans[:i+1]
        if inp in inputs:
          common_prefixes.append(inp)
          del inputs[inp]
        if inp not in common_prefixes:
          inputs[inp] = retval

    if default is None:
      prompt = ' [%s] ' % '/'.join(answers)
    elif default in answers:
      ans_with_def = [a if a != default else a.upper() for a in answers]
      prompt = ' [%s] ' % '/'.join(ans_with_def)
    else:
      raise ValueError('invalid default answer: "%s"' % default)

    while True:
      print self._colored(question + prompt, 'cyan'),
      choice = raw_input().lower()
      if default is not None and choice == '':
        return inputs[default]
      elif choice in inputs:
        return inputs[choice]
      else:
        print self._colored('Please respond with "%s" or "%s".' % (
              '", "'.join(answers.keys()[:-1]), answers.keys()[-1]), 'red')

  def _error(self, string):
    print self._colored(string, 'red')
    exit(1)

  def _step(self, cmd):
    print self._colored('=' * 80, 'green')
    print self._colored(cmd + ': ' + self.name, 'green')
    print self._colored('=' * 80, 'green')

  def _prepareEnv(self):
    env = os.environ.copy()
    env['LC_ALL'] = 'en_US.UTF-8'
    return env

  def _command(self, args, ok_fail=False, label=None):
    nameRegex = '^%s$' % self.name
    args = map(
        lambda arg:
            arg.format(src=self.root, name=nameRegex, deviceId=self.deviceId),
        args)
    print self._colored(' '.join(args), 'blue')
    if label is None:
      try:
        return subprocess.check_call(args, shell=False, env=self._prepareEnv())
      except subprocess.CalledProcessError as e:
        if not ok_fail:
          raise
        else:
          return e.returncode
    # Log stdout to a temporary file
    label = datetime.datetime.now().strftime('_%Y-%m-%d_%H_%M_%S') + '_' + label
    with tempfile.NamedTemporaryFile(suffix=label, delete=False) as f:
      try:
        self._comment('LOGGING STDOUT & STDERR to %s' % f.name)
        subprocess.check_call(
            args, stdout=f, stderr=subprocess.STDOUT, shell=False,
            env=self._prepareEnv())
        return f.name
      except subprocess.CalledProcessError:
        if not ok_fail:
          print self._colored('=' * 80, 'red')
          print self._colored('ERROR IN SHELL COMMAND', 'red')
          print self._colored('=' * 80, 'red')
          subprocess.call(['cat', f.name])
          print self._colored('=' * 80, 'red')
          raise

  def _shell(self, cmd):
    return subprocess.check_output(
        cmd, shell=True, env=self._prepareEnv()).rstrip()

  def _is_desktop(self):
    return self.deviceId is None

  def _existing_wpr(self):
    config_file = os.path.join(
        self.root, DATA_DIR,
        'system_health_%s.json' % 'desktop' if self._is_desktop() else 'mobile')
    with open(config_file) as f:
      config = json.load(f)
    archives = config['archives']
    archive = archives.get(self.name, None)
    if archive is None: return None
    archive = archive['DEFAULT']
    return os.path.join(self.root, DATA_DIR, archive)

  def _delete_existing_wpr(self):
    archive = self._existing_wpr()
    if archive is None: return
    self._comment('Deleting WPR: %s' % archive)
    if os.path.exists(archive):
      os.remove(archive)
    archive_sha1 = archive + '.sha1'
    if os.path.exists(archive_sha1):
      os.remove(archive_sha1)

  def _run_system_health_memory_benchmark(self, label, live=False):
    args = ['{src}/tools/perf/run_benchmark', 'run']
    if self._is_desktop():
      args.extend([
        'system_health.memory_desktop',
        '--browser-executable={src}/out/Release/%s' % self.binary])
    else:
      args.extend([
          'system_health.memory_mobile', '--device={deviceId}',
          '--browser-executable={src}/out/arm.Release/apks/ChromePublic.apk'])
    args.extend([
      '--browser=exact', '--output-format=html', '--show-stdout',
      '--reset-results', '--story-filter={name}',
      '--browser-logging-verbosity=verbose',
      '--pageset-repeat=%s' % self.repeat])
    if live:
      args.append('--use-live-sites')
    outFile = self._command(args, label=label)
    resultsFile = outFile + '.results.html'
    self._command([
      'cp', os.path.join(self.root, 'tools/perf/results.html'), resultsFile])
    # Extract the log file.
    try:
      line = self._shell('grep "Chrome log file will be saved in" "%s"' % outFile)
      logFile = line.split()[-1]
      self._command(['cp', logFile, outFile + '.chrome.log'])
    except subprocess.CalledProcessError as e:
      self._comment('Could not find log file: %s' % e)
    return outFile

  def _print_results_html_info(self, outFile):
    resultsFile = outFile + '.results.html'
    histogramJSON = outFile + '.hist.json'
    histogramCSV = outFile + '.hist.csv'

    self._command([
        os.path.join(self.root, 'third_party/catapult/tracing/bin/results2json'),
        resultsFile, histogramJSON ])
    self._command([
        os.path.join(self.root, 'third_party/catapult/tracing/bin/histograms2csv'),
        histogramJSON, histogramCSV])

    print ('Metrics results: file://%s' % resultsFile)
    names = set([
        'console:error:network',
        'console:error:js',
        'console:error:all',
        'console:error:security'])
    with open(histogramCSV) as f:
      for line in f.readlines():
        line = line.split(',')
        if line[0] in names:
          print ('    [%s]:' % line[0]).ljust(30) + line[2]

  def _print_run_info(self, outFile, resultsDetails=True):
    try:
      if resultsDetails:
        self._print_results_html_info(outFile)
    except Exception as e:
      self._comment('Could not print results.html tests: %s' % e)

    def statsFor(name):
      cmd = 'grep "DevTools console .%s." "%s"' % (name, outFile)
      count = self._shell(cmd + '| wc -l')
      print (('    [%s]:' % name).ljust(20) + count + '  ').ljust(30) + cmd

    print 'Stdout/Stderr Log: %s' % outFile
    print 'Chrome Log: %s.chrome.log' % outFile
    print '    Total output:   %s' % self._shell('wc -l "%s"' % outFile)
    print ('    Total Console:  %s' %
           self._shell('grep "DevTools console" "%s" | wc -l' % outFile))
    statsFor('security')
    statsFor('network')

    cmd = 'grep "Uncaught .*Error" "%s.chrome.log"' % outFile
    count = self._shell(cmd + '| wc -l')
    print ('    [javascript]:'.ljust(20) + count + '  ').ljust(30) + cmd

  def liveRun(self):
    self._step('LIVE RUN')
    outFile = self._run_system_health_memory_benchmark(label='live', live=True)
    self._print_run_info(outFile)
    return outFile

  def recordWPR(self):
    self._step('RECORD WPR')
    self._delete_existing_wpr()
    if self._is_desktop():
      outFile = self._command([
        '{src}/tools/perf/record_wpr',
        '--browser-executable={src}/out/Release/%s' % self.binary,
        '--story-filter={name}', 'desktop_system_health_story_set'
      ], label='record')
    else:
      outFile = self._command([
        '{src}/tools/perf/record_wpr',
        '--device={deviceId}',
        '--browser-executable={src}/out/arm.Release/apks/ChromePublic.apk',
        '--story-filter={name}', 'mobile_system_health_story_set'
      ], label='record')
    self._print_run_info(outFile, resultsDetails=False)

  def replayWPR(self):
    self._step('REPLAY WPR')
    outFile = self._run_system_health_memory_benchmark(
        label='replay', live=False)
    self._print_run_info(outFile)
    return outFile

  def uploadWPR(self):
    self._step('UPLOAD WPR')
    archive = self._existing_wpr()
    if archive is None:
      self._error('NO WPR FOUND, use the "record" subcommand')
    archive = os.path.relpath(archive)
    self._command(['upload_to_google_storage.py',
                  '--bucket=chrome-partner-telemetry', archive])
    archive_sha1 = archive + '.sha1'
    if not os.path.exists(archive_sha1):
      self._error('Could not find upload artifact: %s' % archive_sha1)
    self._command(['git', 'add', archive_sha1])

  def autoRun(self):
    # TODO(sergiyb): Detect if benchmark is not implemented and try to add it
    # automatically by copying the same benchmark without :<current-year> suffix
    # and changing name of the test, name of the benchmark and the year tag.

    # Live run.
    liveOutFile = self.liveRun()
    if not self._ask('Did the live run work as intended?'):
      self._comment(
          'Please update the story class to resolve the observed issues and '
          'then run this script again.')
      return

    # Record WPR.
    while True:
      self.recordWPR()
      self._comment(
          'Check the above output for any errors. If you need to login to the '
          'website manually, please add "SKIP_LOGIN = False" into the class and '
          'try recording again. This will add a 10 second delay between user '
          'interactions like page navigation and at the end of the story.')
      # TODO(sergiyb): Ask the user if the script should try to add the
      # SKIP_LOGIN = False option automatically and then do so.
      if not self._ask('Would you like to try recording again?', default='no'):
        break

    # Replay WPR.
    replayOutFile = self.replayWPR()
    self._comment(
        'Check that the console:error:all metrics above have low values and '
        'are similar to the live run above. If this is not the case, please '
        'update the class and run this script again.')
    if self._ask('Should I display the diff between live/replay console logs?'):
      print self._colored('=' * 80, 'white')
      print self._colored('CONSOLE LOG DIFF', 'white')
      print self._colored('=' * 80, 'white')
      self._command([
        'diff', '--color', liveOutFile, replayOutFile], ok_fail=True)
      print self._colored('=' * 80, 'white')

    if not self._ask('Would you like to upload the new story for review?'):
      return

    # Upload WPR and create a WIP CL for the new story.
    self.uploadWPR()
    self._command([
      'git', 'commit', '-a', '-m',
      'Add %s system health story\n\nBug: 878390' % self.name])
    self._command(['git', 'cl', 'upload', '-r', 'perezju@chromium.org'])

    # TODO(sergiyb): Create a PinPoint job, start it, post link to the job as a
    # message on the CL and send CL for review. Pinpoint API to do that:
    # https://chromium.googlesource.com/catapult.git/+/master/dashboard/dashboard/pinpoint/handlers/new.py
    # Notes:
    #  - POST request to https://pinpoint-dot-chromeperf.appspot.com/api/new
    #  - must authenticate via OAuth before doing the request
    #  - body is an encoded HTML form:
    #    DESKTOP:
    #      start_git_hash: HEAD
    #      end_git_hash: HEAD
    #      target: performance_test_suite
    #      patch: https://chromium-review.googlesource.com/c/v8/v8/+/1282964
    #      bug_id:
    #      configuration: linux-perf
    #      benchmark: system_health.common_desktop
    #      story: $STORY
    #      extra_test_args: --pageset-repeat=20 (maybe skip this due to timeout)
    #    Encoded this looks similar to this:
    #      start_git_hash=HEAD&end_git_hash=HEAD&target=performance_test_suite&bug_id=&patch=https%3A%2F%2Fchromium-review.googlesource.com%2Fc%2Fv8%2Fv8%2F%2B%2F1282964&configuration=linux-perf&benchmark=system_health.common_desktop&story=foo.bar&extra_test_args=--pageset-repeat%3D20
    #    MOBILE:
    #      start_git_hash: HEAD
    #      end_git_hash: HEAD
    #      target: performance_test_suite
    #      patch: https://chromium-review.googlesource.com/c/v8/v8/+/1282964
    #      bug_id:
    #      configuration: Android Nexus5 Perf
    #      benchmark: system_health.common_desktop
    #      story: $STORY
    #      extra_test_args: --pageset-repeat=20 (maybe skip this due to timeout)


if __name__ == '__main__':
  parser = argparse.ArgumentParser()
  parser.add_argument(
      '--story', dest='story', required=True,
      help='Benchmark story to be recorded, replayed or uploaded')

  parser.add_argument('--device-id', default=None, dest='deviceId')
  parser.add_argument('--pageset-repeat', type=int, default=1, dest='repeat')

  parser.add_argument('--binary', help='path to the Chromium/Chrome binary')
  parser.add_argument(
      'command', choices=['live', 'record', 'replay', 'upload', 'auto'],
      help='mode in which to run this script')

  args = parser.parse_args()
  recorder = Recorder(args.story, args.deviceId, args.repeat, args.binary)

  if args.command =='live':
    recorder.liveRun()
  elif args.command == 'record':
    recorder.recordWPR()
  elif args.command == 'replay':
    recorder.replayWPR()
  elif args.command == 'upload':
    recorder.uploadWPR()
  elif args.command == 'auto':
    recorder.autoRun()
