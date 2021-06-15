# Copyright 2021 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

load("@bazel_tools//tools/build_defs/repo:http.bzl", "http_archive")

DEPS = dict(
    com_google_googletest = dict(
        project_name = "Google Test",
        project_desc = "Google's C++ test framework",
        project_url = "https://github.com/google/googletest",
        version = "a4ab0abb93620ce26efad9de9296b73b16e88588",
        sha256 = "7897bfaa5ad39a479177cfb5c3ce010184dbaee22a7c3727b212282871918751",
        strip_prefix = "googletest-{version}",
        urls = ["https://github.com/google/googletest/archive/{version}.tar.gz"],
        release_date = "2020-09-10",
    ),
)

def _format_version(s, version):
    return s.format(version = version,
        dash_version = version.replace(".", "-"),
        underscore_version = version.replace(".", "_")
    )

def _patch_version(dep):
    if "version" in dep:
        mutable = dict(dep)
        version = dep["version"]
        if "strip_prefix" in dep:
            mutable["strip_prefix"] = _format_version(dep["strip_prefix"], version)
        mutable["urls"] = [_format_version(url, version) for url in dep["urls"]]
        return mutable
    return dep

def v8_http_archive(name):
    dep = _patch_version(DEPS[name])
    http_archive(
      name = name,
      urls = dep["urls"],
      sha256 = dep["sha256"],
      strip_prefix = dep.get("strip_prefix", ""),
    )

def _com_google_googletest():
    v8_http_archive("com_google_googletest")
    native.bind(
        name = "googletest",
        actual = "@com_google_googletest//:gtest",
    )

def load_deps():
    _com_google_googletest()
