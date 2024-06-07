#!/usr/bin/env python3

# Copyright 2024 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

import argparse
import re
from pathlib import Path
import urllib.request

todo_regex = re.compile(r"TODO\((v8:)?([0-9]+)\)")
new_url_regex = re.compile(
    r"const url \= \"http:\/\/issues\.chromium\.org\/([0-9]+)\"")
bug_tracker_url = "https://bugs.chromium.org/p/v8/issues/detail?id="


def get_cpp_files(dir):
  path = Path(dir)
  files = [path for path in path.rglob("*.h")]
  files.extend(path for path in path.rglob("*.cc"))
  return files


def collect_bug_ids(files):
  bug_ids = set()
  files_with_todos = set()
  for file in files:
    for line in open(file):
      matches = todo_regex.findall(line)
      for match in matches:
        bug_ids.add(int(match[1]))
        files_with_todos.add(file)
  return bug_ids, files_with_todos


def get_bug_id_map(bug_ids):
  """Returns a map for all v8 bug ids that are outdated to their new bug id."""
  mapping = {}
  for bug_id in bug_ids:
    url = f"{bug_tracker_url}{bug_id}"
    print(f"Requesting {url}")
    response = urllib.request.urlopen(url)
    # Note that the issue tracker does not return 301 permanently moved, but
    # instead returns a page that performs a redirect via JavaScript.
    if response.status != 200:
      print(
          f"Bug tracker returned status {response.status} for {url}, skipping")
    encoding = response.headers.get_content_charset()
    content = response.read().decode(encoding)
    matches = new_url_regex.findall(content)
    assert matches, f"Pattern not found in:\n{content}"
    assert len(matches) == 1, \
        f"Unexpected amount of matches in response: {matches}"
    new_id = int(matches[0])
    if new_id != bug_id:
      mapping[bug_id] = new_id
      print(f"Mapping to https://issues.chromium.org/issues/{matches[0]}")
    else:
      print(f"Already a chromium bug id")
  return mapping


def replace_todos(mapping: dict, files):
  replacements = [(re.compile(f"TODO\\((v8:)?{old_id}\\)"), f"TODO({new_id})")
                  for old_id, new_id in mapping.items()]

  for filename in files:
    print(f"Updating TODOs in {filename}...")
    content = open(filename, encoding="utf-8").read()
    new_content = content
    for regex, replacement in replacements:
      new_content = regex.subn(replacement, new_content)[0]
    if new_content == content:
      print("No changes.")
      continue
    file = open(filename, "w", encoding="utf-8")
    file.write(new_content)


def main():
  parser = argparse.ArgumentParser(
      description="Rewrite issue numbers in TODOs for migrated v8 issues")
  parser.add_argument(
      "-d",
      "--dir",
      action="store",
      dest="dir",
      help="Path to source directory to rewrite",
      required=True)
  args = parser.parse_args()
  print(args)
  files = get_cpp_files(args.dir)
  print(f"{len(files)} files found")
  bug_ids, files_with_todos = collect_bug_ids(files)
  print(f"{len(bug_ids)} unique bug ids found in {len(files_with_todos)} files")
  mapping = get_bug_id_map(bug_ids)
  replace_todos(mapping, files_with_todos)


if __name__ == "__main__":
  main()
