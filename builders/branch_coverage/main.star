# Copyright 2020 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

load("//lib/lib.star", "GOMA", "branch_coverage_builder", "in_branch_console", "v8_builder")

def coverage_builder(**kwargs):
    props = kwargs.pop("properties", {})
    props["mastername"] = "client.v8"
    kwargs["properties"] = props
    return branch_coverage_builder(**kwargs)

def exceptions(*args):
    # foldable wrapper
    pass

exceptions(
    # These builders have some irregularities between branches
    v8_builder(
        name = "V8 Linux64 - builder",
        bucket = "ci",
        triggered_by = ["v8-trigger"],
        triggering_policy = scheduler.policy(
            kind = scheduler.GREEDY_BATCHING_KIND,
            max_batch_size = 1,
        ),
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"triggers": ["V8 Linux64", "V8 Linux64 - fyi"], "mastername": "client.v8", "track_build_dependencies": True, "build_config": "Release", "binary_size_tracking": {"category": "linux64", "binary": "d8"}},
        use_goma = GOMA.DEFAULT,
        in_console = "main/Linux64",
    ),
    v8_builder(
        name = "V8 Linux64 - debug builder",
        bucket = "ci",
        triggered_by = ["v8-trigger"],
        triggering_policy = scheduler.policy(
            kind = scheduler.GREEDY_BATCHING_KIND,
            max_batch_size = 1,
        ),
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Debug", "mastername": "client.v8", "set_gclient_var": "download_jsfunfuzz", "triggers": ["V8 Fuzzer", "V8 Linux64 - debug", "V8 Linux64 - debug - fyi"]},
        use_goma = GOMA.DEFAULT,
        in_console = "main/Linux64",
    ),
    v8_builder(
        name = "V8 Fuchsia - builder",
        bucket = "ci",
        triggered_by = ["v8-trigger"],
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", "target_platform": "fuchsia", "mastername": "client.v8", "triggers": ["V8 Fuchsia"]},
        use_goma = GOMA.DEFAULT,
        in_console = "main/Fuchsia",
    ),
    v8_builder(
        name = "V8 Linux64 - builder",
        bucket = "ci.br.beta",
        triggered_by = ["v8-trigger-br-beta"],
        triggering_policy = scheduler.policy(
            kind = scheduler.GREEDY_BATCHING_KIND,
            max_batch_size = 1,
        ),
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"triggers": ["V8 Linux64"], "mastername": "client.v8", "track_build_dependencies": True, "build_config": "Release", "binary_size_tracking": {"category": "linux64", "binary": "d8"}},
        use_goma = GOMA.DEFAULT,
        notifies = ["beta/stable notifier"],
        in_console = "br.beta/Linux64",
    ),
    v8_builder(
        name = "V8 Linux64 - debug builder",
        bucket = "ci.br.beta",
        triggered_by = ["v8-trigger-br-beta"],
        triggering_policy = scheduler.policy(
            kind = scheduler.GREEDY_BATCHING_KIND,
            max_batch_size = 1,
        ),
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Debug", "mastername": "client.v8", "set_gclient_var": "download_jsfunfuzz", "triggers": ["V8 Fuzzer", "V8 Linux64 - debug"]},
        use_goma = GOMA.DEFAULT,
        notifies = ["beta/stable notifier"],
        in_console = "br.beta/Linux64",
    ),
    v8_builder(
        name = "V8 Fuchsia - builder",
        bucket = "ci.br.beta",
        triggered_by = ["v8-trigger-br-beta"],
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", "target_platform": "fuchsia", "mastername": "client.v8"},
        use_goma = GOMA.DEFAULT,
        notifies = ["beta/stable notifier"],
        in_console = "br.beta/Fuchsia",
    ),
    v8_builder(
        name = "V8 Linux64 - builder",
        bucket = "ci.br.stable",
        triggered_by = ["v8-trigger-br-stable"],
        triggering_policy = scheduler.policy(
            kind = scheduler.GREEDY_BATCHING_KIND,
            max_batch_size = 1,
        ),
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"triggers": ["V8 Linux64"], "mastername": "client.v8", "track_build_dependencies": True, "build_config": "Release", "binary_size_tracking": {"category": "linux64", "binary": "d8"}},
        use_goma = GOMA.DEFAULT,
        notifies = ["beta/stable notifier"],
        in_console = "br.stable/Linux64",
    ),
    v8_builder(
        name = "V8 Linux64 - debug builder",
        bucket = "ci.br.stable",
        triggered_by = ["v8-trigger-br-stable"],
        triggering_policy = scheduler.policy(
            kind = scheduler.GREEDY_BATCHING_KIND,
            max_batch_size = 1,
        ),
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Debug", "mastername": "client.v8", "set_gclient_var": "download_jsfunfuzz", "triggers": ["V8 Fuzzer", "V8 Linux64 - debug"]},
        use_goma = GOMA.DEFAULT,
        notifies = ["beta/stable notifier"],
        in_console = "br.stable/Linux64",
    ),
    v8_builder(
        name = "V8 Fuchsia - builder",
        bucket = "ci.br.stable",
        triggered_by = ["v8-trigger-br-stable"],
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", "target_platform": "fuchsia", "mastername": "client.v8"},
        use_goma = GOMA.DEFAULT,
        notifies = ["beta/stable notifier"],
        in_console = "br.stable/Fuchsia",
    ),
)

in_category = in_branch_console("main")

in_category(
    "Linux",
    coverage_builder(
        name = "V8 Linux - builder",
        triggering_policy = scheduler.policy(
            kind = scheduler.GREEDY_BATCHING_KIND,
            max_batch_size = 1,
        ),
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"triggers": ["V8 Linux"], "set_gclient_var": "download_gcmole", "build_config": "Release", "binary_size_tracking": {"category": "linux32", "binary": "d8"}},
    ),
    coverage_builder(
        name = "V8 Linux - debug builder",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Debug", "triggers": ["V8 Linux - debug", "V8 Linux - gc stress"]},
    ),
    coverage_builder(
        name = "V8 Linux",
        triggered_by_gitiles = False,
    ),
    coverage_builder(
        name = "V8 Linux - debug",
        triggered_by_gitiles = False,
    ),
    coverage_builder(
        name = "V8 Linux - full debug",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Debug", },
    ),
    coverage_builder(
        name = "V8 Linux - shared",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", "binary_size_tracking": {"category": "linux32", "binary": "libv8.so"}},
    ),
    coverage_builder(
        name = "V8 Linux - noi18n - debug",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Debug", },
    ),
    coverage_builder(
        name = "V8 Linux - verify csa",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", },
    ),
    coverage_builder(
        name = "V8 Linux - vtunejit",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Debug", "set_gclient_var": "checkout_ittapi"},
    ),
)

in_category(
    "Linux64",
    coverage_builder(
        name = "V8 Linux64 - custom snapshot - debug builder",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Debug", "triggers": ["V8 Linux64 - custom snapshot - debug", "V8 Linux64 GC Stress - custom snapshot"]},
    ),
    coverage_builder(
        name = "V8 Linux64",
        triggered_by_gitiles = False,
    ),
    coverage_builder(
        name = "V8 Linux64 - internal snapshot",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", },
    ),
    coverage_builder(
        name = "V8 Linux64 - debug",
        triggered_by_gitiles = False,
    ),
    coverage_builder(
        name = "V8 Linux64 - custom snapshot - debug",
        triggered_by_gitiles = False,
    ),
    coverage_builder(
        name = "V8 Linux64 - debug - header includes",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Debug", "set_gclient_var": "check_v8_header_includes"},
    ),
    coverage_builder(
        name = "V8 Linux64 - shared",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", },
    ),
    coverage_builder(
        name = "V8 Linux64 - verify csa",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", },
    ),
    coverage_builder(
        name = "V8 Linux64 - pointer compression",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", },
    ),
)

in_category(
    "Fuchsia",
    coverage_builder(
        name = "V8 Fuchsia - debug builder",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Debug", "target_platform": "fuchsia", },
    ),
)

in_category(
    "Windows",
    coverage_builder(
        name = "V8 Win32 - builder",
        dimensions = {"os": "Windows-10", "cpu": "x86-64"},
        properties = {"build_config": "Release", "triggers": ["V8 Win32"], "binary_size_tracking": {"category": "win32", "binary": "d8.exe"}},
        use_goma = GOMA.AST,
    ),
    coverage_builder(
        name = "V8 Win32 - debug builder",
        dimensions = {"os": "Windows-10", "cpu": "x86-64"},
        properties = {"build_config": "Debug", "triggers": ["V8 Win32 - debug"]},
        use_goma = GOMA.AST,
    ),
    coverage_builder(
        name = "V8 Win32",
        triggered_by_gitiles = False,
    ),
    coverage_builder(
        name = "V8 Win32 - debug",
        triggered_by_gitiles = False,
    ),
    coverage_builder(
        name = "V8 Win64",
        dimensions = {"os": "Windows-10", "cpu": "x86-64"},
        properties = {"build_config": "Release", "binary_size_tracking": {"category": "win64", "binary": "d8.exe"}},
        use_goma = GOMA.AST,
    ),
    coverage_builder(
        name = "V8 Win64 - debug",
        dimensions = {"os": "Windows-10", "cpu": "x86-64"},
        properties = {"build_config": "Debug", },
        use_goma = GOMA.AST,
    ),
    coverage_builder(
        name = "V8 Win64 - msvc",
        dimensions = {"os": "Windows-10", "cpu": "x86-64"},
        properties = {"build_config": "Release", "use_goma": False, },
        use_goma = GOMA.AST,
    ),
)

in_category(
    "Mac",
    coverage_builder(
        name = "V8 Mac64",
        dimensions = {"os": "Mac-10.13", "cpu": "x86-64"},
        properties = {"build_config": "Release", "binary_size_tracking": {"category": "mac64", "binary": "d8"}},
        caches = [
            swarming.cache(
                path = "osx_sdk",
                name = "osx_sdk",
            ),
        ],
    ),
    coverage_builder(
        name = "V8 Mac64 - debug",
        dimensions = {"os": "Mac-10.13", "cpu": "x86-64"},
        properties = {"build_config": "Debug", },
        caches = [
            swarming.cache(
                path = "osx_sdk",
                name = "osx_sdk",
            ),
        ],
    ),
)

in_category(
    "GCStress",
    coverage_builder(
        name = "V8 Linux - gc stress",
        triggered_by_gitiles = False,
    ),
    coverage_builder(
        name = "V8 Linux64 GC Stress - custom snapshot",
        triggered_by_gitiles = False,
    ),
    coverage_builder(
        name = "V8 Mac64 GC Stress",
        dimensions = {"os": "Mac-10.13", "cpu": "x86-64"},
        properties = {"build_config": "Debug", },
        caches = [
            swarming.cache(
                path = "osx_sdk",
                name = "osx_sdk",
            ),
        ],
    ),
)

in_category(
    "Sanitizers",
    coverage_builder(
        name = "V8 Linux64 ASAN",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", },
    ),
    coverage_builder(
        name = "V8 Linux64 - cfi",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", },
    ),
    coverage_builder(
        name = "V8 Linux64 TSAN - builder",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", "triggers": ["V8 Linux64 TSAN", "V8 Linux64 TSAN - concurrent marking", "V8 Linux64 TSAN - isolates"]},
    ),
    coverage_builder(
        name = "V8 Linux64 TSAN",
        triggered_by_gitiles = False,
    ),
    coverage_builder(
        name = "V8 Linux64 TSAN - concurrent marking",
        triggered_by_gitiles = False,
        execution_timeout = 19800,
    ),
    coverage_builder(
        name = "V8 Linux64 TSAN - isolates",
        triggered_by_gitiles = False,
    ),
    coverage_builder(
        name = "V8 Linux - arm64 - sim - CFI",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", },
    ),
    coverage_builder(
        name = "V8 Linux - arm64 - sim - MSAN",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", "set_gclient_var": "checkout_instrumented_libraries"},
    ),
    coverage_builder(
        name = "V8 Linux64 UBSan",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", },
    ),
    coverage_builder(
        name = "V8 Mac64 ASAN",
        dimensions = {"os": "Mac-10.13", "cpu": "x86-64"},
        properties = {"build_config": "Release", },
        caches = [
            swarming.cache(
                path = "osx_sdk",
                name = "osx_sdk",
            ),
        ],
    ),
    coverage_builder(
        name = "V8 Win64 ASAN",
        dimensions = {"os": "Windows-10", "cpu": "x86-64"},
        properties = {"build_config": "Release", },
        use_goma = GOMA.AST,
    ),
)

in_category(
    "Misc",
    coverage_builder(
        name = "V8 Presubmit",
        triggering_policy = scheduler.policy(
            kind = scheduler.GREEDY_BATCHING_KIND,
            max_batch_size = 1,
        ),
        executable = {"name": "v8/presubmit"},
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        use_goma = GOMA.NONE,
    ),
    coverage_builder(
        name = "V8 Fuzzer",
        triggered_by_gitiles = False,
        execution_timeout = 19800,
    ),
    coverage_builder(
        name = "V8 Linux gcc",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Release", "set_gclient_var": "check_v8_header_includes"},
        use_goma = GOMA.NO,
    ),
    coverage_builder(
        name = "V8 Linux64 gcc - debug",
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"build_config": "Debug", "set_gclient_var": "check_v8_header_includes"},
        use_goma = GOMA.NO,
    ),
)
