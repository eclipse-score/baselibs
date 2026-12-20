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

from dataclasses import dataclass, field
from enum import Enum
from pathlib import Path
from typing import NamedTuple


class ReportArtifact(NamedTuple):
    original_uri: str
    path: Path


class ReportSection(Enum):
    NONE = ""
    ADD = "iwyu.include.add"
    REMOVE = "iwyu.include.remove"


@dataclass
class ReportParseState:
    original_path: str
    source: str | None = None
    section: ReportSection = ReportSection.NONE
    results: list[dict[str, object]] = field(default_factory=list)

    def clear_section(self) -> None:
        self.source = None
        self.section = ReportSection.NONE
