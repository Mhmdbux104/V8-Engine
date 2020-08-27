load("//lib/lib.star", "GOMA", "v8_builder")

def chromium_builder(name):
    v8_builder(
        name = name,
        bucket = "ci",
        triggered_by = ["chromium-trigger"],
        executable = {"name": "chromium"},
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        properties = {"mastername": "client.v8.chromium"},
        use_goma = GOMA.DEFAULT,
        in_console = "chromium/Future",
    )

chromium_builder(
    name = "Linux - Future",
)
chromium_builder(
    name = "Linux - Future (dbg)",
)
chromium_builder(
    name = "Linux V8 API Stability",
)
