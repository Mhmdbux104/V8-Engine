# Copyright 2021 the V8 project authors. All rights reserved.
# Use of this source code is governed by a BSD-style license that can be
# found in the LICENSE file.

FlagInfo = provider(fields = ["value"])

def _options_impl(ctx):
    return FlagInfo(value = ctx.build_setting_value)

_create_option_flag = rule(
    implementation = _options_impl,
    build_setting = config.bool(flag = True),
)

_create_option_string = rule(
    implementation = _options_impl,
    build_setting = config.string(flag = True),
)

_create_option_int = rule(
    implementation = _options_impl,
    build_setting = config.int(flag = True),
)

def v8_flag(name, default = False):
    _create_option_flag(name = name, build_setting_default = default)
    native.config_setting(name = "is_" + name, flag_values = {name: "True"})

def v8_string(name, default = ""):
    _create_option_string(name = name, build_setting_default = default)

def v8_int(name, default = 0):
    _create_option_int(name = name, build_setting_default = default)

def _custom_config_impl(ctx):
    defs = []
    defs.append("V8_TYPED_ARRAY_MAX_SIZE_IN_HEAP=" + str(ctx.attr._v8_typed_array_max_size_in_heap[FlagInfo].value))
    context = cc_common.create_compilation_context(defines = depset(defs))
    return [CcInfo(compilation_context = context)]

v8_custom_config = rule(
    implementation = _custom_config_impl,
    attrs = {
        "_v8_typed_array_max_size_in_heap": attr.label(default = "//:v8_typed_array_max_size_in_heap"),
    }
)

def _config_impl(ctx):
    hdrs = []

    # Add headers
    for h in ctx.attr.hdrs:
        hdrs += h[DefaultInfo].files.to_list()
    defs = []

    # Add conditional_defines
    for f, d in ctx.attr.conditional_defines.items():
        if f[FlagInfo].value:
            defs.append(d)

    # Add defines
    for d in ctx.attr.defines:
        defs.append(d)
    context = cc_common.create_compilation_context(
        defines = depset(
            defs,
            transitive = [dep[CcInfo].compilation_context.defines for dep in ctx.attr.deps],
        ),
        headers = depset(
            hdrs,
            transitive = [dep[CcInfo].compilation_context.headers for dep in ctx.attr.deps],
        ),
    )
    return [CcInfo(compilation_context = context)]

v8_config = rule(
    implementation = _config_impl,
    attrs = {
        "conditional_defines": attr.label_keyed_string_dict(),
        "defines": attr.string_list(),
        "deps": attr.label_list(),
        "hdrs": attr.label_list(allow_files = True),
    },
)

def _default_args(configs):
    return struct(
        # deps = configs + ["//:toolchain", "//:features", "//:default"],
        deps = configs,
        copts = [
            # Copied from x64.relase whem building with GN
            # Not sure if it is needed.
            "-DUSE_UDEV",
            "-DUSE_AURA=1",
            "-DUSE_GLIB=1",
            "-DUSE_NSS_CERTS=1",
            "-DUSE_OZONE=1",
            "-DUSE_X11=1",
            "-D_FILE_OFFSET_BITS=64",
            "-D_LARGEFILE_SOURCE",
            "-D_LARGEFILE64_SOURCE",
            "-D_GNU_SOURCE",
            "-D__STDC_CONSTANT_MACROS",
            "-D__STDC_FORMAT_MACROS",
            # "-D_FORTIFY_SOURCE=2",
            "-D_LIBCPP_ABI_UNSTABLE",
            "-D_LIBCPP_DISABLE_VISIBILITY_ANNOTATIONS",
            "-D_LIBCXXABI_DISABLE_VISIBILITY_ANNOTATIONS",
            "-D_LIBCPP_ENABLE_NODISCARD",
            "-D_LIBCPP_HAS_NO_VENDOR_AVAILABILITY_ANNOTATIONS",
            "-DNDEBUG",
            "-DNVALGRIND",
            "-DDYNAMIC_ANNOTATIONS_ENABLED=0",
            "-DENABLE_DISASSEMBLER",


            "-fno-delete-null-pointer-checks",
            "-fno-ident",
            "-fno-strict-aliasing",
            "--param=ssp-buffer-size=4",
            "-fstack-protector",
            "-funwind-tables",
            "-fPIC",
            "-pthread",
            "-fcolor-diagnostics",
            "-fmerge-all-constants",
            "-mllvm",
            "-instcombine-lower-dbg-declare=0",
            # "-fcomplete-member-pointers",
            "-m64",
            "-march=x86-64",
            "-msse3",
            "-Werror",
            "-Wextra",
            "-Wimplicit-fallthrough",
            "-Wunreachable-code",
            "-Wthread-safety",
            "-Wextra-semi",
            "-Wno-missing-field-initializers",
            "-Wno-unused-parameter",
            "-Wno-c++11-narrowing",
            "-Wno-unneeded-internal-declaration",
            "-Wno-undefined-var-template",
            "-Wno-psabi",
            "-Wno-ignored-pragma-optimize",
            "-Wno-implicit-int-float-conversion",
            "-Wno-final-dtor-non-final-class",
            "-Wno-builtin-assume-aligned-alignment",
            "-Wno-deprecated-copy",
            "-Wno-non-c-typedef-for-linkage",
            "-Wmax-tokens",
            "-fno-omit-frame-pointer",
            "-g0",
            "-fvisibility=hidden",
            "-Wheader-hygiene",
            "-Wstring-conversion",
            "-Wtautological-overlap-compare",
            "-Wmissing-field-initializers",
            "-Wunreachable-code",
            "-Wshorten-64-to-32",
            "-O3",
            "-fdata-sections",
            "-ffunction-sections",
            "-std=c++14",
            "-fno-trigraphs",
            "-Wno-trigraphs",
            # "-fno-exceptions", # not sure
            "-fno-rtti",
            "-fvisibility-inlines-hidden",
            "-Wno-shorten-64-to-32",


            "-Wno-builtin-assume-aligned-alignment",
            "-Wno-deprecated-declarations",
            "-std=c++14",
            "-Wno-strict-overflow",
            "-Wno-return-type",
            "-Wno-int-in-bool-context",
            "-Wmissing-field-initializers",
            "-isystem .",
        ],
        includes = ["include"],
        linkopts = ["-pthread"],
    )

def v8_binary(
        name,
        srcs,
        configs = [],
        deps = [],
        includes = [],
        copts = [],
        linkopts = [],
        **kwargs):
    default = _default_args(configs)
    native.cc_binary(
        name = name,
        srcs = srcs,
        deps = deps + default.deps,
        includes = includes + default.includes,
        copts = copts + default.copts,
        linkopts = linkopts + default.linkopts,
        # https://cs.opensource.google/bazel/bazel/+/master:tools/cpp/cc_toolchain_config.bzl
        # features = ["-default_compile_flags"],
        **kwargs
    )

def v8_library(
        name,
        srcs,
        configs = [],
        deps = [],
        includes = [],
        copts = [],
        linkopts = [],
        **kwargs):
    default = _default_args(configs)
    native.cc_library(
        name = name,
        srcs = srcs,
        deps = deps + default.deps,
        includes = includes + default.includes,
        copts = copts + default.copts,
        linkopts = linkopts + default.linkopts,
        alwayslink = 1,
        linkstatic = 1,
        # https://cs.opensource.google/bazel/bazel/+/master:tools/cpp/cc_toolchain_config.bzl
        # features = ["-default_compile_flags"],
        **kwargs
    )

def _torque_impl(ctx):
    # Arguments
    args = []
    args.append("-o")
    args.append(ctx.genfiles_dir.path + "/torque-generated")
    args.append("-v8-root")
    args.append(".")
    # if ctx.attr._v8_annotate_torque_ir[FlagInfo].value:
    #     args.append("-annotate-ir")

    # Sources
    args += [f.path for f in ctx.files.srcs]

    # Generate/declare output files
    outs = []
    for src in ctx.files.srcs:
        root, period, ext = src.path.rpartition(".")
        file = "torque-generated/" + root
        outs.append(ctx.actions.declare_file(file + "-tq-csa.cc"))
        outs.append(ctx.actions.declare_file(file + "-tq-csa.h"))
        outs.append(ctx.actions.declare_file(file + "-tq-inl.inc"))
        outs.append(ctx.actions.declare_file(file + "-tq.inc"))
        # outs.append(ctx.actions.declare_file(file + "-tq.cc"))
    outs += [ctx.actions.declare_file("torque-generated/" + f) for f in ctx.attr.extras]

    ctx.actions.run(
        outputs = outs,
        inputs = ctx.files.srcs,
        arguments = args,
        executable = ctx.executable.tool,
        progress_message = "Generating Torque files",
    )
    return [DefaultInfo(files = depset(outs))]

v8_torque = rule(
    implementation = _torque_impl,
    attrs = {
        "srcs": attr.label_list(allow_files = True, mandatory = True),
        "extras": attr.string_list(),
        "tool": attr.label(
            default = "//:torque",
            allow_files = True,
            executable = True,
            cfg = "target",
        ),
        # "_v8_annotate_torque_ir": attr.label(default = "//:v8_annotate_torque_ir"),
    },
)

def _mksnapshot(ctx):
    outs = [
        ctx.actions.declare_file("snapshot.cc"),
        ctx.actions.declare_file("embedded.S"),
    ]
    ctx.actions.run(
        outputs = outs,
        inputs = [],
        arguments = [
            "--embedded_variant=Default",
            "--startup_src", outs[0].path,
            "--embedded_src", outs[1].path,
        ],
        executable = ctx.executable.tool,
        progress_message = "Running mksnapshot"
    )
    return [DefaultInfo(files = depset(outs))]


v8_mksnapshot = rule(
    implementation = _mksnapshot,
    attrs = {
        "tool": attr.label(
            default = "//:mksnapshot",
            allow_files = True,
            executable = True,
            cfg = "target",
        ),
    }
)


def _inspector(ctx):
    files = [
        "protocol/Forward.h",
    ]
    outs = [ctx.actions.declare_file(out) for out in files]
    ctx.actions.run(
        outputs = outs,
        inputs = ctx.files.config + ctx.files.data + ctx.files.srcs,
        arguments = [
            "--jinja_dir", "third_party",
            "--output_base", ".",
            "--config", ctx.files.config[0].path,
            "--inspector_protocol_dir", "third_party/inspector_protocol",
        ],
        executable = ctx.executable.tool,
        progress_message = "Generating inspector files"
    )
    return [DefaultInfo(files = depset(outs))]

v8_inspector = rule(
    implementation = _inspector,
    attrs = {
        "config": attr.label(allow_files = True),
        "data": attr.label_list(allow_files = True),
        "srcs": attr.label_list(allow_files = True),
        "tool": attr.label(
            default = "//:inspector_code_generator",
            allow_files = True,
            executable = True,
            cfg = "target",
        ),
    }
)

