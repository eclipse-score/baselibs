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

load("@rules_python//python:pip.bzl", "compile_pip_requirements")
load(":linux_python.bzl", "py_binary", "py_test")

exports_files(["datatypes.bzl"])

py_binary(
    name = "datatype_generator",
    srcs = [],
    legacy_create_init = False,
    main_module = "score.generators.cpp_datatypes.datatypes.datatype_generator",
    python_version = "3.12",
    visibility = ["//visibility:public"],
    deps = ["//score/generators/cpp_datatypes/datatypes:datatype_generator"],
)

compile_pip_requirements(
    name = "requirements",
    src = "requirements.in",
    py_binary = py_binary,
    py_test = py_test,
    requirements_txt = "requirements_lock.txt",
)

exports_files(["requirements_lock.txt"])
