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
    name = "codeql_lint",
    build_configs = ["codeql"],
    keep_going = True,
    targets = _TARGETS,
)

codeql_analysis(
    name = "codeql_lint_qnx",
    build_configs = ["codeql-qnx"],
    # Apply the experiment filter only to the QNX analysis.
    codescanning_config = ":codeql-qnx-experiment.yaml",
    keep_going = True,
    targets = _TARGETS,
)
