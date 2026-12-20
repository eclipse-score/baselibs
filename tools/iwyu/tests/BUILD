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

load("@rules_python//python:defs.bzl", "py_library", "py_test")

py_library(
    name = "test_support",
    srcs = [
        "__init__.py",
        "test_support.py",
    ],
    imports = ["../../.."],
    visibility = ["//visibility:private"],
    deps = ["//tools/iwyu/lib:collect_iwyu_reports_lib"],
)

[
    py_test(
        name = name,
        srcs = [src],
        data = ["//tools/iwyu:testdata"],
        imports = ["../../.."],
        target_compatible_with = [
            "@platforms//cpu:x86_64",
            "@platforms//os:linux",
        ],
        deps = [":test_support"],
    )
    for name, src in [
        ("paths_test", "paths_test.py"),
        ("bep_test", "bep_test.py"),
        ("report_test", "report_test.py"),
        ("sarif_test", "sarif_test.py"),
        ("runner_test", "runner_test.py"),
        ("cli_test", "cli_test.py"),
    ]
]
