load("//definitions.star", "beta_version", "stable_version")

luci.gitiles_poller(
    name = "chromium-trigger",
    bucket = "ci",
    repo = "https://chromium.googlesource.com/chromium/src",
    refs = ["refs/heads/master"],
)
luci.gitiles_poller(
    name = "v8-trigger",
    bucket = "ci",
    repo = "https://chromium.googlesource.com/v8/v8",
    refs = ["refs/heads/master"],
)
luci.gitiles_poller(
    name = "v8-trigger-br-beta",
    bucket = "ci.br.beta",
    repo = "https://chromium.googlesource.com/v8/v8",
    refs = ["refs/branch-heads/" + beta_version],
)
luci.gitiles_poller(
    name = "v8-trigger-br-stable",
    bucket = "ci.br.stable",
    repo = "https://chromium.googlesource.com/v8/v8",
    refs = ["refs/branch-heads/" + stable_version],
)
luci.gitiles_poller(
    name = "v8-trigger-official",
    bucket = "ci",
    repo = "https://chromium.googlesource.com/v8/v8",
    refs = [
        "refs/branch-heads/\\d+\\.\\d+",
        "refs/heads/\\d+\\.\\d+\\.\\d+",
    ],
)
luci.gitiles_poller(
    name = "v8-trigger-branches-auto-tag",
    bucket = "ci",
    repo = "https://chromium.googlesource.com/v8/v8",
    refs = ["refs/branch-heads/\\d+\\.\\d+"],
)
