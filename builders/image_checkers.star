load("//lib/lib.star", "GCLIENT_VARS", "GOMA", "v8_builder")

luci.builder(
    bucket = "infra.ci",
    name = "V8 Win64 Image Checker",
    swarming_host = "chromium-swarm.appspot.com",
    swarming_tags = ["vpython:native-python-wrapper"],
    dimensions = {"cpu": "x86-64", "host_class": "default", "os": "Windows-10", "pool": "luci.flex.ci"},
    executable = "recipe:v8",
    properties = {
        "$build/goma": {
            "enable_ats": True,
            "rpc_extra_params": "?prod",
            "server_host": "goma.chromium.org",
        },
        "$recipe_engine/isolated": {
            "server": "https://isolateserver.appspot.com/",
        },
        "binary_size_tracking": {
            "binary": "d8.exe",
            "category": "win64",
        },
        "builder_group": "client.v8",
        "recipe": "v8",
    },
    execution_timeout = 7200 * time.second,
    build_numbers = True,
    service_account = "v8-ci-builder@chops-service-accounts.iam.gserviceaccount.com",
    triggered_by = ["v8-trigger"],
)

luci.console_view_entry(
    console_view = "image_checkers",
    builder = "V8 Win64 Image Checker",
)
