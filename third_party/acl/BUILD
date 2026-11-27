# *******************************************************************************
# Copyright (c) 2025 Contributors to the Eclipse Foundation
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

load("@bazel_skylib//lib:selects.bzl", "selects")
load("@rules_cc//cc:defs.bzl", "cc_binary", "cc_import", "cc_library")

selects.config_setting_group(
    name = "linux_aarch64",
    match_all = [
        "@platforms//cpu:aarch64",
        "@platforms//os:linux",
    ],
    visibility = ["@score_baselibs//score/os:__subpackages__"],
)

# The external test is not found by //..., so register it here.
test_suite(
    name = "config_drift_tests",
    tests = ["@acl-src//:config_drift_test"],
)

# Hand-written stand-in for the config.h of acl, consumed by @acl-src.
cc_library(
    name = "config_h",
    hdrs = ["config.h"],
    includes = ["."],
    visibility = ["@acl-src//:__pkg__"],
)

exports_files(
    [
        "config.h",
        "check_config_drift.py",
    ],
    visibility = ["@acl-src//:__pkg__"],
)

# libacl built from source as libacl.so.1, which the acl tests load under QEMU instead of a system library.
genrule(
    name = "acl_test_runtime",
    testonly = True,
    srcs = ["@acl-src//:acl_shared"],
    outs = ["test_runtime/libacl.so.1"],
    cmd = "cp $< $@",
    target_compatible_with = [
        "@platforms//cpu:aarch64",
        "@platforms//os:linux",
    ],
    visibility = ["@score_baselibs//score/os:__subpackages__"],
)

# Own declarations of the libacl API used by score/os; no libacl code or headers are vendored.
cc_library(
    name = "acl_headers",
    hdrs = [
        "system/include/acl/libacl.h",
        "system/include/sys/acl.h",
    ],
    includes = ["system/include"],
    target_compatible_with = ["@platforms//os:linux"],
    visibility = ["//visibility:private"],
)

# Link-time stand-in with the soname libacl.so.1; the libacl.so.1 of the target is loaded at run time.
cc_binary(
    name = "libacl_link_stub.so",
    srcs = ["system/acl_link_stub.c"],
    linkopts = ["-Wl,-soname,libacl.so.1"],
    linkshared = True,
    target_compatible_with = ["@platforms//os:linux"],
    visibility = ["//visibility:private"],
    deps = [":acl_headers"],
)

cc_import(
    name = "acl_link_stub",
    shared_library = ":libacl_link_stub.so",
    target_compatible_with = ["@platforms//os:linux"],
)

cc_library(
    name = "acl",
    target_compatible_with = ["@platforms//os:linux"],
    visibility = ["//:__subpackages__"],
    deps = [
        ":acl_headers",
        ":acl_link_stub",
    ],
)
