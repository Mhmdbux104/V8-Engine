# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

load("//lib/lib.star", "CQ", "v8_builder")

v8_builder(
    name = "crossbench_presubmit",
    bucket = "try",
    executable = "recipe:run_presubmit",
    dimensions = {"os": "Ubuntu", "host_class": "default"},
    cq_properties = CQ.BLOCK,
    cq_branch_properties = CQ.BLOCK,
    properties = {"runhooks": False},
    priority = 25,
    service_account = "v8-try-builder@chops-service-accounts.iam.gserviceaccount.com",
    build_numbers = None,
)

luci.cq_group(
    name = "crossbench-main-cq",
    watch = cq.refset(
        repo = "https://chromium.googlesource.com/crossbench",
        refs = ["refs/heads/main"],
    ),
    acls = [
        acl.entry(
            [acl.CQ_COMMITTER],
            groups = [
                "crossbench-committers",
            ],
        ),
    ],
    verifiers = [
        luci.cq_tryjob_verifier(
            builder = "crossbench_presubmit",
            disable_reuse = True,
        ),
    ],
)
