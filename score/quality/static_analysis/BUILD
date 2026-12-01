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

load("@score_tools//codeql:defs.bzl", "codeql_analysis")

codeql_analysis(
    name = "codeql_lint",
    bazel_args = [
        "--extra_toolchains=@llvm_toolchain//:cc-toolchain-x86_64-linux",
        "--features=-strict_warnings",
        "--features=-warnings_as_errors",
        "--features=-treat_warnings_as_errors",
        "--copt=-ffp-exception-behavior=strict",
        "--copt=-frounding-math",
    ],
    build_configs = ["score-linux-x86_64"],
    exclude_testonly = True,
    keep_going = True,
    targets = [
        "//score/...",
        "-//score/network/...",
    ],
)
