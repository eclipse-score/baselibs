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

_TARGETS = [
    "//score/...",
    "-//score/network/...",
]

codeql_analysis(
    name = "codeql_lint_linux",
    build_configs = ["codeql-linux"],
    keep_going = True,
    targets = _TARGETS,
)

codeql_analysis(
    name = "codeql_lint_qnx",
    build_configs = ["codeql-qnx"],
    keep_going = True,
    # Google Benchmark triggers an expensive macro lookup in the QNX MISRA scan.
    # Exclude the benchmark executable while still analysing the JSON library.
    targets = _TARGETS + ["-//score/json/benchmark:json_parser_benchmark"],
)
