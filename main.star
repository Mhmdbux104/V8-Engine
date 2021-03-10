#!/usr/bin/env lucicfg
# Copyright 2020 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

# Enable LUCI Realms support.
lucicfg.enable_experiment("crbug.com/1085650")

lucicfg.config(
    config_dir = "generated",
    tracked_files = [
        "commit-queue.cfg",
        "cr-buildbucket.cfg",
        "luci-milo.cfg",
        "luci-logdog.cfg",
        "luci-scheduler.cfg",
        "luci-notify.cfg",
        "project.cfg",
        "realms.cfg",
    ],
    fail_on_warnings = True,
)

luci.project(
    name = "v8",
    buildbucket = "cr-buildbucket.appspot.com",
    logdog = "luci-logdog",
    milo = "luci-milo",
    notify = "luci-notify.appspot.com",
    scheduler = "luci-scheduler",
    swarming = "chromium-swarm.appspot.com",
    acls = [
        acl.entry(
            [
                acl.BUILDBUCKET_READER,
                acl.LOGDOG_READER,
                acl.PROJECT_CONFIGS_READER,
                acl.SCHEDULER_READER,
            ],
            groups = ["all"],
        ),
        acl.entry(
            [acl.SCHEDULER_OWNER],
            groups = [
                "project-v8-sheriffs",
            ],
        ),
        acl.entry(
            [acl.LOGDOG_WRITER],
            groups = ["luci-logdog-chromium-writers"],
        ),
        acl.entry(
            [acl.CQ_COMMITTER],
            groups = [
                "project-v8-committers",
            ],
        ),
        acl.entry(
            [acl.CQ_DRY_RUNNER],
            groups = [
                "project-v8-tryjob-access",
            ],
        ),
    ],
)

luci.logdog(gs_bucket = "chromium-luci-logdog")

ci_bindigs = [
    luci.binding(
        realm = "ci",
        roles = "role/buildbucket.triggerer",
        groups = [
            "service-account-v8-bot"
        ],
        users = [
            "luci-scheduler@appspot.gserviceaccount.com",
            "v8-ci-builder@chops-service-accounts.iam.gserviceaccount.com",
        ]
    )
]

try_bindings = [
    luci.binding(
        realm = "ci",
        roles = "role/buildbucket.triggerer",
        groups = [
            "service-account-cq",
            "project-v8-tryjob-access",
            "service-account-v8-bot",
        ],
        users = [
            "luci-scheduler@appspot.gserviceaccount.com",
        ],
    )
]

luci.bucket(name = "ci", bindings = ci_bindigs)
luci.bucket(name = "ci.br.beta", bindings = ci_bindigs)
luci.bucket(name = "ci.br.stable", bindings = ci_bindigs)
luci.bucket(name = "try", bindings = try_bindings)
luci.bucket(name = "try.triggered", bindings = try_bindings)

exec("//lib/recipes.star")

exec("//builders/all.star")

exec("//cq.star")
exec("//gitiles.star")
exec("//milo.star")
exec("//notify.star")
