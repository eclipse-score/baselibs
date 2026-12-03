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
"""Temporary, not for merging: like sca_testonly.py, but the build before the
replay only creates the compilation prerequisites (generated sources and headers,
external repositories, toolchain) instead of building the targets completely.
"""

from score_codeql import bazel, compile_commands_filter
from score_codeql.cli import main

compile_commands_filter.EXCLUDE_GLOBS[:] = [
    glob for glob in compile_commands_filter.EXCLUDE_GLOBS if glob in ("**/external/**", "**/third_party/**")
]

_build_flags = bazel.build_flags


def _prerequisites_only(force_rebuild: bool) -> list[str]:
    return [*_build_flags(force_rebuild), "--output_groups=compilation_prerequisites_INTERNAL_"]


bazel.build_flags = _prerequisites_only

if __name__ == "__main__":
    raise SystemExit(main())
