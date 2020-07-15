#!/usr/bin/env python
# Copyright 2020 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""
A collection of helper functions for transforming text proto files to
other formats.
"""

import cleanup
import dupkey_json
import jsonify
import collections

import pprint
import json

import re
import sys

UNRULY_BUILDERS =[
  'V8 Linux64 - builder',
  'V8 Linux64 - debug builder',
  'V8 Fuchsia - builder',
]

MIGRATED_BUILDERS = [
  "Auto-tag",
  "V8 lkgr finder",
  "Auto-roll - push",
  "Auto-roll - deps",
  "Auto-roll - v8 deps",
  "Auto-roll - test262",
  "Auto-roll - wasm-spec",
  "Auto-roll - release process",
]

def read_proto_file(file_name):
  with open(file_name , 'r') as f:
    proto_text = f.read()
    proto_text = cleanup.cleanup_cfg(proto_text)
    json_text = jsonify.prototext2json(proto_text)
    proto_dict = dupkey_json.loads(json_text) 
    return proto_dict


def write_starlark(cfg):
  buckets = cfg['buckets']
  mixins = to_map(cfg['builder_mixins'], 'name')
  stable_loop, stable_builders = write_stable_loop(buckets, mixins)
  trygn, try_builders = write_tryng(buckets, mixins)
  return "\n#==========\n".join([
    write_buckets(buckets),
    write_defaults(buckets, mixins),
    stable_loop,
    trygn,
    write_builders_bk(buckets, mixins, stable_builders + try_builders + MIGRATED_BUILDERS)
  ])


def to_map(lst, key):
  return dict([(item[key][0], item) for item in lst])


def write_buckets(buckets):
  return '\n'.join([
    "luci.bucket(name='%s', acls=%s_acls)" % (
      remove_prefix(bucket['name'][0], 'luci.v8.'),
      bucket['acl_sets'][0]
    ) for bucket in buckets
  ])


def remove_prefix(text, prefix):
  if text.startswith(prefix):
    return text[len(prefix):]
  return text


def write_defaults(buckets, mixins):
  return '\n'.join([
    write_defaults_values(bucket, mixins) for bucket in buckets
  ])

def write_defaults_values(bucket, mixins):
  bk_name = remove_prefix(bucket['name'][0], 'luci.v8.')
  defaults = bucket['swarming'][0]['builder_defaults'][0]
  consolidated = consolidate_defaults(defaults, mixins)
  defaults_def = """bk_defaults['%s'] = {
    'bucket':'%s',
    'executable':%s,
    'swarming_tags':%s,
    'dimensions':%s,
    'service_account':'%s',
    'execution_timeout':%s,
    'build_numbers':%s,
    'properties':%s,
    'caches':%s,
    'priority':%s,
  }"""
  return defaults_def % (
      bk_name,
      bk_name,
      write_executable(consolidated['recipe']),
      consolidated['swarming_tags'],
      consolidate_dimensions(consolidated['dimensions']),
      consolidated['service_account'][-1],
      consolidated['execution_timeout_secs'][-1],
      build_numbers_val(consolidated),
      write_properties(consolidated),
      write_caches(consolidated),
      consolidated.get('priority', [None])[-1],
    )

def write_stable_loop(buckets, mixins):
  stable_bucket = get_bucket_by_suffix(buckets, 'stable')
  stable_builders_names = [ name 
    for name in [
      builder.get('name', [None])[0]
      for builder in stable_bucket['swarming'][0]['builders'] 
    ] if name not in UNRULY_BUILDERS
  ]
  stable_builders = write_stable_builders(
    stable_bucket['swarming'][0]['builders'],
    mixins,
  )
  return (stable_builders.replace("STABLE ", ""), stable_builders_names)

def write_stable_builders(builders, mixins):
  return '\n'.join([
    write_stable_builder(
      consolidate_builder(builder, mixins)
    ) for builder in builders if builder['name'][0] not in UNRULY_BUILDERS
  ])

def write_stable_builder(builder):
  builder_def = """v8_branch_coverage_builder(
    name='%s',
    executable=%s,
    swarming_tags=%s,
    dimensions=%s,
    service_account=%s,
    execution_timeout=%s,
    build_numbers=%s,
    properties=%s,
    caches=%s,
    priority=%s,
  )"""
  return builder_def % (
      builder.get('name', [None])[0],
      write_executable(builder.get('recipe', None)),
      builder.get('swarming_tags'),
      consolidate_dimensions(builder.get('dimensions', [])),
      write_string_or_none(builder.get('service_account', [None])[-1]),
      builder.get('execution_timeout_secs', [None])[-1],
      build_numbers_val(builder),
      write_properties(builder),
      write_caches(builder),
      builder.get('priority', [None])[-1],
    )


def get_bucket_by_suffix(buckets, suffix):
  for bucket in buckets:
    if bucket['name'][0].endswith(suffix):
      return bucket


def write_tryng(buckets, mixins):
  overrides = trytriggered_builders_timeouts(buckets)
  builders = ng_builders(buckets)
  builder_name_prefixes = [
    builder.get('name', [None])[0][:-3] 
    for builder in builders
  ]
  builder_names = [
        name + '_ng' 
        for name in builder_name_prefixes
    ] + [
        name + '_ng_triggered' 
        for name in builder_name_prefixes
    ]
  try_ng = "\n".join([
    write_ng_pair(consolidate_builder(builder, mixins), overrides) for builder in builders
  ])
  return (try_ng, builder_names)

def write_ng_pair(builder, overrides):
  builder_def = """v8_try_ng_pair(
    name='%s',
    triggered_timeout=%s,
    executable=%s,
    swarming_tags=%s,
    dimensions=%s,
    service_account=%s,
    execution_timeout=%s,
    build_numbers=%s,
    properties=%s,
    caches=%s,
    priority=%s,
  )"""
  props = write_properties(builder)
  props.pop('triggers', None)
  return builder_def % (
    builder.get('name', [None])[0][:-3],
    overrides.get(builder.get('name', [None])[0][:-3]),
    write_executable(builder.get('recipe', None)),
    builder.get('swarming_tags'),
    consolidate_dimensions(builder.get('dimensions', [])),
    write_string_or_none(builder.get('service_account', [None])[-1]),
    builder.get('execution_timeout_secs', [None])[-1],
    build_numbers_val(builder),
    props,
    write_caches(builder),
    builder.get('priority', [None])[-1],
  )

def trytriggered_builders_timeouts(buckets):
  result = dict()
  triggered_bucket = get_bucket_by_suffix(buckets, 'triggered')
  for builder in triggered_bucket['swarming'][0]['builders']:
    if builder['name'][0].endswith('_ng_triggered'):
      if 'execution_timeout_secs' in builder:
        result[builder['name'][0][:-13]] = builder['execution_timeout_secs'][0]
  return result

def ng_builders(buckets):
  result = []
  triggered_bucket = get_bucket_by_suffix(buckets, 'try')
  for builder in triggered_bucket['swarming'][0]['builders']:
    builder_name = builder['name'][0]
    if builder_name.endswith('_ng') and builder_name[:-3] not in UNRULY_BUILDERS:
      result.append(builder)
  return result


def write_builders_bk(buckets, mixins, builder_exceptions):
  return '\n'.join([
    write_builders(
      remove_prefix(bucket['name'][0], 'luci.v8.'),
      bucket['swarming'][0]['builders'],
      bucket['swarming'][0]['builder_defaults'][0],
      mixins,
      builder_exceptions
    ) for bucket in buckets
  ])


def write_builders(bk_name, builders, defaults, mixins, builder_exceptions):
  return '\n'.join([
    write_builder(
      bk_name,
      consolidate_builder(builder, mixins)
    ) for builder in builders if builder.get('name', [None])[0] not in builder_exceptions
  ])


def consolidate_builder(builder, mixins):
  builder_props = consolidate_mixins(builder, mixins) + builder.items()
  consolidated = duplicate_key_dict_builder(builder_props)
  return consolidated


def consolidate_mixins(referer, mixins):
  consolidated_list = []
  for ref in referer.pop('mixins', []):
    mixin_copy = mixins[ref].copy()
    inner_list = consolidate_mixins(mixin_copy, mixins)
    del mixin_copy['name']
    consolidated_list = consolidated_list + inner_list + mixin_copy.items()
  return consolidated_list


def duplicate_key_dict_builder(lst):
  res = dict()
  for k,v in lst:
    if k in res:
      res[k] = res[k] + v
    else:
      res[k] = v
  return res


def write_builder(bk_name, builder):
  builder_def = """v8_builder( bk_defaults['%s'], 
    name='%s',
    bucket='%s',
    executable=%s,
    swarming_tags=%s,
    dimensions=%s,
    service_account=%s,
    execution_timeout=%s,
    build_numbers=%s,
    properties=%s,
    caches=%s,
    priority=%s,
  )"""
  return builder_def % (
      bk_name,
      builder.get('name', [None])[0],
      bk_name,
      write_executable(builder.get('recipe', None)),
      builder.get('swarming_tags'),
      consolidate_dimensions(builder.get('dimensions', [])),
      write_string_or_none(builder.get('service_account', [None])[-1]),
      builder.get('execution_timeout_secs', [None])[-1],
      build_numbers_val(builder),
      write_properties(builder),
      write_caches(builder),
      builder.get('priority', [None])[-1],
    )


def consolidate_defaults(defaults, mixins):
  default_props = defaults.items() + consolidate_mixins(defaults.copy(), mixins)
  consolidated = duplicate_key_dict_builder(default_props)
  return consolidated


def consolidate_dimensions(dims):
  dim_dict = dict()
  for item in dims:
    splited = item.split(":", 1)
    dim_dict[splited[0]] = splited[1]
  return dim_dict



def write_executable(recipe):
  if not recipe:
    return "{}"
  recipe = consolidate_recipe(recipe)
  return "{'name':%s, 'cipd_package':%s, 'cipd_version':%s,}" % (
      write_string_or_none(recipe.get('name',[None])[-1]),
      write_string_or_none(recipe.get('cipd_package',[None])[-1]),
      write_string_or_none(recipe.get('cipd_version',[None])[-1]),
  )

def write_string_or_none(val):
  if not val:
    return None
  return "'%s'" % val

def consolidate_recipe(recipe):
  as_list = []
  for r in recipe:
    as_list.extend(r.items())
  return duplicate_key_dict_builder(as_list)

def build_numbers_val(builder):
  bn = builder.get('build_numbers', [None])[-1]
  if bn:
    return bn == 'YES'
  return None

def write_properties(builder):
  props = dict()
  recipe = consolidate_recipe(builder.get('recipe',[]))
  if 'properties' in recipe:
    add_props(props, recipe['properties'])
  if 'properties_j' in recipe:
    add_props(props, recipe['properties_j'])
  return props

def add_props(p_dict, p_list):
  for item in p_list:
    if type(item) is str:
      splited = item.split(":", 1)
      p_dict[splited[0]] = flatten_value(splited[1])
    elif type(item) is dict:
      for k,v in item.items():
        p_dict[k] = flatten_value(v)
    else:
      print("UNTREATED PROPERTY TYPE")

def flatten_value(value):
  if type(value) is dict:
    res = dict()
    for k, v in value.items():
      res[k] = flatten_value(v)
    return res
  elif type(value) is list and len(value) == 1:
    return flatten_value(value[0])
  elif value == "true":
    return True
  elif value == "false":
    return False
  elif type(value) is str and value.isdigit():
    return int(value)
  else:
    return value

def write_caches(builder):
  if 'caches' in builder:
    caches = builder['caches']
    return "[\n      %s\n    ]" % (
      "\n".join([
        """swarming.cache(
          path='%s',
          name='%s',
          wait_for_warm_cache=%s,
          )""" % (
          cache['path'][-1],
          cache['name'][-1],
          None,#cache.get('wait_for_warm_cache_secs', [None])[-1]
        ) for cache in caches
      ])
    )
  return None


def minor_text_adjustments(starlark):
  jsonprop_matcher = re.compile(r"': '([\[\{].*?[\]\}])'")
  starlark = re.sub(jsonprop_matcher, r"': \1", starlark)

  spuriousparam_matcher = re.compile(r"\s*\S*=None,\n", re.MULTILINE or re.DOTALL)
  starlark = re.sub(spuriousparam_matcher, "\n", starlark)

  spuriousdicitem_matcher =  re.compile(r"'\S+?':None,", re.MULTILINE or re.DOTALL)
  starlark = re.sub(spuriousdicitem_matcher, "", starlark)

  spuriousemptydict_matcher =  re.compile(r"\s*\S*=\{\s*\},\n", re.MULTILINE or re.DOTALL)
  starlark = re.sub(spuriousemptydict_matcher, "\n", starlark)
  
  return starlark

def print_dict(d):
  pp = pprint.PrettyPrinter(indent=2, depth=4)
  pp.pprint(d)

def read_file(name):
  with open(name, "r") as f:
    return f.read()

if __name__ == '__main__':
  bucket_file = 'cr-buildbucket.cfg'
  cfg = read_proto_file(bucket_file)
  starlark = write_starlark(cfg)
  starlark = minor_text_adjustments(starlark)
  with open('buckets.star', "w") as f:
    f.write(read_file("buckets_header.star"))
    f.write("\n")
    f.write(starlark)
    f.write("\n")
    f.write(read_file("buckets_footer.star"))
  import os
  os.system('lucicfg fmt')
  os.system('lucicfg generate main.star')
  os.system('mkdir -p out')
  os.system('lucicfg semanticdiff --output-dir out main.star %s > out/diff.txt' % bucket_file)
  os.system('wc -l out/diff.txt')
