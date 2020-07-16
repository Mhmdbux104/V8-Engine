waterfall_acls = [
    acl.entry(
        roles = acl.BUILDBUCKET_TRIGGERER,
        users = [
            "luci-scheduler@appspot.gserviceaccount.com",
            "v8-ci-builder@chops-service-accounts.iam.gserviceaccount.com",
        ],
        groups = ["service-account-v8-bot"],
    ),
]

tryserver_acls = [
    acl.entry(
        roles = acl.BUILDBUCKET_TRIGGERER,
        users = [
            "luci-scheduler@appspot.gserviceaccount.com",
        ],
        groups = [
            "service-account-cq",
            "project-v8-tryjob-access",
            "service-account-v8-bot",
        ],
    ),
]

defaults_ci = {
    "bucket": "ci",
    "executable": {"name": "v8", "cipd_package": "infra/recipe_bundles/chromium.googlesource.com/chromium/tools/build", "cipd_version": "refs/heads/master"},
    "swarming_tags": ["vpython:native-python-wrapper"],
    "dimensions": {"host_class": "default"},
    "service_account": "v8-ci-builder@chops-service-accounts.iam.gserviceaccount.com",
    "execution_timeout": 7200,
    "build_numbers": True,
    "properties": {},
}
defaults_try = {
    "bucket": "try",
    "executable": {"name": "v8", "cipd_package": "infra/recipe_bundles/chromium.googlesource.com/chromium/tools/build", "cipd_version": "refs/heads/master"},
    "swarming_tags": ["vpython:native-python-wrapper"],
    "dimensions": {"host_class": "default"},
    "service_account": "v8-try-builder@chops-service-accounts.iam.gserviceaccount.com",
    "execution_timeout": 1800,
    "properties": {"mastername": "tryserver.v8"},
}
defaults_triggered = {
    "bucket": "try.triggered",
    "executable": {"name": "v8", "cipd_package": "infra/recipe_bundles/chromium.googlesource.com/chromium/tools/build", "cipd_version": "refs/heads/master"},
    "swarming_tags": ["vpython:native-python-wrapper"],
    "dimensions": {"host_class": "multibot", "pool": "luci.v8.try"},
    "service_account": "v8-try-builder@chops-service-accounts.iam.gserviceaccount.com",
    "execution_timeout": 3600,
    "properties": {"mastername": "tryserver.v8"},
    "caches": [
        swarming.cache(
            path = "builder",
            name = "v8_builder_cache_nowait",
        ),
    ],
}

goma_props = {"$build/goma": {"server_host": "goma.chromium.org", "rpc_extra_params": "?prod"}}

def v8_builder(defaults, **kv_args):
    kv_args = fix_args(defaults, **kv_args)
    luci.builder(**kv_args)

def v8_branch_coverage_builder(**kv_args):
    kv_args = fix_args(defaults_ci, **kv_args)
    for bucket_name in ["ci", "ci.br.beta", "ci.br.stable"]:
        args = dict(kv_args)
        if bucket_name != "ci":
            args["dimensions"]["pool"] = "luci.v8.ci"
        if "triggers" in kv_args["properties"]:
            props = dict(args["properties"])
            props["triggers"] = fix_trigger(
                bucket_name,
                props["triggers"],
            )
            args["properties"] = props
        luci.builder(bucket = bucket_name, **args)

def v8_try_ng_pair(name, **kv_args):
    triggered_timeout = kv_args.pop("triggered_timeout", None)
    kv_args["properties"]["triggers"] = [name + "_ng_triggered"]
    v8_builder(defaults_try, name = name + "_ng", bucket = "try", **kv_args)
    v8_builder(
        defaults_triggered,
        name = name + "_ng_triggered",
        bucket = "try.triggered",
        execution_timeout = triggered_timeout,
    )

def v8_auto(name, recipe, cipd_package = None, cipd_version = None, execution_timeout = None, **properties):
    properties = dict(properties.items() + goma_props.items())
    executable = dict()
    executable["name"] = recipe
    if cipd_package:
        executable["cipd_package"] = cipd_package
    if cipd_version:
        executable["cipd_version"] = cipd_version
    v8_builder(
        defaults_ci,
        name = name,
        bucket = "ci",
        executable = executable,
        dimensions = {"os": "Ubuntu-16.04", "cpu": "x86-64"},
        service_account = "v8-ci-autoroll-builder@chops-service-accounts.iam.gserviceaccount.com",
        execution_timeout = execution_timeout,
        properties = properties,
    )

def fix_args(defaults, **kv_args):
    overridable_keys = [
        "executable",
        "swarming_tags",
        "service_account",
        "execution_timeout",
        "build_numbers",
        "priority",
        "caches",
    ]
    for key in overridable_keys:
        override_defaults(defaults, kv_args, key)
    mergeable_keys = ["dimensions", "properties", "executable"]
    for key in mergeable_keys:
        merge_defaults(defaults, kv_args, key)
    kv_args["execution_timeout"] = kv_args["execution_timeout"] * time.second
    kv_args["properties"] = dict(kv_args["properties"].items() +
                                 kv_args["executable"].get("properties_j", {}).items())
    kv_args["executable"] = luci.recipe(**kv_args.get("executable"))
    return kv_args

def override_defaults(defaults, args, key):
    args[key] = args.pop(key, None) or defaults.get(key, None)

def merge_defaults(defaults, args, key):
    args[key] = dict(clean_dict_items(defaults, key) + clean_dict_items(args, key))

def clean_dict_items(dictionary, key):
    return {k: v for k, v in dictionary.get(key, {}).items() if v != None}.items()

def fix_trigger(bucket, values):
    prefix_dict = {
        "ci": "",
        "ci.br.beta": "BETA ",
        "ci.br.stable": "STABLE ",
    }
    return [(prefix_dict[bucket] + v) for v in values]
