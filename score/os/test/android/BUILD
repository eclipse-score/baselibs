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

load("@rules_cc//cc:defs.bzl", "cc_test")
load("@score_baselibs//score/os:toolchain_features.bzl", "COMPILER_WARNING_FEATURES")

cc_test(
    name = "android_log_test",
    srcs = ["android_log_test.cpp"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["unit"],
    target_compatible_with = ["@platforms//os:android"],
    visibility = ["//visibility:public"],
    deps = [
        "@googletest//:gtest_main",
        "@score_baselibs//score/os:android_log",
    ],
)

cc_test(
    name = "android_log_mock_test",
    srcs = ["android_log_mock_test.cpp"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["unit"],
    target_compatible_with = ["@platforms//os:android"],
    visibility = ["//visibility:public"],
    deps = [
        "@googletest//:gtest_main",
        "@score_baselibs//score/os:android_log",
        "@score_baselibs//score/os/mocklib:android_log_mock",
    ],
)

cc_test(
    name = "shm_android_test",
    srcs = ["shm_android_test.cpp"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["unit"],
    target_compatible_with = ["@platforms//os:android"],
    visibility = ["//visibility:public"],
    deps = [
        "//third_party/shm_android",
        "@googletest//:gtest_main",
    ],
)
