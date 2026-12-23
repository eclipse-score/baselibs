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

from __future__ import annotations

import argparse
import sys
from pathlib import Path

from tools.iwyu.lib.runner import run_iwyu


def build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description="Run Bazel IWYU analysis and collect reports into SARIF"
    )
    parser.add_argument(
        "--config",
        required=True,
        help="Bazel configuration, for example score-linux-x86_64",
    )
    parser.add_argument(
        "--output",
        required=True,
        type=Path,
        help="SARIF output filename or path",
    )
    parser.add_argument(
        "targets",
        nargs="*",
        default=["//..."],
        help="Bazel targets to analyze (default: //...)",
    )
    return parser


def parse_args(argv: list[str]) -> argparse.Namespace:
    return build_parser().parse_args(argv)


def main(argv: list[str] | None = None) -> int:
    args = parse_args(sys.argv[1:] if argv is None else argv)
    return run_iwyu(args.config, args.output, args.targets)
