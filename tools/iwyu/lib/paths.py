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
import re
from collections.abc import Iterable
from dataclasses import dataclass
from pathlib import Path
from urllib.parse import quote, unquote, urlparse

from tools.iwyu.lib.errors import CollectionError
from tools.iwyu.lib.models import ReportArtifact


@dataclass(frozen=True)
class WorkspacePaths:
    output_base: Path
    workspace_root: Path

    def normalize_source_path(self, value: str) -> str:
        return _normalized_source_path(value, self.workspace_root)

    def sarif_uri(self, source: str) -> str:
        return sarif_uri(source)

    def resolve_artifact_path(self, uri: str) -> Path:
        return _resolve_artifact_path(uri, self.output_base, self.workspace_root)


def canonical_directory(value: str, label: str) -> Path:
    path = Path(value).expanduser()
    if not path.is_absolute():
        raise CollectionError(f"{label} must be an absolute path")
    try:
        resolved = path.resolve(strict=True)
    except (OSError, RuntimeError) as error:
        raise CollectionError(f"cannot resolve {label} {value}: {error}") from error
    if not resolved.is_dir():
        raise CollectionError(f"{label} is not a directory: {value}")
    return resolved


def _normalized_source_path(value: str, workspace_root: Path | None) -> str:
    if "\\" in value:
        raise CollectionError(f"invalid source path: {value}")
    if not value or value.startswith("/") or re.match(r"^[A-Za-z]:", value):
        raise CollectionError(f"invalid source path: {value}")
    parts: list[str] = []
    for part in value.split("/"):
        if part == "" or part == ".":
            continue
        if part == "..":
            raise CollectionError(f"invalid source path: {value}")
        parts.append(part)
    normalized = "/".join(parts)
    if not normalized or normalized == ".":
        raise CollectionError(f"invalid source path: {value}")
    if workspace_root is not None:
        try:
            resolved = (workspace_root / normalized).resolve(strict=False)
        except (OSError, RuntimeError) as error:
            raise CollectionError(
                f"cannot resolve source path: {value}: {error}"
            ) from error
        try:
            resolved.relative_to(workspace_root)
        except ValueError as error:
            raise CollectionError(
                f"source path is outside workspace: {value}"
            ) from error
    return normalized


def normalized_source_path(value: str, workspace_root: Path | None = None) -> str:
    return _normalized_source_path(value, workspace_root)


def sarif_uri(path: str) -> str:
    return quote(path, safe="/")


def _resolve_artifact_path(uri: str, output_base: Path, workspace_root: Path) -> Path:
    parsed = urlparse(uri)
    if parsed.scheme == "file":
        if parsed.netloc:
            raise CollectionError(f"remote report artifact URI is unsupported: {uri}")
        artifact = Path(unquote(parsed.path))
    elif parsed.scheme == "":
        artifact = Path(uri)
        if not artifact.is_absolute():
            workspace_candidate = workspace_root / artifact
            if workspace_candidate.exists():
                artifact = workspace_candidate
            else:
                artifact = output_base / artifact
    else:
        raise CollectionError(f"unsupported report artifact URI: {uri}")
    if not artifact.is_absolute():
        artifact = output_base / artifact
    try:
        resolved = artifact.resolve(strict=True)
    except (OSError, RuntimeError) as error:
        raise CollectionError(
            f"cannot resolve report artifact {uri}: {error}"
        ) from error
    try:
        resolved.relative_to(output_base)
    except ValueError as error:
        raise CollectionError(
            f"report artifact is outside output base: {uri}"
        ) from error
    if not resolved.is_file():
        raise CollectionError(f"report artifact is not a readable file: {uri}")
    if not os.access(resolved, os.R_OK):
        raise CollectionError(f"report artifact is unreadable: {uri}")
    return resolved


def resolve_artifact_path(uri: str, output_base: Path, workspace_root: Path) -> Path:
    return _resolve_artifact_path(uri, output_base, workspace_root)


def deduplicate_artifacts(
    artifacts: Iterable[tuple[str, Path]],
) -> list[ReportArtifact]:
    unique: dict[Path, ReportArtifact] = {}
    for original, resolved in artifacts:
        unique.setdefault(resolved, ReportArtifact(original, resolved))
    return list(unique.values())
