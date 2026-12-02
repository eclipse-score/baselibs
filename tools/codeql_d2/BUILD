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

# Temporary, not for merging: traced CodeQL analysis of eclipse-score/tools#79
# for the runtime measurement of CodeQL decision D2. `--exclude-testonly` is
# passed on the command line for the variants without tests.

load("@score_tools//codeql:defs.bzl", "codeql_analysis")

codeql_analysis(
    name = "codeql",
    build_configs = [
        "score-linux-x86_64",
        "codeql",
    ],
    targets = [
        "//score/result/...",
        "//score/concurrency/...",
    ],
)
