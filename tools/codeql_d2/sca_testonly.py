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
"""Temporary, not for merging: the replay analysis of eclipse-score/tools#69
without its path heuristics for test code.

The caller passes the non-testonly C/C++ targets (from `bazel query`) and
`--no-auto-exclude`. This entry point drops the test and mock globs from the
compile-commands filter and keeps the external/ and third_party/ globs.
"""

from score_codeql import compile_commands_filter
from score_codeql.cli import main

compile_commands_filter.EXCLUDE_GLOBS[:] = [
    glob for glob in compile_commands_filter.EXCLUDE_GLOBS if glob in ("**/external/**", "**/third_party/**")
]

if __name__ == "__main__":
    raise SystemExit(main())
