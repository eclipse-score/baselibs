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
    name = "output_unit_test",
    size = "small",
    srcs = ["output_test.py"],
    legacy_create_init = False,
    main = "output_test.py",
    deps = [
        "//score/generators/cpp_datatypes/common:common_utils",
        "//score/generators/cpp_datatypes/common:output_writer",
        "//score/generators/cpp_datatypes/common:template_renderer",
        "@score_baselibs_ecu_model_codegen_pip//jinja2",
    ],
)
