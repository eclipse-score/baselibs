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
import unittest

from tools.iwyu.lib import sarif
from tools.iwyu.lib.report import suggestion_result
from tools.iwyu.tests.test_support import WorkspaceTempDir


class SarifTest(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = WorkspaceTempDir()

    def tearDown(self) -> None:
        self.tmp.cleanup()

    def test_empty_report_and_exact_sarif_shape(self) -> None:
        sarif_doc = sarif.build_sarif([])
        run = sarif_doc["runs"][0]
        self.assertEqual(
            sarif_doc["$schema"], "https://json.schemastore.org/sarif-2.1.0.json"
        )
        self.assertEqual(sarif_doc["version"], "2.1.0")
        self.assertEqual(
            [rule["id"] for rule in run["tool"]["driver"]["rules"]],
            [
                "iwyu.include.add",
                "iwyu.include.remove",
                "iwyu.compiler.error",
                "iwyu.compiler.warning",
                "iwyu.tool.warning",
                "iwyu.execution.error",
            ],
        )
        self.assertEqual(run["properties"]["totalSuggestionOccurrences"], 0)
        self.assertEqual(run["properties"]["uniqueSuggestionCount"], 0)

    def test_duplicate_suggestions_and_rule_descriptors(self) -> None:
        results = [
            suggestion_result(
                "score/os/example.cpp",
                "iwyu.include.add",
                "#include <cstdint>",
                "one.iwyu.txt",
            ),
            suggestion_result(
                "score/os/example.cpp",
                "iwyu.include.add",
                "#include <cstdint>",
                "two.iwyu.txt",
            ),
        ]
        run = sarif.build_sarif(results)["runs"][0]
        self.assertEqual(run["properties"]["totalSuggestionOccurrences"], 2)
        self.assertEqual(run["properties"]["uniqueSuggestionCount"], 1)
        rules = run["tool"]["driver"]["rules"]
        self.assertEqual(
            [(rule["id"], rule["defaultConfiguration"]["level"]) for rule in rules],
            [
                ("iwyu.include.add", "warning"),
                ("iwyu.include.remove", "warning"),
                ("iwyu.compiler.error", "error"),
                ("iwyu.compiler.warning", "warning"),
                ("iwyu.tool.warning", "warning"),
                ("iwyu.execution.error", "error"),
            ],
        )

    def test_sarif_builder_and_writer(self) -> None:
        builder = sarif.SarifBuilder()
        builder.add_results(
            [
                suggestion_result(
                    "score/os/example.cpp",
                    "iwyu.include.add",
                    "#include <cstdint>",
                    "one.iwyu.txt",
                )
            ]
        )
        document = builder.to_dict()
        run = document["runs"][0]
        self.assertEqual(run["properties"]["totalSuggestionOccurrences"], 1)
        self.assertEqual(run["properties"]["uniqueSuggestionCount"], 1)

        output = self.tmp.root / "builder.sarif"
        sarif.SarifWriter().write(output, document)
        self.assertEqual(json.loads(output.read_text(encoding="utf-8")), document)


if __name__ == "__main__":
    unittest.main()
