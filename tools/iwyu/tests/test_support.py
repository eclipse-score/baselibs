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

import json
import tempfile
from pathlib import Path


class WorkspaceTempDir:
    def __init__(self) -> None:
        self.tempdir = tempfile.TemporaryDirectory()
        self.root = Path(self.tempdir.name)
        self.output_base = self.root / "output"
        self.output_base.mkdir()
        self.workspace = self.root / "workspace"
        self.workspace.mkdir()

    def cleanup(self) -> None:
        self.tempdir.cleanup()

    def write_bep(
        self, events: list[dict[str, object]], name: str = "build.jsonl"
    ) -> Path:
        path = self.root / name
        path.write_text(
            "".join(json.dumps(event) + "\n" for event in events), encoding="utf-8"
        )
        return path
