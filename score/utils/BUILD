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

load("@rules_cc//cc:defs.bzl", "cc_library", "cc_test")
load("@score_baselibs//:bazel/unit_tests.bzl", "cc_gtest_unit_test")
load("@score_baselibs//score/language/safecpp:toolchain_features.bzl", "COMPILER_WARNING_FEATURES")
load("@score_baselibs//score/quality/clang_tidy:extra_checks.bzl", "clang_tidy_extra_checks")
load("@score_docs_as_code//:docs.bzl", "docs_bundle")

cc_library(
    name = "static_destruction_guard",
    hdrs = ["static_destruction_guard.h"],
    features = [
        "strict_warnings",
    ],
    tags = ["FFI"],
    visibility = ["//visibility:public"],
)

cc_gtest_unit_test(
    name = "static_destruction_guard_test",
    srcs = ["static_destruction_guard_test.cpp"],
    features = [
        "strict_warnings",
    ],
    visibility = ["@score_baselibs//score/utils:__pkg__"],
    deps = [
        ":static_destruction_guard",
    ],
)

cc_library(
    name = "base64",
    srcs = ["base64.cpp"],
    hdrs = ["base64.h"],
    strip_include_prefix = ".",
    tags = ["FFI"],
    visibility = [
        "//visibility:public",  # platform_only
    ],
    deps = [
        "@score_baselibs//score/language/futurecpp",
    ],
)

cc_test(
    name = "base64_unit_test",
    srcs = [
        "base64_test.cpp",
    ],
    features = [
        "strict_warnings",
    ],
    tags = ["unit"],
    visibility = ["@score_baselibs//score/utils:__pkg__"],
    deps = [
        ":base64",
        "@googletest//:gtest_main",
    ],
)

cc_library(
    name = "hex",
    srcs = ["hex.cpp"],
    hdrs = ["hex.h"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["FFI"],
    visibility = ["//visibility:public"],
    deps = ["//score/result"],
)

cc_gtest_unit_test(
    name = "hex_test",
    srcs = ["hex_test.cpp"],
    features = COMPILER_WARNING_FEATURES,
    deps = [":hex"],
)

clang_tidy_extra_checks(
    name = "clang_tidy_extra_checks",
    extra_features = [
        "spp_code_style_check_header_guards",
    ],
    tidy_config_file = ".clang-tidy-extra",
)

docs_bundle(
    name = "docs",
    code_targets = [
        ":base64",
        ":hex",
        ":static_destruction_guard",
        "//score/utils/meyer_singleton:meyer_singleton",
        "//score/utils/string_registry:registry_string_view",
        "//score/utils/string_registry:string_registry",
    ],
    primary_need_id = "comp__baselibs_utils",
    source_dir = "docs",
    visibility = ["//visibility:public"],
)
