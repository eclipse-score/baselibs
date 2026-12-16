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

load("//score/generators/cpp_datatypes:linux_python.bzl", "py_library")

py_library(
    name = "cpp_model",
    srcs = ["cpp_model.py"],
    visibility = ["//visibility:public"],
    deps = ["@score_inc_ecu_model//score/ecu_model/data_types"],
)

py_library(
    name = "cpp_type_registry",
    srcs = ["cpp_type_registry.py"],
    visibility = ["//visibility:public"],
    deps = [
        ":cpp_model",
        "@score_inc_ecu_model//score/ecu_model/data_types",
    ],
)

py_library(
    name = "datatype_collector",
    srcs = ["datatype_collector.py"],
    visibility = ["//score/generators/cpp_datatypes:__subpackages__"],
    deps = [
        "@score_inc_ecu_model//score/ecu_model",
        "@score_inc_ecu_model//score/ecu_model/data_types",
    ],
)

py_library(
    name = "datatype_utils",
    srcs = [
        "array_type.py",
        "datatype_utils.py",
        "enum_type.py",
        "primitive_type.py",
        "struct_type.py",
        "typedef_type.py",
        "union_type.py",
    ],
    visibility = ["//visibility:public"],
    deps = [
        ":cpp_model",
        ":cpp_type_registry",
        "//score/generators/cpp_datatypes/common:array_bounds",
        "//score/generators/cpp_datatypes/common:common_utils",
        "@score_inc_ecu_model//score/ecu_model",
        "@score_inc_ecu_model//score/ecu_model/data_types",
    ],
)

py_library(
    name = "header_renderer",
    srcs = ["header_renderer.py"],
    data = ["templates/datatype.h.j2"],
    visibility = ["//visibility:public"],
    deps = [
        ":cpp_model",
        "//score/generators/cpp_datatypes/common:template_renderer",
    ],
)

py_library(
    name = "datatype_generator",
    srcs = ["datatype_generator.py"],
    visibility = ["//visibility:public"],
    deps = [
        ":cpp_model",
        ":cpp_type_registry",
        ":datatype_collector",
        ":datatype_utils",
        ":header_renderer",
        "//score/generators/cpp_datatypes/common:output_writer",
        "@score_inc_ecu_model//score/ecu_model",
    ],
)
