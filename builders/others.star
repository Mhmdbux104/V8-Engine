load("//lib/lib.star", "GOMA", "v8_builder")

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
)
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
)
v8_builder(
    name = "V8 Fuchsia - builder",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"build_config": "Release", "target_platform": "fuchsia", "mastername": "client.v8", "triggers": ["V8 Fuchsia"]},
    use_goma = GOMA.DEFAULT,
    in_console = "main/Fuchsia",
)
v8_builder(
    name = "V8 Linux64 - pointer compression without dchecks",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"triggers_proxy": True, "build_config": "Release", "mastername": "client.v8"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 iOS - sim",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    dimensions = {"os": "Mac-10.14", "cpu": "x86-64"},
    properties = {"build_config": "Release", "$depot_tools/osx_sdk": {"sdk_version": "11b52"}, "target_platform": "ios", "mastername": "client.v8"},
    caches = [
        swarming.cache(
            path = "osx_sdk",
            name = "osx_sdk",
        ),
    ],
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Linux64 - debug - perfetto - builder",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"build_config": "Debug", "mastername": "client.v8", "triggers": ["V8 Linux64 - debug - perfetto"]},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Linux64 - debug - perfetto",
    bucket = "ci",
    dimensions = {"host_class": "multibot"},
    execution_timeout = 19800,
    properties = {"mastername": "client.v8"},
)
v8_builder(
    name = "V8 Linux64 - Fuzzilli",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"build_config": "Release", "mastername": "client.v8"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Linux64 - fyi",
    bucket = "ci",
    dimensions = {"host_class": "multibot"},
    execution_timeout = 19800,
    properties = {"mastername": "client.v8"},
)
v8_builder(
    name = "V8 Linux64 - debug - fyi",
    bucket = "ci",
    dimensions = {"host_class": "multibot"},
    execution_timeout = 19800,
    properties = {"mastername": "client.v8"},
)
v8_builder(
    name = "V8 Linux64 - gcov coverage",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"enable_swarming": False, "mastername": "client.v8", "clobber": True, "coverage": "gcov", "build_config": "Release"},
    use_goma = GOMA.NO,
)
v8_builder(
    name = "V8 Linux - predictable",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"build_config": "Release", "mastername": "client.v8"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Linux64 - reverse jsargs",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"build_config": "Debug", "mastername": "client.v8"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Fuchsia",
    bucket = "ci",
    dimensions = {"host_class": "multibot"},
    properties = {"mastername": "client.v8"},
)
v8_builder(
    name = "V8 Mac64 - full debug",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    dimensions = {"os": "Mac-10.13", "cpu": "x86-64"},
    properties = {"build_config": "Debug", "mastername": "client.v8"},
    caches = [
        swarming.cache(
            path = "osx_sdk",
            name = "osx_sdk",
        ),
    ],
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Blink Mac",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    executable = {"name": "chromium_integration"},
    dimensions = {"os": "Mac-10.13", "cpu": "x86-64"},
    execution_timeout = 10800,
    properties = {"mastername": "client.v8.fyi"},
    caches = [
        swarming.cache(
            path = "osx_sdk",
            name = "osx_sdk",
        ),
    ],
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Blink Win",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    executable = {"name": "chromium_integration"},
    dimensions = {"os": "Windows-10", "cpu": "x86-64"},
    execution_timeout = 10800,
    properties = {"mastername": "client.v8.fyi"},
    use_goma = GOMA.AST,
)
v8_builder(
    name = "V8 Blink Linux",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_concurrent_invocations = 3,
        max_batch_size = 1,
    ),
    executable = {"name": "chromium_integration"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"mastername": "client.v8.fyi"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Blink Linux Debug",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    triggering_policy = scheduler.policy(
        kind = scheduler.LOGARITHMIC_BATCHING_KIND,
        log_base = 2.0,
    ),
    executable = {"name": "chromium_integration"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"mastername": "client.v8.fyi"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Blink Linux Future",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    executable = {"name": "chromium_integration"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"mastername": "client.v8.fyi"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "Linux Debug Builder",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    executable = {"name": "chromium"},
    dimensions = {"host_class": "large_disk", "os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"mastername": "client.v8.fyi"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Linux GN",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    executable = {"name": "chromium"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"mastername": "client.v8.fyi"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Android GN (dbg)",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    executable = {"name": "chromium"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"mastername": "client.v8.fyi"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "Linux ASAN Builder",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    executable = {"name": "chromium"},
    dimensions = {"host_class": "large_disk", "os": "Ubuntu-16.04", "cpu": "x86-64"},
    execution_timeout = 18000,
    properties = {"mastername": "client.v8.fyi"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "Win V8 FYI Release (NVIDIA)",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    executable = {"name": "chromium_integration"},
    dimensions = {"os": "Windows-10", "cpu": "x86-64"},
    execution_timeout = 10800,
    properties = {"mastername": "client.v8.fyi"},
    use_goma = GOMA.AST,
)
v8_builder(
    name = "Mac V8 FYI Release (Intel)",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    executable = {"name": "chromium_integration"},
    dimensions = {"os": "Mac-10.13", "cpu": "x86-64"},
    properties = {"mastername": "client.v8.fyi"},
    caches = [
        swarming.cache(
            path = "osx_sdk",
            name = "osx_sdk",
        ),
    ],
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "Linux V8 FYI Release (NVIDIA)",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    executable = {"name": "chromium_integration"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"mastername": "client.v8.fyi"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "Linux V8 FYI Release - pointer compression (NVIDIA)",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    executable = {"name": "chromium_integration"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"mastername": "client.v8.fyi"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "Android V8 FYI Release (Nexus 5X)",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    executable = {"name": "chromium_integration"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    execution_timeout = 10800,
    properties = {"mastername": "client.v8.fyi"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Linux64 - node.js integration ng",
    bucket = "ci",
    triggered_by = ["v8-trigger"],
    executable = {"name": "v8/node_integration_ng"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"v8_tot": True, "mastername": "client.v8.fyi"},
    use_goma = GOMA.DEFAULT,
)

v8_builder(
    name = "V8 Official Arm32",
    bucket = "ci",
    triggered_by = ["v8-trigger-official"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    executable = {"name": "v8/archive"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"build_config": "Release", "mastername": "client.v8.official", "target_bits": 32, "target_arch": "arm"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Official Arm64",
    bucket = "ci",
    triggered_by = ["v8-trigger-official"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    executable = {"name": "v8/archive"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"build_config": "Release", "mastername": "client.v8.official", "target_bits": 64, "target_arch": "arm"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Official Android Arm32",
    bucket = "ci",
    triggered_by = ["v8-trigger-official"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    executable = {"name": "v8/archive"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"mastername": "client.v8.official", "target_bits": 32, "build_config": "Release", "target_platform": "android", "target_arch": "arm"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Official Android Arm64",
    bucket = "ci",
    triggered_by = ["v8-trigger-official"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    executable = {"name": "v8/archive"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"mastername": "client.v8.official", "target_bits": 64, "build_config": "Release", "target_platform": "android", "target_arch": "arm"},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Official Linux32",
    bucket = "ci",
    triggered_by = ["v8-trigger-official"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    executable = {"name": "v8/archive"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"build_config": "Release", "mastername": "client.v8.official", "target_bits": 32},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Official Linux32 Debug",
    bucket = "ci",
    triggered_by = ["v8-trigger-official"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    executable = {"name": "v8/archive"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"build_config": "Debug", "mastername": "client.v8.official", "target_bits": 32},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Official Linux64",
    bucket = "ci",
    triggered_by = ["v8-trigger-official"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    executable = {"name": "v8/archive"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"build_config": "Release", "mastername": "client.v8.official", "target_bits": 64},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Official Linux64 Debug",
    bucket = "ci",
    triggered_by = ["v8-trigger-official"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    executable = {"name": "v8/archive"},
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"build_config": "Debug", "mastername": "client.v8.official", "target_bits": 64},
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Official Win32",
    bucket = "ci",
    triggered_by = ["v8-trigger-official"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    executable = {"name": "v8/archive"},
    dimensions = {"os": "Windows-10", "cpu": "x86-64"},
    properties = {"build_config": "Release", "mastername": "client.v8.official", "target_bits": 32},
    use_goma = GOMA.AST,
)
v8_builder(
    name = "V8 Official Win32 Debug",
    bucket = "ci",
    triggered_by = ["v8-trigger-official"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    executable = {"name": "v8/archive"},
    dimensions = {"os": "Windows-10", "cpu": "x86-64"},
    properties = {"build_config": "Debug", "mastername": "client.v8.official", "target_bits": 32},
    use_goma = GOMA.AST,
)
v8_builder(
    name = "V8 Official Win64",
    bucket = "ci",
    triggered_by = ["v8-trigger-official"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    executable = {"name": "v8/archive"},
    dimensions = {"os": "Windows-10", "cpu": "x86-64"},
    properties = {"build_config": "Release", "mastername": "client.v8.official", "target_bits": 64},
    use_goma = GOMA.AST,
)
v8_builder(
    name = "V8 Official Win64 Debug",
    bucket = "ci",
    triggered_by = ["v8-trigger-official"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    executable = {"name": "v8/archive"},
    dimensions = {"os": "Windows-10", "cpu": "x86-64"},
    properties = {"build_config": "Debug", "mastername": "client.v8.official", "target_bits": 64},
    use_goma = GOMA.AST,
)
v8_builder(
    name = "V8 Official Mac64",
    bucket = "ci",
    triggered_by = ["v8-trigger-official"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    executable = {"name": "v8/archive"},
    dimensions = {"os": "Mac-10.13", "cpu": "x86-64"},
    properties = {"build_config": "Release", "mastername": "client.v8.official", "target_bits": 64},
    caches = [
        swarming.cache(
            path = "osx_sdk",
            name = "osx_sdk",
        ),
    ],
    use_goma = GOMA.DEFAULT,
)
v8_builder(
    name = "V8 Official Mac64 Debug",
    bucket = "ci",
    triggered_by = ["v8-trigger-official"],
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    executable = {"name": "v8/archive"},
    dimensions = {"os": "Mac-10.13", "cpu": "x86-64"},
    properties = {"build_config": "Debug", "mastername": "client.v8.official", "target_bits": 64},
    caches = [
        swarming.cache(
            path = "osx_sdk",
            name = "osx_sdk",
        ),
    ],
    use_goma = GOMA.DEFAULT,
)

v8_builder(
    name = "v8_flako",
    bucket = "try.triggered",
    executable = {"name": "v8/flako"},
    execution_timeout = 14400,
)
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
    in_console = "br.beta/Linux64",
)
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
    in_console = "br.beta/Linux64",
)
v8_builder(
    name = "V8 Fuchsia - builder",
    bucket = "ci.br.beta",
    triggered_by = ["v8-trigger-br-beta"],
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"build_config": "Release", "target_platform": "fuchsia", "mastername": "client.v8"},
    use_goma = GOMA.DEFAULT,
    in_console = "br.beta/Fuchsia",
)
v8_builder(
    name = "V8 iOS - sim",
    bucket = "ci.br.beta",
    dimensions = {"os": "Mac-10.14", "cpu": "x86-64"},
    properties = {"build_config": "Release", "$depot_tools/osx_sdk": {"sdk_version": "11b52"}, "target_platform": "ios", "mastername": "client.v8"},
    caches = [
        swarming.cache(
            path = "osx_sdk",
            name = "osx_sdk",
        ),
    ],
)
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
    in_console = "br.stable/Linux64",
)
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
    in_console = "br.stable/Linux64",
)
v8_builder(
    name = "V8 Fuchsia - builder",
    bucket = "ci.br.stable",
    triggered_by = ["v8-trigger-br-stable"],
    dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
    properties = {"build_config": "Release", "target_platform": "fuchsia", "mastername": "client.v8"},
    use_goma = GOMA.DEFAULT,
    in_console = "br.stable/Fuchsia",
)
