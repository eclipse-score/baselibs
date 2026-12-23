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

import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path
from typing import Protocol

from tools.iwyu.lib.bep import BepParser, NamedSetResolver
from tools.iwyu.lib.errors import CollectionError, EXIT_COLLECTION_ERROR
from tools.iwyu.lib.paths import WorkspacePaths, canonical_directory
from tools.iwyu.lib.report import IwyuReportParser
from tools.iwyu.lib.sarif import SarifBuilder, SarifWriter


def bazel_executable() -> str:
    configured = os.environ.get("BAZEL")
    if configured:
        return configured
    executable = shutil.which("bazelisk") or shutil.which("bazel")
    if executable is None:
        raise CollectionError("could not find bazelisk or bazel on PATH")
    return executable


class BazelCommand(Protocol):
    def run(self, args: list[str]) -> int: ...

    def info(self, key: str) -> str: ...


class SubprocessBazel:
    def __init__(
        self, executable: str | None = None, cwd: str | Path | None = None
    ) -> None:
        self.executable = bazel_executable() if executable is None else executable
        if cwd is None:
            cwd = os.environ.get("BUILD_WORKSPACE_DIRECTORY") or None
        self.cwd = Path(cwd) if cwd else None

    def run(self, args: list[str]) -> int:
        result = subprocess.run([self.executable, *args], check=False, cwd=self.cwd)
        return result.returncode

    def info(self, key: str) -> str:
        result = subprocess.run(
            [self.executable, "info", key],
            check=False,
            capture_output=True,
            text=True,
            cwd=self.cwd,
        )
        if result.returncode != 0:
            detail = result.stderr.strip() or f"bazel info {key} failed"
            raise CollectionError(detail)
        return result.stdout.strip()


class ReportCollector:
    def __init__(self, paths: WorkspacePaths) -> None:
        self.paths = paths

    def collect(self, bep_path: Path, sarif_path: Path) -> None:
        events = BepParser().parse(bep_path)
        artifacts = NamedSetResolver(self.paths).resolve(events)
        parser = IwyuReportParser(self.paths)
        builder = SarifBuilder()
        for original_path, report_path in artifacts:
            builder.add_results(parser.parse(report_path, original_path))
        SarifWriter().write(sarif_path, builder.to_dict())


class IwyuPipeline:
    def __init__(self, bazel: BazelCommand) -> None:
        self.bazel = bazel

    def run(
        self,
        config: str,
        sarif_path: Path,
        targets: list[str] | tuple[str, ...] | None = None,
    ) -> int:
        target_list = list(targets) if targets else ["//..."]
        with tempfile.TemporaryDirectory(prefix="iwyu-bep-") as temp_dir:
            bep_path = Path(temp_dir) / "build-events.jsonl"
            build_status = self.bazel.run(
                [
                    "build",
                    "--keep_going",
                    f"--config={config}",
                    "--config=iwyu",
                    f"--build_event_json_file={bep_path}",
                    "--",
                    *target_list,
                ]
            )
            output_base_value = self.bazel.info("output_base")
            workspace_root_value = self.bazel.info("workspace")
            paths = WorkspacePaths(
                output_base=canonical_directory(output_base_value, "--output-base"),
                workspace_root=canonical_directory(
                    workspace_root_value, "--workspace-root"
                ),
            )
            ReportCollector(paths).collect(bep_path, sarif_path)
            return build_status


def collect_reports(
    bep_path: Path, sarif_path: Path, output_base_value: str, workspace_root_value: str
) -> None:
    paths = WorkspacePaths(
        output_base=canonical_directory(output_base_value, "--output-base"),
        workspace_root=canonical_directory(workspace_root_value, "--workspace-root"),
    )
    ReportCollector(paths).collect(bep_path, sarif_path)


def run_iwyu(
    config: str, sarif_path: Path, targets: list[str] | tuple[str, ...] | None = None
) -> int:
    try:
        return IwyuPipeline(SubprocessBazel()).run(config, sarif_path, targets)
    except CollectionError as error:
        print(f"IWYU report collection failed: {error}", file=sys.stderr)
        return EXIT_COLLECTION_ERROR
    except OSError as error:
        print(f"IWYU report collection failed: {error}", file=sys.stderr)
        return EXIT_COLLECTION_ERROR
