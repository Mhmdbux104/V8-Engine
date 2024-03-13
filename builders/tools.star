# Copyright 2021 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

load("//lib/lib.star", "RECLIENT", "defaults_ci", "v8_builder")
load(
    "//lib/service-accounts.star",
    "V8_CI_ACCOUNT",
    "V8_TEST262_EXPORT_ACCOUNT",
    "V8_TEST262_IMPORT_ACCOUNT",
)

v8_builder(
    defaults_ci,
    name = "Infra Expriments",
    bucket = "ci",
    dimensions = {"os": "Ubuntu-22.04", "cpu": "x86-64"},
    service_account = V8_CI_ACCOUNT,
    executable = "recipe:v8/spike",
    schedule = "* * * * * 1970",
    in_list = "tools",
)

v8_builder(
    defaults_ci,
    name = "Branch Monitor",
    bucket = "ci",
    dimensions = {"os": "Ubuntu-22.04", "cpu": "x86-64"},
    service_account = V8_CI_ACCOUNT,
    executable = "recipe:v8/branch_monitor",
    properties = {"max_gap_seconds": 43200},
    schedule = "49 * * * *",
    in_list = "tools",
    notifies = ["branch monitor", "infra"],
)

v8_builder(
    name = "Test262 exporter",
    bucket = "ci-hp",
    dimensions = {"os": "Ubuntu-22.04", "cpu": "x86-64"},
    service_account = V8_TEST262_EXPORT_ACCOUNT,
    executable = "recipe:v8/test262_export",
    schedule = "18 * * * *",
    in_list = "tools",
    execution_timeout = 3600,
    notifies = ["test262 impex", "infra"],
)

v8_builder(
    name = "Test262 PR approver",
    bucket = "ci-hp",
    dimensions = {"os": "Ubuntu-22.04", "cpu": "x86-64"},
    service_account = V8_TEST262_EXPORT_ACCOUNT,
    executable = "recipe:v8/test262_export",
    schedule = "17 * * * *",
    in_list = "tools",
    execution_timeout = 3600,
    notifies = ["test262 impex", "infra"],
    properties = {"approver": True},
)

v8_builder(
    name = "Test262 importer",
    bucket = "ci-hp",
    dimensions = {"os": "Ubuntu-22.04", "cpu": "x86-64"},
    service_account = V8_TEST262_IMPORT_ACCOUNT,
    executable = "recipe:v8/test262_import",
    schedule = "0 2 * * 0",
    in_list = "tools",
    execution_timeout = 3600,
    notifies = ["test262 impex", "infra"],
)

v8_builder(
    name = "Test262 import watcher",
    bucket = "ci-hp",
    dimensions = {"os": "Ubuntu-22.04", "cpu": "x86-64"},
    service_account = V8_TEST262_IMPORT_ACCOUNT,
    executable = "recipe:v8/test262_watch",
    schedule = "*/30 * * * *",
    in_list = "tools",
    execution_timeout = 3600,
    notifies = ["test262 impex", "infra"],
)

v8_builder(
    name = "V8 lkgr finder",
    bucket = "ci-hp",
    executable = "recipe:lkgr_finder",
    build_numbers = True,
    properties = {
        "config": {
            "allowed_gap": 150,
            "allowed_lag": 4,
            "project": "v8",
            "source_url": "https://chromium.googlesource.com/v8/v8",
            "status_url": "https://v8-status.appspot.com",
            "monkeypatch_rev_map": {
                "7b9ea585802485b842a8bbbc941e53543963dde2": (24865, "refs/heads/master"),
                "4c0decf17e75806f956a253e786af6606659231e": (24866, "refs/heads/master"),
                "29e361f9dc64ff542502780fcd58b5f38fa711a6": (24867, "refs/heads/master"),
                "602eb9bdb529cc12f95b1bff0b2d690aba732d06": (24868, "refs/heads/master"),
                "f546c6e449ab6147cda1c3cf060e47ec03f7bcd1": (24869, "refs/heads/master"),
                "c5a9917aeaa17cef6051cac057cb237dbbab1b7e": (24870, "refs/heads/master"),
                "20992764bf73f3bbf70beee0dfb7fe4eafb5d055": (24871, "refs/heads/master"),
                "4897f7d89cc506ade9b2f99ea97d88d0f5108da1": (24872, "refs/heads/master"),
                "ec878cfe59572fdaf26051b40a2c4157197aa738": (24873, "refs/heads/master"),
                "1dd8281162f30d6dda51f702b5ecfe70e366c945": (24874, "refs/heads/master"),
                "ad7a50bd7b511064915bc2a09f53157b6bbc7c5b": (24875, "refs/heads/master"),
                "0c5049ea2fe5002a0032a83de35bd7c1a033b62b": (24876, "refs/heads/master"),
                "be4aa1490dfc912800a02bcf48102ace7bde2f65": (24877, "refs/heads/master"),
            },
            "buckets": {
                "v8/ci": {
                    # bucket alias: luci.v8.ci
                    "builders": [
                        # client.v8
                        "V8 Fuchsia - builder",
                        "V8 Fuchsia - debug builder",
                        #"V8 Linux - arm64 - sim - MSAN - builder",
                        #"V8 Linux - arm64 - sim - MSAN",
                        "V8 Linux - builder",
                        "V8 Linux - debug builder",
                        "V8 Linux - debug",
                        "V8 Linux - gc stress",
                        "V8 Linux - shared - builder",
                        "V8 Linux - shared",
                        "V8 Linux - verify csa - builder",
                        "V8 Linux - verify csa",
                        "V8 Linux",
                        "V8 Linux64 - builder",
                        "V8 Linux64 - debug builder",
                        "V8 Linux64 - debug",
                        "V8 Linux64 - gc stress",
                        "V8 Linux64 - verify builtins",
                        "V8 Linux64 - verify csa - builder",
                        "V8 Linux64 - verify csa",
                        "V8 Linux64 - verify deterministic",
                        "V8 Linux64 ASAN - builder",
                        "V8 Linux64 ASAN",
                        "V8 Linux64 GC Stress - custom snapshot",
                        "V8 Linux64 TSAN - builder",
                        "V8 Linux64 TSAN",
                        "V8 Linux64",
                        "V8 Mac64 - builder",
                        "V8 Mac64",
                        "V8 Mac64 - debug builder",
                        "V8 Mac64 - debug",
                        "V8 Mac - arm64 - builder",
                        "V8 Mac - arm64",
                        "V8 Mac - arm64 - debug builder",
                        "V8 Mac - arm64 - debug",
                        "V8 Win32 - builder",
                        "V8 Win32",
                        "V8 Win32 - debug builder",
                        "V8 Win32 - debug",
                        "V8 Win64 - builder",
                        "V8 Win64",
                        "V8 Win64 - debug builder",
                        "V8 Win64 - debug",

                        # client.v8.ports
                        "V8 Arm - builder",
                        "V8 Arm - debug builder",
                        "V8 Android Arm - builder",
                        "V8 Android Arm64 - builder",
                        # crbug.com/586088
                        # 'V8 Arm',
                        "V8 Arm64 - builder",
                        "V8 Linux - arm - sim - builder",
                        "V8 Linux - arm - sim",
                        "V8 Linux - arm - sim - debug builder",
                        "V8 Linux - arm - sim - debug",
                        "V8 Linux - arm64 - sim - builder",
                        "V8 Linux - arm64 - sim",
                        "V8 Linux - arm64 - sim - debug builder",
                        "V8 Linux - arm64 - sim - debug",

                        # client.v8.fyi
                        "Linux V8 FYI Release (NVIDIA)",
                        "V8 Blink Linux",
                        # TODO(machenbach): Add back when builder is stable again.
                        # 'V8 Blink Linux Debug',
                        "V8 Linux GN",
                    ],
                },
            },
        },
        "project": "v8",
        "repo": "https://chromium.googlesource.com/v8/v8",
        "ref": "refs/heads/lkgr",
        "lkgr_status_gs_path": "chromium-v8/lkgr-status",
        # 10x9 h is the allowed lag in low commit periods (e.g. weekends)
        "allowed_lag": 4,
        "src_ref": "refs/heads/main",
    },
    schedule = "2/6 * * * *",
    execution_timeout = 3600,
    disable_resultdb_exports = True,
    in_list = "tools",
    notifies = ["infra"],
)
