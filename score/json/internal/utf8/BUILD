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
load("@rules_cc//cc:defs.bzl", "cc_library")
load("@score_baselibs//:bazel/unit_tests.bzl", "cc_gtest_unit_test")
load("@score_baselibs//score/language/safecpp:toolchain_features.bzl", "COMPILER_WARNING_FEATURES")

cc_library(
    name = "utf8_validation",
    srcs = ["utf8_validation.cpp"],
    hdrs = ["utf8_validation.h"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["FFI"],
    visibility = [
        "@score_baselibs//score/json/internal/parser/vajson:__pkg__",
        "@score_baselibs//score/json/internal/writer:__pkg__",
    ],
)

cc_gtest_unit_test(
    name = "unit_test",
    srcs = ["utf8_validation_test.cpp"],
    features = COMPILER_WARNING_FEATURES,
    deps = [":utf8_validation"],
)
