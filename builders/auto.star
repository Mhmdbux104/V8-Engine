load("//lib/lib.star", "auto_builder", "v8_builder")

auto_builder(
    name = "Auto-tag",
    recipe = "v8/auto_tag",
    execution_timeout = 21600,
    properties = {"mastername": "client.v8.branches"},
    schedule = "triggered",
    triggering_policy = scheduler.policy(
        kind = scheduler.GREEDY_BATCHING_KIND,
        max_batch_size = 1,
    ),
    triggered_by = ["v8-trigger-branches-auto-tag"],
)
auto_builder(
    name = "V8 lkgr finder",
    recipe = "lkgr_finder",
    cipd_package = "infra/recipe_bundles/chromium.googlesource.com/infra/infra",
    cipd_version = "refs/heads/master",
    properties = {
        "lkgr_project": "v8",
        "allowed_lag": 4,
    },
    schedule = "8,23,38,53 * * * *",
)
auto_builder(
    name = "Auto-roll - push",
    recipe = "v8/auto_roll_push",
    schedule = "12,27,42,57 * * * *",
)
auto_builder(
    name = "Auto-roll - deps",
    recipe = "v8/auto_roll_deps",
    schedule = "0,15,30,45 * * * *",
)
auto_builder(
    name = "Auto-roll - v8 deps",
    recipe = "v8/auto_roll_v8_deps",
    schedule = "0 3 * * *",
)
auto_builder(
    name = "Auto-roll - test262",
    recipe = "v8/auto_roll_v8_deps",
    schedule = "0 14 * * *",
)
auto_builder(
    name = "Auto-roll - wasm-spec",
    recipe = "v8/auto_roll_v8_deps",
    schedule = "0 4 * * *",
)
auto_builder(
    name = "Auto-roll - release process",
    recipe = "v8/auto_roll_release_process",
    schedule = "10,25,40,55 * * * *",
)

v8_builder(
    name = "v8_verify_flakes",
    bucket = "try.triggered",
    executable = {"name": "v8/verify_flakes"},
    execution_timeout = 16200,
    schedule = "with 3h interval",
)
