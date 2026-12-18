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
load("@score_inc_ecu_model//score/parsers/runner:parsers.bzl", "load_and_merge")
load("//score/ecu_model_codegen:datatypes.bzl", "cc_datatype_library", "datatype_headers")
load("//score/ecu_model_codegen:linux_python.bzl", "py_binary", "py_library")

py_library(
    name = "test_model_lib",
    testonly = True,
    srcs = ["create_test_model.py"],
    visibility = ["//visibility:public"],
    deps = [
        "@score_inc_ecu_model//score/ecu_model",
        "@score_inc_ecu_model//score/ecu_model/data_types",
    ],
)

py_binary(
    name = "create_test_model",
    testonly = True,
    srcs = [],
    legacy_create_init = False,
    main_module = "score.ecu_model_codegen.test.datatypes.integration.create_test_model",
    python_version = "3.12",
    deps = [":test_model_lib"],
)

genrule(
    name = "test_model_registry",
    testonly = True,
    outs = ["test_model_registry.pkl"],
    cmd = "$(execpath :create_test_model) --output $@",
    tools = [":create_test_model"],
)

load_and_merge(
    name = "test_model",
    testonly = True,
    out = "test_model.pkl",
    parsers = [":test_model_registry"],
    validate_model = True,
    visibility = ["//visibility:public"],
)

datatype_headers(
    name = "test_artifacts",
    testonly = True,
    model = ":test_model",
    validate_model = True,
)

cc_datatype_library(
    name = "test_headers",
    testonly = True,
    artifacts = ":test_artifacts",
)

cc_test(
    name = "generated_header_test",
    size = "small",
    srcs = ["generated_header_test.cpp"],
    copts = ["-std=c++17"],
    deps = [":test_headers"],
)
