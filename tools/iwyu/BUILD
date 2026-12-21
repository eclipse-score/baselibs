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

load("@rules_python//python:defs.bzl", "py_binary")

filegroup(
    name = "mappings",
    srcs = [
        "mappings/baselibs.imp",
        "@bazel_iwyu//:iwyu_mappings_default",
    ],
)

filegroup(
    name = "testdata",
    srcs = glob(["testdata/*"]),
    visibility = ["//tools/iwyu/tests:__pkg__"],
)

py_binary(
    name = "collect_iwyu_reports",
    srcs = ["collect_iwyu_reports.py"],
    imports = ["../.."],
    main = "collect_iwyu_reports.py",
    visibility = ["//visibility:public"],
    deps = ["//tools/iwyu/lib:collect_iwyu_reports_lib"],
)
