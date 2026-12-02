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

# Temporary, not for merging: CodeQL replay analysis of eclipse-score/tools#69
# for the runtime measurement of CodeQL decision D2.

load("@score_tools//codeql:defs.bzl", "codeql_sca")

codeql_sca(
    name = "codeql",
    configs = ["score-linux-x86_64"],
    reports = ["misra-cpp-default"],
    reports_file = ":reports.toml",
    targets = [
        "//score/result/...",
        "//score/concurrency/...",
    ],
)
