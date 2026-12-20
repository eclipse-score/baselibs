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

load("@rules_python//python:defs.bzl", "py_binary", "py_library", "py_test")

py_library(
    name = "collect_iwyu_reports_lib",
    srcs = [
        "lib/__init__.py",
        "lib/bep.py",
        "lib/cli.py",
        "lib/errors.py",
        "lib/models.py",
        "lib/paths.py",
        "lib/report.py",
        "lib/runner.py",
        "lib/sarif.py",
    ],
    imports = ["../.."],
    visibility = ["//visibility:private"],
)

py_binary(
    name = "collect_iwyu_reports",
    srcs = ["collect_iwyu_reports.py"],
    imports = ["../.."],
    main = "collect_iwyu_reports.py",
    visibility = ["//visibility:public"],
    deps = [":collect_iwyu_reports_lib"],
)

py_library(
    name = "test_support",
    srcs = [
        "tests/__init__.py",
        "tests/test_support.py",
    ],
    imports = ["../.."],
    visibility = ["//visibility:private"],
    deps = [":collect_iwyu_reports_lib"],
)

[
    py_test(
        name = name,
        srcs = [src],
        data = glob(["testdata/*"]),
        imports = ["../.."],
        deps = [":test_support"],
    )
    for name, src in [
        ("paths_test", "tests/paths_test.py"),
        ("bep_test", "tests/bep_test.py"),
        ("report_test", "tests/report_test.py"),
        ("sarif_test", "tests/sarif_test.py"),
        ("runner_test", "tests/runner_test.py"),
        ("cli_test", "tests/cli_test.py"),
    ]
]
