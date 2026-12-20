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

load("@rules_python//python:defs.bzl", "py_library")

py_library(
    name = "collect_iwyu_reports_lib",
    srcs = [
        "__init__.py",
        "bep.py",
        "cli.py",
        "errors.py",
        "models.py",
        "paths.py",
        "report.py",
        "runner.py",
        "sarif.py",
    ],
    imports = ["../../.."],
    visibility = [
        "//tools/iwyu:__pkg__",
        "//tools/iwyu/tests:__pkg__",
    ],
)
