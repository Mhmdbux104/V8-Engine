#!/usr/bin/env python
# Copyright 2020 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

"""
A collection of helper functions for transforming text proto files to
other formats.
"""

import prototext
import cfg_handlers
import pprint
import json

import re
import sys

COMMON_BUILDER_BODY = """    executable=%s,
    swarming_tags=%s,
    dimensions=%s,
    service_account=%s,
    execution_timeout=%s,
    build_numbers=%s,
    properties=%s,
    caches=%s,
    priority=%s,
  )"""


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
class StarlarkGenerator:
  def __init__(self, bb_cfg, sch_cfg):
    self.bb_cfg = cfg_handlers.BuildBucketCfg(bb_cfg)
    self.sc_cfg = cfg_handlers.SchedulerCfg(sch_cfg)
    self.migrated = set(MIGRATED_BUILDERS)
    
  def generate(self):
    stable_loop = self.write_stable_loop()
    tryng = self.write_tryng()
    return "\n#==========\n".join([
      self.write_buckets(),
      stable_loop,
      tryng,
      self.write_builders4buckets()
    ])


  def write_buckets(self):
    return '\n'.join([
      "luci.bucket(name='%s', acls=%s_acls)" % (
        bucket['name'][0][8:],
        bucket['acl_sets'][0]
      ) for bucket in self.bb_cfg.buckets()
    ])

  def write_stable_loop(self):
    stable_builders = self.write_stable_builders(
      self.bb_cfg.stable_builders()
    )
    self.migrated.update([
      self.bb_cfg.builder_name(builder) 
      for builder in self.bb_cfg.stable_builders()
    ])
    return stable_builders.replace("STABLE ", "")

  def write_stable_builders(self, builders):
    return '\n'.join([
      self.write_stable_builder(
        self.bb_cfg.consolidate_builder(builder)
      ) for builder in builders if self.bb_cfg.builder_name(builder)
    ])

  def write_tryng(self):
    overrides = self.bb_cfg.trytriggered_builders_timeouts()
    builders = self.bb_cfg.ng_builders()
    builder_name_prefixes = [
      self.bb_cfg.builder_name(builder)[:-3] 
      for builder in builders
    ]
    builder_names = []
    for name in builder_name_prefixes:
      builder_names.append(name + '_ng')
      builder_names.append(name + '_ng_triggered')
    try_ng = "\n".join([
      self.write_ng_pair(self.bb_cfg.consolidate_builder(builder), overrides) 
      for builder in builders
    ])
    self.migrated.update(builder_names)    
    return try_ng

  def write_ng_pair(self, builder, overrides):
    props = self.bb_cfg.properties(builder)
    props.pop('triggers', None)
    header = """v8_try_ng_pair( name='%s',
      triggered_timeout=%s,""" % (
        self.bb_cfg.builder_name(builder)[:-3],
        overrides.get(self.bb_cfg.builder_name(builder)[:-3]),
      )
    return header + self.common_builder_body(builder, props)


  def write_stable_builder(self, builder):
    props = self.bb_cfg.properties(builder)
    header = """v8_branch_coverage_builder( name='%s',"""  %  self.bb_cfg.builder_name(builder)
    return header + self.common_builder_body(builder, props)


  def write_builder(self, bk_name, builder):
    props = self.bb_cfg.properties(builder)
    header = """v8_builder( name='%s',
      bucket='%s',""" % (
        self.bb_cfg.builder_name(builder),
        bk_name,
      )
    return header + self.common_builder_body(builder, props)


  def common_builder_body(self, builder, props):
    dimensnsions = self.bb_cfg.dimensions(builder)
    caches = self.write_caches(builder)
    if dimensnsions.get('host_class','') == 'multibot':
      caches = None
    return COMMON_BUILDER_BODY % (
      self.write_executable(builder.get('recipe', None)),
      builder.get('swarming_tags'),
      dimensnsions,
      self.write_string_or_none(builder.get('service_account', [None])[-1]),
      builder.get('execution_timeout_secs', [None])[-1],
      self.build_numbers_val(builder),
      props,
      caches,
      builder.get('priority', [None])[-1],
    )


  def write_builders4buckets(self):
    return '\n'.join([
      self.write_builders(
        bucket['name'][0][8:],
        self.bb_cfg.builders(bucket),
      ) for bucket in self.bb_cfg.buckets()
    ])


  def write_builders(self, bk_name, builders):
    return '\n'.join([
      self.write_builder(
        bk_name,
        self.bb_cfg.consolidate_builder(builder)
      ) for builder in builders if self.bb_cfg.builder_name(builder) not in self.migrated
    ])


  def write_executable(self, recipe):
    recipe = self.bb_cfg.consolidate_recipe(recipe)
    return "{'name':%s, 'cipd_package':%s, 'cipd_version':%s,}" % (
        self.write_string_or_none(self.bb_cfg.recipe_name(recipe)),
        self.write_string_or_none(self.bb_cfg.cipd_package(recipe)),
        self.write_string_or_none(self.bb_cfg.cipd_version(recipe)),
    )

  def write_string_or_none(self, val):
    if not val:
      return None
    return "'%s'" % val

  def build_numbers_val(self, builder):
    bn = builder.get('build_numbers', [None])[-1]
    if bn:
      return bn == 'YES'
    return None

  

  def write_caches(self, builder):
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

  spuriousparam_matcher = re.compile(r"\s*\S*=None,", re.MULTILINE)
  starlark = re.sub(spuriousparam_matcher, "", starlark)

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
  import os
  os.system('rm -rf out')
  os.system('mkdir -p out')
  bbucket_cfg = prototext.prototext2dict('cr-buildbucket.cfg')
  scheduler_cfg = prototext.prototext2dict('luci-scheduler.cfg')
  starlark = StarlarkGenerator(bbucket_cfg, scheduler_cfg).generate()
  starlark = minor_text_adjustments(starlark)
  with open('buckets.star', "w") as f:
    f.write(read_file("tools/buckets_header.star"))
    f.write("\n")
    f.write(starlark)
    f.write("\n")
    f.write(read_file("tools/buckets_footer.star"))
  os.system('lucicfg fmt')
  os.system('lucicfg generate main.star')
  os.system('lucicfg semanticdiff --output-dir out main.star cr-buildbucket.cfg > out/diff.txt')
  os.system('wc -l out/diff.txt')
