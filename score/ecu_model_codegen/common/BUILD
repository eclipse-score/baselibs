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

load("//score/ecu_model_codegen:linux_python.bzl", "py_library", "py_test")

py_library(
    name = "array_bounds",
    srcs = ["array_bounds.py"],
    visibility = ["//visibility:public"],
    deps = ["@score_inc_ecu_model//score/ecu_model/data_types"],
)

py_library(
    name = "common_utils",
    srcs = ["common_utils.py"],
    visibility = ["//visibility:public"],
)

py_library(
    name = "template_renderer",
    srcs = ["template_renderer.py"],
    visibility = ["//visibility:public"],
    deps = ["@score_baselibs_ecu_model_codegen_pip//jinja2"],
)

py_library(
    name = "output_writer",
    srcs = ["output_writer.py"],
    visibility = ["//visibility:public"],
)

py_test(
    name = "output_unit_test",
    size = "small",
    srcs = ["output_test.py"],
    legacy_create_init = False,
    main = "output_test.py",
    deps = [
        ":common_utils",
        ":output_writer",
        ":template_renderer",
        "@score_baselibs_ecu_model_codegen_pip//jinja2",
    ],
)
