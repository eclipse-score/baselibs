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

load("@score_tools//codeql:defs.bzl", "codeql_sca", "codeql_tool_binary")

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

# Variant Rct: the same replay, but test code is selected by the `testonly`
# attribute instead of by paths. The caller passes the non-testonly C/C++
# targets and `--no-auto-exclude`; sca_testonly.py drops the test and mock
# globs of the compile-commands filter. Arguments as `codeql_sca` above.
codeql_tool_binary(
    name = "codeql_rct",
    args = [
        "--platform=linux",
        "--config=score-linux-x86_64",
        "--report=misra-cpp-default",
        "--reports-file=$(rlocationpath :reports.toml)",
    ],
    extra_data = [":reports.toml"],
    main = ":sca_testonly.py",
)

# Variant Rctp: like codeql_rct, but the build before the replay only creates the
# compilation prerequisites (--output_groups=compilation_prerequisites_INTERNAL_).
codeql_tool_binary(
    name = "codeql_rctp",
    args = [
        "--platform=linux",
        "--config=score-linux-x86_64",
        "--report=misra-cpp-default",
        "--reports-file=$(rlocationpath :reports.toml)",
    ],
    extra_data = [":reports.toml"],
    main = ":sca_prereq.py",
)
