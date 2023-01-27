# Copyright 2022 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

load("//lib/lib.star", "CQ", "v8_builder")

def crossbench_cbb_builder(builder_name, recipe_path, os, dimensions = None):
    dims = {
        "pool": "luci.flex.try",
        "os": os,
    }

    if dimensions:
        dims.update(dimensions)

    luci.builder(
        name = builder_name,
        bucket = "try",
        dimensions = dims,
        executable = luci.recipe(
            name = recipe_path,
            cipd_package = "infra/recipe_bundles/chromium.googlesource.com/chromium/tools/build",
        ),
    )

# TODO(ashwinpv): Once verified, add this builder to CQ
crossbench_cbb_builder("Crossbench CBB Mac Try", "perf/crossbench", "Mac")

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
                "project-v8-committers",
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
