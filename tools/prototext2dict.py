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
import re
import sys

MULTILINE_PLACEHOLDER = "MULTILINE_PLACEHOLDER"

block_matcher = re.compile(r"^([\w]+?) \{\n(.*)$", re.DOTALL)
props_regexp = r"^([\w]+)\: \"?(.*?)\"?$"
props_matcher = re.compile(props_regexp)
multiline_value_matcher = re.compile(r"<<END\n(.+?)\n\s*END\n", re.DOTALL)
onelineblock_matcher = re.compile(r"(\n *)(\S* \{) (\S*: \S*) (\})", re.DOTALL)

def prototext2dict(proto_text):
  proto_text = re.sub(onelineblock_matcher, r"\1\2\1  \3\1\4", proto_text)
  multiline_values = []
  for match in multiline_value_matcher.finditer(proto_text):
    multiline_values.append(match.group(1))
  proto_text = re.sub(multiline_value_matcher, MULTILINE_PLACEHOLDER+"\n", proto_text)
  return _prototext2dict(proto_text, multiline_values)

def _prototext2dict(proto_text, multiline_values):
  proto_text = remove_comments(proto_text)
  props = extract_props(proto_text, multiline_values)
  proto_text = remove_prop_lines(proto_text)
  for block in split_by_eoblock(proto_text):
    match = block_matcher.match(block.strip())
    if match:
      block_name = match.group(1)
      block_text = allign_to_left(match.group(2))
      block_props = _prototext2dict(block_text, multiline_values)
      collect_multi_value(props, block_name, block_props)
  return props

def extract_props(proto_text, multiline_values):
  props = collections.OrderedDict()
  for l in proto_text.splitlines():
    match = props_matcher.match(l)
    if match:
      key = match.group(1)
      value = match.group(2)
      if value == MULTILINE_PLACEHOLDER:
        value = multiline_values.pop(0)
      collect_multi_value(props, key, value)
  return props

def collect_multi_value(_dict, key, value):
  _dict.setdefault(key, []).append(value)

def split_by_eoblock(text):
  r= re.split(r'^}\n', text.strip(), flags=re.MULTILINE)
  return r

def allign_to_left(text):
  return re.sub(r"^  ", "", text, flags=re.MULTILINE)

def remove_prop_lines(text):
  return re.sub(props_regexp, "", text, flags=re.MULTILINE).strip()

def remove_comments(text):
  return re.sub(r"^#.*$", "", text, flags=re.MULTILINE).strip()

def print_dict(d):
  pp = pprint.PrettyPrinter(indent=2)
  pp.pprint(d)

def read_proto_file(file_name):
  with open(file_name , 'r') as f:
    cfg_dict = prototext2dict(f.read())
    return cfg_dict






def emit_config(file_name):
  cfg = read_proto_file(file_name)
  mixins = process_mixins(cfg)
  #print_dict(cfg)
  buckets = process_builders(cfg)
  collapse_builder_mixins(buckets, mixins)
  collapse_builder_recipe_props(buckets)
  return emit_buckets(buckets) + '\n' + emit_builders_bk(buckets)




def emit_buckets(buckets):
  return '\n'.join([
    "luci.bucket(name='%s', acls=%s_acls)" % (
      remove_prefix(name, 'luci.v8.'),
      bucket['acls']
    ) 
    for name, bucket in buckets.items()]) 

def emit_builders_bk(buckets):
  return '\n'.join([
    emit_builders(remove_prefix(bk_name, 'luci.v8.'), bucket['builders'])
    for bk_name, bucket in buckets.items()]) 

def emit_builders(bk_name, builders):
  builder_def = """luci.builder(name='%s',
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
  
  return '\n'.join([builder_def % (
      name,
      bk_name,
      emit_executable(builder['recipe']),
      builder['swarming_tags'],
      strlist2dict(builder['dimensions']),
      builder['service_account'][-1],
      builder['execution_timeout_secs'][-1].split('#')[0],
      build_numbers_val(builder),
      emit_properties(builder),
      emit_caches(builder),
    ) 
    for name, builder in builders.items()
  ]) 

def emit_executable(recipe):
  return "luci.recipe(name='%s',\n    cipd_package='%s',\n    cipd_version='%s')" % (
      recipe['name'][-1],
      recipe['cipd_package'][0],
      recipe['cipd_version'][0],
  )

def build_numbers_val(builder):
  bn = builder.get('build_numbers', [None])[-1]
  if bn:
    return bn == 'YES'
  return None

def emit_properties(builder):
  props = dict()
  if 'properties' in builder:
    props = builder['properties']
  if 'properties' in builder['recipe']:
    props = dict(props.items() + builder['recipe']['properties'].items())
  return props

def emit_caches(builder):
  if 'caches' in builder:
    caches = builder['caches']
    return "[\n    %s\n  ]" % (
      "\n".join([
        "swarming.cache(path='%s', name='%s', wait_for_warm_cache=%s)" % (
          cache['path'][0],
          cache['name'][0],
          None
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
  with open('buckets.star', "w") as f:
    f.write("load('//lib.star', 'waterfall_acls', 'tryserver_acls')\n")
    f.write(starlark)
  import os
  os.system('lucicfg generate main.star')
  os.system('lucicfg semanticdiff main.star %s' % bucket_file)