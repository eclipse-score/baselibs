# *******************************************************************************
# Copyright (c) 2026 Contributors to the Eclipse Foundation
#
# See the NOTICE file(s) distributed with this work for additional
# information regarding copyright ownership.
#
# This program and the accompanying materials are made available under the
# terms of the Apache License Version 2.0 which is available at
# https://www.apache.org/licenses/LICENSE-2.0
#
# SPDX-License-Identifier: Apache-2.0
# *******************************************************************************

load("@rules_cc//cc:defs.bzl", "cc_import", "cc_library")
load("@rules_foreign_cc//foreign_cc:defs.bzl", "configure_make")

filegroup(
    name = "sources",
    srcs = glob(["**"], exclude = ["BUILD", "BUILD.bazel"]),
)

configure_make(
    name = "acl_build",
    build_data = ["@score_baselibs//third_party/acl:configure.sh"],
    configure_options = [
        "--enable-shared",
        "--enable-static",
        "--disable-nls",
    ],
    configure_prefix = "bash $(execpath @score_baselibs//third_party/acl:configure.sh)",
    configure_xcompile = True,
    lib_source = ":sources",
    out_shared_libs = ["libacl.so"],
    out_static_libs = ["libacl.a"],
    targets = ["libacl.la", "install-libLTLIBRARIES", "install-libacl_h", "install-acl_h"],
    target_compatible_with = ["@platforms//os:linux"],
    tool_prefix = "bash $(execpath @score_baselibs//third_party/acl:configure.sh)",
    deps = ["@acl-attr-headers//:error_context"],
)

filegroup(
    name = "link_library",
    srcs = [":acl_build"],
    output_group = "libacl.so",
)

filegroup(
    name = "static_link_library",
    srcs = [":acl_build"],
    output_group = "libacl.a",
)

filegroup(
    name = "installed_headers",
    srcs = [":acl_build"],
    output_group = "include",
)

# A unique file name keeps Rust's -l<name> from resolving to Baselibs' own libacl.a archives.
genrule(
    name = "unique_link_library",
    srcs = [":link_library"],
    outs = ["libscore_system_acl.so"],
    cmd = "cp $(location :link_library) $@",
)

# Lets the qemu-user test wrapper satisfy the SONAME; never part of consumer runfiles.
genrule(
    name = "runtime_library",
    srcs = [":link_library"],
    outs = ["libacl.so.1"],
    cmd = "cp $(location :link_library) $@",
    target_compatible_with = ["@platforms//os:linux"],
    visibility = ["@score_baselibs//:__pkg__"],
)

genrule(
    name = "unique_static_library",
    srcs = [":static_link_library"],
    outs = ["libscore_system_acl.a"],
    cmd = "cp $(location :static_link_library) $@",
)

# The EB toolchain links every binary with -static, which cannot use the shared library.
cc_import(
    name = "acl_static_link",
    static_library = ":unique_static_library",
    target_compatible_with = ["@platforms//os:linux"],
)

cc_import(
    name = "acl_link",
    interface_library = ":unique_link_library",
    system_provided = True,
    target_compatible_with = ["@platforms//os:linux"],
)

cc_library(
    name = "acl",
    hdrs = [":installed_headers"],
    includes = ["acl_build/include"],
    target_compatible_with = ["@platforms//os:linux"],
    visibility = ["//visibility:public"],
    deps = select({
        "@score_bazel_platforms//runtime_es:ebclfsa": [":acl_static_link"],
        "//conditions:default": [":acl_link"],
    }),
)
