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

load("@rules_cc//cc:defs.bzl", "cc_library", "cc_test")
load("@score_baselibs//score/language/safecpp:toolchain_features.bzl", "COMPILER_WARNING_FEATURES")
load("@score_docs_as_code//:docs.bzl", "docs_bundle")
load("//score/flatbuffers/bazel:codegen.bzl", "generate_cpp")

cc_library(
    name = "flatbufferscpp",
    srcs = [
        "details/idl_parser.cpp",
    ],
    hdrs = [
        "@flatbuffers//:include/flatbuffers/allocator.h",
        "@flatbuffers//:include/flatbuffers/array.h",
        "@flatbuffers//:include/flatbuffers/base.h",
        "@flatbuffers//:include/flatbuffers/buffer.h",
        "@flatbuffers//:include/flatbuffers/buffer_ref.h",
        "@flatbuffers//:include/flatbuffers/default_allocator.h",
        "@flatbuffers//:include/flatbuffers/detached_buffer.h",
        "@flatbuffers//:include/flatbuffers/flatbuffer_builder.h",
        "@flatbuffers//:include/flatbuffers/flatbuffers.h",
        "@flatbuffers//:include/flatbuffers/stl_emulation.h",
        "@flatbuffers//:include/flatbuffers/string.h",
        "@flatbuffers//:include/flatbuffers/struct.h",
        "@flatbuffers//:include/flatbuffers/table.h",
        "@flatbuffers//:include/flatbuffers/vector.h",
        "@flatbuffers//:include/flatbuffers/vector_downward.h",
        "@flatbuffers//:include/flatbuffers/verifier.h",
    ],
    features = COMPILER_WARNING_FEATURES,
    strip_include_prefix = "/include",
    # This target's headers are all vendored from the upstream @flatbuffers repo, so linting
    # them here would flag issues we cannot fix locally. This also skips linting the single
    # first-party source `details/idl_parser.cpp`; there is no more surgical exclusion available.
    tags = ["no-lint"],
    visibility = ["//visibility:public"],
)

cc_library(
    name = "flatbufferutils",
    srcs = [
        "details/buffer_version_info.cpp",
        "details/error.cpp",
        "details/load_buffer.cpp",
        "details/load_buffer_internal.hpp",
        "details/version_reader.cpp",
        "details/version_reader_impl.hpp",
    ],
    hdrs = [
        "buffer_version_info.hpp",
        "error.hpp",
        "i_version_reader.hpp",
        "load_buffer.hpp",
        "version_reader.hpp",
    ],
    features = COMPILER_WARNING_FEATURES,
    # version_reader.cpp transitively includes vendored @flatbuffers headers and flatc-generated
    # headers (see the buffer_version_envelope/buffer_version_generated_bare deps below). Since the
    # clang-tidy aspect's header filter is derived from this target's own header directory, it also
    # matches those vendored/generated files even though their owning targets are tagged "no-lint".
    # There is no more surgical exclusion available, so this whole target is excluded from lint.
    tags = ["no-lint"],
    visibility = ["//visibility:public"],
    deps = [
        "//score/flatbuffers:flatbufferscpp",
        "//score/flatbuffers/common:buffer_version_envelope",
        "//score/flatbuffers/common:buffer_version_generated_bare",
        "@score_baselibs//score/filesystem",
        "@score_baselibs//score/language/futurecpp",
        "@score_baselibs//score/os:fcntl",
        "@score_baselibs//score/os:stat",
        "@score_baselibs//score/os:unistd",
        "@score_baselibs//score/result",
    ],
)

cc_test(
    name = "buffer_version_info_unit_test",
    size = "small",
    srcs = ["details/buffer_version_info_test.cpp"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["unit"],
    deps = [
        ":flatbufferutils",
        "@googletest//:gtest_main",
    ],
)

cc_test(
    name = "error_unit_test",
    size = "small",
    srcs = ["details/error_test.cpp"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["unit"],
    deps = [
        ":flatbufferutils",
        "@googletest//:gtest_main",
    ],
)

cc_test(
    name = "idl_parser_unit_test",
    size = "small",
    srcs = ["details/idl_parser_test.cpp"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["unit"],
    deps = [
        ":flatbufferscpp",
        "@googletest//:gtest_main",
    ],
)

cc_test(
    name = "load_buffer_unit_test",
    size = "small",
    srcs = ["details/load_buffer_test.cpp"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["unit"],
    deps = [
        ":flatbufferutils",
        "@googletest//:gtest_main",
        "@score_baselibs//score/os/mocklib:fcntl_mock",
        "@score_baselibs//score/os/mocklib:stat_mock",
        "@score_baselibs//score/os/mocklib:unistd_mock",
    ],
)

cc_test(
    name = "version_reader_unit_test",
    size = "small",
    srcs = ["details/version_reader_test.cpp"],
    features = COMPILER_WARNING_FEATURES,
    tags = ["unit"],
    deps = [
        ":flatbufferutils",
        "//score/flatbuffers/common:buffer_version_envelope",
        "@googletest//:gtest_main",
    ],
)

cc_test(
    name = "load_buffer_test",
    size = "small",
    srcs = ["test/load_buffer_test.cpp"],
    features = COMPILER_WARNING_FEATURES,
    deps = [
        ":flatbufferutils",
        "@googletest//:gtest_main",
    ],
)

# Generated C++ header for the keyed-table fixture used by the vector test to
# cover LookupByKey / MutableLookupByKey / VectorCast.
generate_cpp(
    name = "gen_vector_lookup_fixture_h",
    output = "details/vector_lookup_fixture_generated.h",
    schema = "details/vector_lookup_fixture.fbs",
)

cc_test(
    name = "flatbuffers_cpp_library_test",
    size = "small",
    testonly = True,
    srcs = [
        "details/flatbuffers_allocator_test.cpp",
        "details/flatbuffers_array_test.cpp",
        "details/flatbuffers_string_test.cpp",
        "details/flatbuffers_struct_test.cpp",
        "details/flatbuffers_table_test.cpp",
        "details/flatbuffers_vector_test.cpp",
        ":gen_vector_lookup_fixture_h",
    ],
    features = COMPILER_WARNING_FEATURES,
    deps = [
        ":flatbufferscpp",
        "@googletest//:gtest_main",
        "@score_baselibs//score/language/safecpp/coverage_termination_handler",
        "@score_baselibs//score/quality/compiler_warnings",
    ],
)

cc_test(
    name = "version_reader_test",
    size = "small",
    srcs = [
        "test/version_reader_test.cpp",
        "//score/flatbuffers/test/testdata:gen_versioned_dedup_node_h",
    ],
    data = [
        "//score/flatbuffers/test/testdata:gen_versioned_buffer_bin",
        "//score/flatbuffers/test/testdata:gen_versioned_buffer_explicit_ids_bin",
        "//score/flatbuffers/test/testdata:gen_versioned_buffer_version_info_wrong_field",
        "//score/flatbuffers/test/testdata:gen_versioned_buffer_version_info_wrong_field_similar_type",
        "//score/flatbuffers/test/testdata:gen_versioned_dedup_node_buffer_bin",
        "//score/flatbuffers/test/testdata:gen_versioned_max_buffer_bin",
        "//score/flatbuffers/test/testdata:gen_versioned_max_range_buffer_bin",
        "//score/flatbuffers/test/testdata:gen_versioned_min_buffer_bin",
        "//score/flatbuffers/test/testdata:gen_versioned_min_range_buffer_bin",
        "//score/flatbuffers/test/testdata:gen_versioned_no_identifier_buffer_bin",
    ],
    features = COMPILER_WARNING_FEATURES,
    deps = [
        ":flatbufferutils",
        "//score/flatbuffers/common:buffer_version_envelope",
        "@googletest//:gtest_main",
    ],
)

docs_bundle(
    name = "docs",
    code_targets = [":flatbufferutils"],
    primary_need_id = "comp__baselibs_flatbuffers",
    source_dir = "docs",
    visibility = ["//visibility:public"],
)
