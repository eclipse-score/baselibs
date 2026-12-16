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

load("//score/generators/cpp_datatypes:linux_python.bzl", "py_test")

py_test(
    name = "struct_type_unit_test",
    size = "small",
    srcs = ["struct_type_test.py"],
    legacy_create_init = False,
    main = "struct_type_test.py",
    deps = [
        "//score/generators/cpp_datatypes/common:output_writer",
        "//score/generators/cpp_datatypes/datatypes:cpp_model",
        "//score/generators/cpp_datatypes/datatypes:datatype_generator",
        "//score/generators/cpp_datatypes/datatypes:datatype_utils",
        "//score/generators/cpp_datatypes/datatypes:header_renderer",
        "@score_inc_ecu_model//score/ecu_model",
        "@score_inc_ecu_model//score/ecu_model/data_types",
    ],
)

py_test(
    name = "array_type_unit_test",
    size = "small",
    srcs = ["array_type_test.py"],
    legacy_create_init = False,
    main = "array_type_test.py",
    deps = [
        "//score/generators/cpp_datatypes/datatypes:cpp_model",
        "//score/generators/cpp_datatypes/datatypes:datatype_utils",
        "@score_inc_ecu_model//score/ecu_model",
        "@score_inc_ecu_model//score/ecu_model/data_types",
    ],
)

py_test(
    name = "enum_type_unit_test",
    size = "small",
    srcs = ["enum_type_test.py"],
    legacy_create_init = False,
    main = "enum_type_test.py",
    deps = [
        "//score/generators/cpp_datatypes/datatypes:cpp_model",
        "//score/generators/cpp_datatypes/datatypes:datatype_generator",
        "//score/generators/cpp_datatypes/datatypes:datatype_utils",
        "@score_inc_ecu_model//score/ecu_model",
        "@score_inc_ecu_model//score/ecu_model/data_types",
    ],
)

py_test(
    name = "typedef_type_unit_test",
    size = "small",
    srcs = ["typedef_type_test.py"],
    legacy_create_init = False,
    main = "typedef_type_test.py",
    deps = [
        "//score/generators/cpp_datatypes/datatypes:cpp_model",
        "//score/generators/cpp_datatypes/datatypes:datatype_generator",
        "//score/generators/cpp_datatypes/datatypes:datatype_utils",
        "@score_inc_ecu_model//score/ecu_model",
        "@score_inc_ecu_model//score/ecu_model/data_types",
    ],
)

py_test(
    name = "union_type_unit_test",
    size = "small",
    srcs = ["union_type_test.py"],
    legacy_create_init = False,
    main = "union_type_test.py",
    deps = [
        "//score/generators/cpp_datatypes/datatypes:cpp_model",
        "//score/generators/cpp_datatypes/datatypes:datatype_utils",
        "@score_inc_ecu_model//score/ecu_model",
        "@score_inc_ecu_model//score/ecu_model/data_types",
    ],
)

py_test(
    name = "datatype_utils_unit_test",
    size = "small",
    srcs = ["datatype_utils_test.py"],
    legacy_create_init = False,
    main = "datatype_utils_test.py",
    deps = [
        "//score/generators/cpp_datatypes/datatypes:cpp_model",
        "//score/generators/cpp_datatypes/datatypes:datatype_collector",
        "//score/generators/cpp_datatypes/datatypes:datatype_generator",
        "//score/generators/cpp_datatypes/datatypes:datatype_utils",
        "@score_inc_ecu_model//score/ecu_model",
        "@score_inc_ecu_model//score/ecu_model/data_types",
    ],
)
