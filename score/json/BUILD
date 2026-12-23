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
load("@score_docs_as_code//:docs.bzl", "docs_bundle")

LIB_JSON_VISIBILITY = ["//visibility:public"]

cc_library(
    name = "model",
    srcs = [
        "any.cpp",
        "error.cpp",
        "null.cpp",
        "number.cpp",
    ],
    hdrs = [
        "any.h",
        "error.h",
        "null.h",
        "number.h",
        "object.h",
    ],
    features = COMPILER_WARNING_FEATURES,
    tags = ["FFI"],
    visibility = ["@score_baselibs//score/json:__subpackages__"],
    deps = [
        "@score_baselibs//score/language/futurecpp",
        "@score_baselibs//score/result",
        "@score_baselibs//score/string_manipulation:string_comparison_adaptor",
    ],
)

cc_library(
    name = "parser_interface",
    srcs = ["i_json_parser.cpp"],
    hdrs = ["i_json_parser.h"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["FFI"],
    deps = [
        ":model",
        "@score_baselibs//score/result",
    ],
)

cc_library(
    name = "formatting",
    hdrs = ["formatting.h"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["FFI"],
    visibility = [
        "@score_baselibs//score/json/internal/writer:__pkg__",
    ],
)

cc_library(
    name = "writer_interface",
    srcs = ["i_json_writer.cpp"],
    hdrs = ["i_json_writer.h"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["FFI"],
    deps = [
        ":model",
        "@score_baselibs//score/filesystem/filestream",
        "@score_baselibs//score/result",
    ],
)

cc_library(
    name = "json_parser_impl",
    srcs = ["json_parser.cpp"],
    hdrs = ["json_parser.h"],
    features = COMPILER_WARNING_FEATURES,
    implementation_deps = ["@score_baselibs//score/json/internal/parser"],
    tags = ["FFI"],
    deps = [
        ":model",
        ":parser_interface",
        "@score_baselibs//score/result",
    ],
)

cc_library(
    name = "json_writer_impl",
    srcs = ["json_writer.cpp"],
    hdrs = ["json_writer.h"],
    features = COMPILER_WARNING_FEATURES,
    implementation_deps = [
        ":model",
        "@score_baselibs//score/json/internal/writer:data_model_writer",
    ],
    tags = ["FFI"],
    deps = [
        ":formatting",
        ":writer_interface",
        "@score_baselibs//score/filesystem/filestream",
    ],
)

cc_library(
    name = "json",
    features = COMPILER_WARNING_FEATURES,
    tags = ["FFI"],
    visibility = LIB_JSON_VISIBILITY,
    deps = [
        ":json_parser_impl",
        ":json_writer_impl",
    ],
)

cc_library(
    name = "json_serializer",
    srcs = ["json_serializer.cpp"],
    hdrs = ["json_serializer.h"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["FFI"],
    visibility = [
        "//visibility:public",  # platform_only
    ],
    deps = [
        # Aggregate kept so existing consumers still get the writer API transitively.
        ":json",
        "@score_baselibs//score/language/futurecpp",
        "@score_baselibs//score/result",
        "@score_baselibs//score/static_reflection_with_serialization/visitor",
    ],
)

alias(
    name = "json_parser",
    actual = ":json_parser_impl",
    visibility = [
        "//visibility:public",  # platform_only
    ],
)

alias(
    name = "json_writer",
    actual = ":json_writer_impl",
    visibility = [
        "//visibility:public",  # platform_only
    ],
)

# A forwarding library instead of an alias, because Bazel ignores `deprecation` on an alias.
cc_library(
    name = "json_impl",
    deprecation = "Use @score_baselibs//score/json instead. This target will be removed in a future release.",
    features = COMPILER_WARNING_FEATURES,
    tags = ["FFI"],
    visibility = LIB_JSON_VISIBILITY,
    deps = [":json"],
)

cc_library(
    name = "mock",
    testonly = True,
    hdrs = [
        "i_json_parser_mock.h",
        "i_json_writer_mock.h",
    ],
    features = COMPILER_WARNING_FEATURES,
    visibility = LIB_JSON_VISIBILITY,
    deps = [
        ":parser_interface",
        ":writer_interface",
        "@googletest//:gtest",
    ],
)

cc_library(
    name = "json_literals",
    testonly = True,
    srcs = ["json_literals.cpp"],
    hdrs = ["json_literals.h"],
    features = COMPILER_WARNING_FEATURES,
    implementation_deps = [":json_parser_impl"],
    visibility = LIB_JSON_VISIBILITY,
    deps = [":model"],
)

cc_gtest_unit_test(
    name = "model_test",
    srcs = [
        "any_test.cpp",
        "error_test.cpp",
        "number_test.cpp",
        "object_test.cpp",
    ],
    features = COMPILER_WARNING_FEATURES,
    visibility = [
        "@score_baselibs//score/json:__pkg__",
    ],
    deps = [":model"],
)

cc_gtest_unit_test(
    name = "json_test",
    srcs = [
        "json_test.cpp",
    ],
    features = COMPILER_WARNING_FEATURES,
    visibility = [
        "@score_baselibs//score/json:__pkg__",
    ],
    deps = [":json"],
)

cc_gtest_unit_test(
    name = "json_parser_test",
    srcs = ["json_parser_test.cpp"],
    features = COMPILER_WARNING_FEATURES,
    deps = [":json"],
)

# Parses worst-case document shapes from buffers and files, which exceeds the short timeout of unit tests under
# emulation.
cc_test(
    name = "json_parser_heap_test",
    size = "medium",
    srcs = ["json_parser_heap_test.cpp"],
    features = ["aborts_upon_exception"] + COMPILER_WARNING_FEATURES,
    tags = ["unit"],
    deps = [
        ":json",
        "@googletest//:gtest_main",
        "@score_baselibs//score/language/safecpp/coverage_termination_handler",
    ],
)

cc_gtest_unit_test(
    name = "json_literals_test",
    srcs = ["json_literals_test.cpp"],
    features = COMPILER_WARNING_FEATURES,
    deps = [
        ":json_literals",
        ":model",
    ],
)

# Parses documents at the maximum number of values, which exceeds the short timeout of unit tests under emulation.
cc_test(
    name = "json_parser_value_count_test",
    size = "medium",
    srcs = ["json_parser_value_count_test.cpp"],
    features = ["aborts_upon_exception"] + COMPILER_WARNING_FEATURES,
    tags = ["unit"],
    deps = [
        ":json",
        "@googletest//:gtest_main",
        "@score_baselibs//score/language/safecpp/coverage_termination_handler",
    ],
)

cc_gtest_unit_test(
    name = "json_writer_test",
    srcs = ["json_writer_test.cpp"],
    features = COMPILER_WARNING_FEATURES + ["test_warnings"],
    deps = [
        "@score_baselibs//score/filesystem:mock",
        "@score_baselibs//score/json",
    ],
)

cc_gtest_unit_test(
    name = "json_test_suite_test",
    srcs = ["json_test_suite_test.cpp"],
    data = ["@json_test_suite//:test_parsing"],
    env = {"JSON_TEST_SUITE_FILES": "$(rlocationpaths @json_test_suite//:test_parsing)"},
    features = COMPILER_WARNING_FEATURES,
    # The QNX test runner copies only main-repo runfiles into the guest, not the external corpus.
    target_compatible_with = ["@platforms//os:linux"],
    deps = [":json"],
)

cc_gtest_unit_test(
    name = "json_serializer_test",
    srcs = [
        "json_serializer_test.cpp",
    ],
    features = COMPILER_WARNING_FEATURES,
    deps = [
        ":json_literals",
        ":json_serializer",
    ],
)

docs_bundle(
    name = "docs",
    code_targets = [
        ":json",
        ":json_serializer",
    ],
    primary_need_id = "comp__baselibs_json",
    source_dir = "docs",
    visibility = ["//visibility:public"],
)
