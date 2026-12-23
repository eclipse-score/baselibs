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

import copy
import json
import os
from pathlib import Path

from tools.iwyu.lib.errors import CollectionError


class SarifBuilder:
    RULES = [
        {
            "id": "iwyu.include.add",
            "name": "Include add suggestion",
            "shortDescription": {"text": "IWYU recommends adding an include."},
            "defaultConfiguration": {"level": "warning"},
        },
        {
            "id": "iwyu.include.remove",
            "name": "Include removal suggestion",
            "shortDescription": {"text": "IWYU recommends removing an include."},
            "defaultConfiguration": {"level": "warning"},
        },
        {
            "id": "iwyu.compiler.error",
            "name": "Compiler error during IWYU analysis",
            "shortDescription": {
                "text": "The compiler frontend reported an error while IWYU analyzed a source file."
            },
            "defaultConfiguration": {"level": "error"},
        },
        {
            "id": "iwyu.compiler.warning",
            "name": "Compiler warning during IWYU analysis",
            "shortDescription": {
                "text": "The compiler frontend reported a warning while IWYU analyzed a source file."
            },
            "defaultConfiguration": {"level": "warning"},
        },
        {
            "id": "iwyu.tool.warning",
            "name": "IWYU tool warning",
            "shortDescription": {
                "text": "IWYU reported a non-diagnostic warning while collecting include information."
            },
            "defaultConfiguration": {"level": "warning"},
        },
        {
            "id": "iwyu.execution.error",
            "name": "IWYU execution error",
            "shortDescription": {"text": "IWYU could not complete include analysis."},
            "defaultConfiguration": {"level": "error"},
        },
    ]

    def __init__(self) -> None:
        self.results: list[dict[str, object]] = []
        self.suggestion_count = 0
        self.unique_suggestions: set[tuple[str, str, str]] = set()

    def add_result(self, result: dict[str, object]) -> None:
        self.results.append(result)
        if result["ruleId"] in ("iwyu.include.add", "iwyu.include.remove"):
            self.suggestion_count += 1
            locations = result.get("locations")
            if isinstance(locations, list) and locations:
                physical = locations[0].get("physicalLocation", {})
                uri = physical.get("artifactLocation", {}).get("uri")
                if isinstance(uri, str):
                    self.unique_suggestions.add(
                        (uri, str(result["ruleId"]), str(result["message"]["text"]))
                    )

    def add_results(self, results: list[dict[str, object]]) -> None:
        for result in results:
            self.add_result(result)

    def count_unique_suggestions(self) -> int:
        return len(self.unique_suggestions)

    def to_dict(self) -> dict[str, object]:
        return {
            "$schema": "https://json.schemastore.org/sarif-2.1.0.json",
            "version": "2.1.0",
            "runs": [
                {
                    "tool": {
                        "driver": {
                            "name": "IWYU",
                            "rules": copy.deepcopy(self.RULES),
                        }
                    },
                    "results": self.results,
                    "properties": {
                        "totalSuggestionOccurrences": self.suggestion_count,
                        "uniqueSuggestionCount": self.count_unique_suggestions(),
                    },
                }
            ],
        }


class SarifWriter:
    def write(self, path: Path, sarif: dict[str, object]) -> None:
        try:
            path.parent.mkdir(parents=True, exist_ok=True)
            temporary = path.with_name(path.name + ".tmp")
            temporary.write_text(json.dumps(sarif, indent=2) + "\n", encoding="utf-8")
            os.replace(temporary, path)
        except OSError as error:
            raise CollectionError(
                f"cannot write SARIF output {path}: {error}"
            ) from error


def build_sarif(results: list[dict[str, object]]) -> dict[str, object]:
    builder = SarifBuilder()
    builder.add_results(results)
    return builder.to_dict()


def write_sarif(path: Path, sarif: dict[str, object]) -> None:
    SarifWriter().write(path, sarif)
