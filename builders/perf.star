load("//lib/lib.star", "GOMA", "perf_builder")

perf_builder(
    name = "V8 Arm - builder - perf",
    properties = {"target_arch": "arm"},
)
perf_builder(
    name = "V8 Arm64 - builder - perf",
    properties = {"target_arch": "arm", "target_bits": 64},
)
perf_builder(
    name = "V8 Android Arm - builder - perf",
    properties = {"target_arch": "arm", "target_platform": "android"},
)
perf_builder(
    name = "V8 Android Arm64 - builder - perf",
    properties = {"target_arch": "arm", "target_platform": "android"},
)
perf_builder(
    name = "V8 Linux - builder - perf",
)
perf_builder(
    name = "V8 Linux64 - builder - perf",
)
