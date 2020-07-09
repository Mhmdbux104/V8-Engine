#!/usr/bin/env python
# Copyright 2020 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""
A collection of helper functions for transforming text proto files to
other formats.
"""
import collections

import pprint
import json
  
import re
import sys

MULTILINE_PLACEHOLDER = "MULTILINE_PLACEHOLDER"

block_matcher = re.compile(r"^([\w]+?) \{\n(.*)$", re.DOTALL)
props_regexp = r"^([\w]+)\: \"?(.*?)\"?$"
props_matcher = re.compile(props_regexp)
multiline_value_matcher = re.compile(r"<<END\n(.+?)\n\s*END\n", re.DOTALL)
count_ = 0

def prototext2dict(proto_text):
  proto_text = cleanup_cfg(proto_text)
  
  json_text = json_format(proto_text).replace(",\n\n},\n", "}")
  #with open('out/clean.json', 'w') as f:
  #  f.write(json_text)
  
  proto_dict = json.JSONDecoder(object_pairs_hook=parse_object_pairs).decode(json_text)

  #with open('out/clean.py', 'w') as f:
  #  f.write(str(proto_dict))
  
  return proto_dict


def parse_object_pairs(pairs):
  from collections import defaultdict
  res = defaultdict(list)
  for k, v in pairs:
    k = to_str(k)
    v = to_str(v)
    res[k].append(v)
  return dict(res)

def to_str(s):
  if type(s) == unicode:
    return str(s)
  return s

def cleanup_cfg(proto_text):
  comment_matcher = re.compile(r"^(.*?)#.*$", re.M)
  proto_text = re.sub(comment_matcher, r"\1", proto_text)
  
  onelineblock_matcher = re.compile(r"(\n *)(\S* \{) (\S*: \S*) (\})", re.DOTALL)
  proto_text = re.sub(onelineblock_matcher, r"\1\2\1  \3\1\4", proto_text)
  
  proto_text = re.sub(multiline_value_matcher, reformat_multiline_value, proto_text)
  with open('out/clean.cfg', 'w') as f:
    f.write(proto_text)
  return proto_text

def reformat_multiline_value(match):
  splited = match.group(1).split(":", 1)
  json_text = '{ "%s": %s}' % (splited[0].strip(),splited[1])
  return json.dumps(json.loads(json_text))+"\n"


def json_format(proto_text):
  proto_text = fix_properties(proto_text)
  proto_text = fix_blocks(proto_text)
  return "{\n%s\n},\n" % (proto_text) 

def fix_properties(proto_text):
  pps_matcher1 = re.compile(r"([\w]+): (\{.*?\})\n", re.DOTALL)
  proto_text = re.sub(pps_matcher1, prop_fix1, proto_text)

  pps_matcher2 = re.compile(r"([\w]+): (\".*?\")\n", re.DOTALL)
  proto_text = re.sub(pps_matcher2, prop_fix1, proto_text)

  pps_matcher3 = re.compile(r"([\w]+): (.*?)\n", re.DOTALL)
  return re.sub(pps_matcher3, prop_fix2, proto_text)

def prop_fix1(match):
  prop_name = match.group(1)
  prop_value = match.group(2)
  return '"%s": %s,\n' % (prop_name.strip(), prop_value.strip())


def prop_fix2(match):
  prop_name = match.group(1)
  prop_value = match.group(2)
  return '"%s": "%s",\n' % (prop_name.strip(), prop_value.strip())


def fix_blocks(proto_text):
  fullblock_matcher = re.compile(r"([\w]+) \{\n(.*?)\n\}\n", re.DOTALL | re.MULTILINE)
  proto_text = re.sub(fullblock_matcher, block_fix, proto_text)
  return proto_text

def block_fix(match):
  prop_name = match.group(1)
  prop_value = match.group(2)
  prop_value = allign_to_left(prop_value) + "\n"
  prop_value = json_format(prop_value)
  prop_value = re.sub(r",[\s\n]*\}", "}", prop_value, flags=re.DOTALL|re.MULTILINE)
  return '"%s": %s' % (prop_name, prop_value)

def allign_to_left(text):
  return re.sub(r"^  ", "", text, flags=re.MULTILINE)

def remove_prop_lines(text):
  return re.sub(props_regexp, "", text, flags=re.MULTILINE).strip()

def print_dict(d):
  pp = pprint.PrettyPrinter(indent=2, depth=3)
  pp.pprint(d)

def read_proto_file(file_name):
  with open(file_name , 'r') as f:
    cfg_dict = prototext2dict(f.read())
    return cfg_dict


def emit_config(file_name):
  cfg = read_proto_file(file_name)
  buckets = cfg['buckets']
  mixins = to_map(cfg['builder_mixins'], 'name')
  return emit_buckets(buckets) + '\n' + emit_builders_bk(buckets, mixins)

def to_map(lst, key):
  return dict([(item[key][0], item) for item in lst])



def emit_buckets(buckets):
  return '\n'.join([
    "luci.bucket(name='%s', acls=%s_acls)" % (
      remove_prefix(bucket['name'][0], 'luci.v8.'),
      bucket['acl_sets'][0]
    ) for bucket in buckets
  ])

def emit_builders_bk(buckets, mixins):
  return '\n'.join([
    emit_builders(
      remove_prefix(bucket['name'][0], 'luci.v8.'),
      bucket['swarming'][0]['builders'],
      bucket['swarming'][0]['builder_defaults'][0],
      mixins
    ) for bucket in buckets
  ]) 

def emit_builders(bk_name, builders, defaults, mixins):
  return '\n'.join([
    emit_builder(
      bk_name,
      consolidate_builder(builder, defaults, mixins)
    ) for builder in builders
  ])

def emit_builder(bk_name, builder):
  builder_def = """luci.builder( name='%s',
    bucket='%s',
    executable=%s,
    swarming_tags=%s,
    dimensions=%s,
    service_account='%s',
    execution_timeout=time.second * %s,
    build_numbers=%s,
    properties=%s,
    caches=%s,
  )"""
  #if len(builder['execution_timeout_secs']) > 1:
  #  print_dict(builder)
  #print_dict(builder['dimensions'])
  return builder_def % (
      builder['name'][0],
      bk_name,
      emit_executable(builder['recipe']),
      builder['swarming_tags'],
      consolidate_dimensions(builder['dimensions']),
      builder['service_account'][-1],
      builder['execution_timeout_secs'][-1],
      build_numbers_val(builder),
      emit_properties(builder),
      emit_caches(builder),
    )

def consolidate_dimensions(dims):
  dim_dict = dict()
  for item in dims:
    splited = item.split(":", 1)
    dim_dict[splited[0]] = splited[1]
  return dim_dict

def consolidate_builder(builder, defaults, mixins):
  defaults_list = list(defaults.items())
  builder_props = defaults_list + consolidate_mixins(builder, mixins) + builder.items()
  consolidated = duplicate_key_dict_builder(builder_props)
  return consolidated

def consolidate_mixins(referer, mixins):
  if 'mixins' not in referer:
    return []
  consolidated_list = []
  for ref in referer['mixins']:
    mixin_copy = dict(mixins[ref])
    inner_list = consolidate_mixins(mixin_copy, mixins)
    del mixin_copy['name']
    consolidated_list = consolidated_list + inner_list + mixin_copy.items()
  del referer['mixins']
  return consolidated_list
  
def duplicate_key_dict_builder(lst):
  res = dict()
  for k,v in lst:
    if k in res:
      res[k] = res[k] + v
    else:
      res[k] = v
  return res 

def emit_executable(recipe):
  recipe = consolidate_recipe(recipe)
  return "luci.recipe(name='%s',\n    cipd_package='%s',\n    cipd_version='%s')" % (
      recipe['name'][-1],
      recipe['cipd_package'][-1],
      recipe['cipd_version'][-1],
  )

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

def emit_properties(builder):
  props = dict()
  recipe = consolidate_recipe(builder['recipe'])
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

def emit_caches(builder):
  if 'caches' in builder:
    caches = builder['caches']
    #print_dict(caches)
    return "[\n      %s\n    ]" % (
      "\n".join([
        "swarming.cache(path='%s', name='%s', wait_for_warm_cache=%s)" % (
          cache['path'][-1],
          cache['name'][-1],
          None,#cache.get('wait_for_warm_cache_secs', [None])[-1]
        ) for cache in caches
      ])
    )    
  return None 

  

def remove_prefix(text, prefix):
  if text.startswith(prefix):
    return text[len(prefix):]
  return text 

def process_mixins(cfg):
  mixins = collections.OrderedDict()
  if not 'builder_mixins' in cfg:
    return mixins
  for m in cfg['builder_mixins']:
    name = m['name'][0]
    del m['name']
    mixins[name] = collections.OrderedDict(m)
  collapse_mixins(mixins)
  return mixins

def collapse_mixins(mixins):
  for name, mix in mixins.items():
    if 'mixins' in mix:
      refs = [mixins[n] for n in mix['mixins']]
      del mix['mixins']
      merge_dicts(mix, refs)

def merge_dict(d_dest, d_src):
  for key, value in d_src.items():
    d_dest.setdefault(key, []).extend(value)

def merge_dicts(d_dest, dict_list):
  for d in dict_list:
    merge_dict(d_dest, d)

def process_builders(cfg):
  buckets = collections.OrderedDict()
  for bk in cfg['buckets']:
    bucket_name = bk['name'][0]
    builders = collections.OrderedDict()
    bucket = collections.OrderedDict()
    buckets[bucket_name] = bucket
    bucket['builders'] = builders
    bucket['acls']=bk['acl_sets'][0]
    if not 'swarming' in bk:
      continue
    defaults = bk['swarming'][0]['builder_defaults'][0]
    for builder in bk['swarming'][0]['builders']:
      name = builder['name'][0]
      builder['name'] = name
      builders[name] = collections.OrderedDict(builder)
      builders[name]['bucket'] = bucket_name
      merge_dict(builders[name], collections.OrderedDict(defaults))
      remove_defaults(builders[name])
  return buckets

def remove_defaults(builder):
  for field in ['execution_timeout_secs', 'build_numbers']:
    if builder.get(field):
      builder[field] = [builder[field][0]]

def collapse_builder_mixins(buckets, mixins):
  for bk in buckets.values():
    for builder in bk['builders'].values():
      if 'mixins' in builder:
        refs = [mixins[n] for n in builder['mixins']]
        merge_dicts(builder, refs)
        del builder['mixins']

def collapse_builder_recipe_props(buckets):
  for bk in buckets.values():
    for builder in bk['builders'].values():
      if 'recipe' in builder:
        collapsed = collections.OrderedDict()
        merge_dicts(collapsed, builder['recipe'])
        expand_recipe_props(collapsed)
        builder['recipe'] = collapsed

def expand_recipe_props(recipe):
  all_props = dict()
  if 'properties' in recipe:
    if isinstance(recipe['properties'], dict):
      all_props = recipe['properties']
    else:
      all_props = strlist2dict(recipe['properties'])
  if 'properties_j' in recipe:
    pjs = []
    for pj in recipe['properties_j']:
      splited = str2prop(pj)
      import json, ast
      val = json.loads("%s" % splited[1].decode('unicode-escape'))
      pjs.append((splited[0], json.dumps(val)))
    all_props = dict(
      all_props.items() + pjs
    )
  recipe['properties'] = all_props

def strlist2dict(strlist):
  return dict([
      str2prop(p) for p in strlist
  ])

def str2prop(s):
  splited = s.split(':', 1)
  return (splited[0].strip(), splited[1])

if __name__ == '__main__':
  bucket_file = 'cr-buildbucket.cfg'
  starlark = emit_config(bucket_file)
  jsontrue_matcher = re.compile(r"(': '[\[\{].*?\": )true(.*?[\]\}]')")
  starlark = re.sub(jsontrue_matcher, r"\1True\2", starlark)

  jsonprop_matcher = re.compile(r"': '([\[\{].*?[\]\}])'")
  starlark = re.sub(jsonprop_matcher, r"': \1", starlark)

  trueprop_matcher = re.compile(r"': 'true',")
  starlark = re.sub(jsonprop_matcher, "': True,", starlark)

  starlark = starlark.replace(
    "'$build/goma': [{'server_host': ['goma.chromium.org'], 'rpc_extra_params': ['?prod']}]",
    "'$build/goma': {'server_host': 'goma.chromium.org', 'rpc_extra_params': '?prod'}")

 
  with open('buckets.star', "w") as f:
    f.write("load('//lib.star', 'waterfall_acls', 'tryserver_acls')\n")
    f.write(starlark)
  import os
  os.system('lucicfg generate main.star')
  os.system('mkdir -p out')
  os.system('lucicfg semanticdiff --output-dir out main.star %s > out/diff.txt' % bucket_file)
  os.system('wc -l out/diff.txt')
  