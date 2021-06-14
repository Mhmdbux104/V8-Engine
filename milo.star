# Copyright 2020 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

load("//lib/lib.star", "branch_console_view", "branch_descriptors", "console_view", "master_console_view")

def branch_consoles(ci = False):
    for branch in branch_descriptors:
        if branch.name == "ci":
            if ci:
                branch.create_consoles()
        elif not ci:
            branch.create_consoles()

def list_view(name, title):
    luci.list_view(
        name = name,
        title = title,
        favicon = "https://storage.googleapis.com/chrome-infra-public/logo/v8.ico",
    )

luci.milo(
    logo = "https://storage.googleapis.com/chrome-infra-public/logo/v8.svg",
)

branch_consoles(True)

master_console_view("experiments")
master_console_view("integration")
master_console_view("clusterfuzz", display_name = "ClusterFuzz")
master_console_view("chromium", repo = "https://chromium.googlesource.com/chromium/src")

console_view(
    name = "official",
    title = "Official",
    repo = "https://chromium.googlesource.com/v8/v8",
    refs = ["refs/branch-heads/\\d+\\.\\d+", "refs/heads/\\d+\\.\\d+\\.\\d+"],
    exclude_ref = "refs/heads/master",
)

branch_consoles()

list_view("infra", "Infra")
list_view("tryserver", "Tryserver")

luci.console_view_entry(builder = "ci/Auto-tag", category = "Tag", console_view = "br.stable")
luci.console_view_entry(builder = "ci/Auto-tag", category = "Tag", console_view = "br.beta")
