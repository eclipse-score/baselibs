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

# MISRA C++:2023 analysis of a traced build:
#   bazel run //quality/static_analysis:codeql -- --output-prefix=codeql-linux
#   bazel run //quality/static_analysis:codeql -- --build-config=score-qnx-x86_64 --output-prefix=codeql-qnx
codeql_analysis(
    name = "codeql",
    targets = ["//score/bitmanipulation/..."],
    build_configs = ["codeql"],
    coding_standards_config = "coding-standards.yml",
    exclude_testonly = True,
    keep_going = True,
)
