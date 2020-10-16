# Copyright 2020 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

load("//lib/lib.star", "FAILED_STEPS_EXCLUDE")

luci.notifier(
    name = "beta/stable notifier",
    on_occurrence = ["FAILURE"],
    failed_step_regexp_exclude = FAILED_STEPS_EXCLUDE,
    notify_emails = [
        "v8-waterfall-sheriff@grotations.appspotmail.com",
    ],
)


luci.notifier(
    name = "api stability notifier",
    on_occurrence = ["FAILURE"],
    failed_step_regexp = [
        "compile",
    ],
    notify_emails = [
        "machenbach@chromium.org",
        "hablich@chromium.org",
    ],
    notified_by = [
        "Linux V8 API Stability",
    ],
    # "subject_template": "V8 API checker %(result)s in %(project_name)s, revision %(revision)s"
)

luci.notifier(
    name = "vtunejit notifier",
    on_occurrence = ["FAILURE"],
    failed_step_regexp = [
        "gclient runhooks",
        "compile",
    ],
    notify_emails = ["chunyang.dai@intel.com"],
    notified_by = ["ci/V8 Linux - vtunejit"],
    # "status_template": "buildbot failure in %(project_name)s on %(builder_name)s, %(unsatisfied)s"
)
