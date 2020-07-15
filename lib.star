waterfall_acls = [
    acl.entry(
            roles=acl.BUILDBUCKET_TRIGGERER,
            users=[
              'luci-scheduler@appspot.gserviceaccount.com',
              'v8-ci-builder@chops-service-accounts.iam.gserviceaccount.com',
            ],
            groups=['service-account-v8-bot']
        ),
]

tryserver_acls = [
    acl.entry(
            roles=acl.BUILDBUCKET_TRIGGERER,
            users=[
              'luci-scheduler@appspot.gserviceaccount.com',
            ],
            groups=[
              'service-account-cq',
              'project-v8-tryjob-access',
              'service-account-v8-bot',
            ]
        ),
]

def v8_builder(defaults, **kv_args):
  kv_args = fix_args(defaults, **kv_args)
  luci.builder(**kv_args)

def fix_args(defaults, **kv_args):
  overridable_keys = ['executable', 'swarming_tags', 'service_account', 
      'execution_timeout', 'build_numbers', 'priority', 'caches']
  for key in overridable_keys:
    override_defaults(defaults, kv_args, key)
  mergeable_keys = ['dimensions', 'properties', 'executable']
  for key in mergeable_keys:
    merge_defaults(defaults, kv_args, key)
  kv_args['execution_timeout'] = kv_args['execution_timeout'] * time.second
  kv_args['properties'] = dict( kv_args['properties'].items() + 
    kv_args['executable'].get('properties_j', {}).items())
  kv_args['executable'] = luci.recipe(**kv_args.get('executable'))
  return kv_args

def override_defaults(defaults, args, key):
  args[key] = args.pop(key, None) or defaults.get(key, None)

def merge_defaults(defaults, args, key):
  args[key] = dict( clean_dict_items(defaults,key) + clean_dict_items(args, key))

def clean_dict_items(dictionary, key):
  return {k: v for k, v in dictionary.get(key, {}).items() if v != None}.items()


def v8_stable_builder(defaults, **kv_args):
  kv_args = fix_args(defaults, **kv_args)
  if kv_args['bucket'] != 'ci':
    kv_args['dimensions']['pool'] = 'luci.v8.ci'
  if 'triggers' in kv_args['properties']:
    kv_args['properties']['triggers'] = fix_trigger(
      kv_args['bucket'], 
      kv_args['properties']['triggers']
    )
  luci.builder(**kv_args)

def fix_trigger(bucket, values):
  prefix_dict = {
    "ci": "",
    "ci.br.beta": "BETA ",
    "ci.br.stable": "STABLE ",
  }
  return [ (prefix_dict[bucket] + v) for v in values]
    
