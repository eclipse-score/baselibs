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

import unittest
from pathlib import Path

from tools.iwyu.lib import report
from tools.iwyu.lib.errors import CollectionError
from tools.iwyu.lib.paths import WorkspacePaths
from tools.iwyu.tests.test_support import WorkspaceTempDir


class ReportTest(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = WorkspaceTempDir()

    def tearDown(self) -> None:
        self.tmp.cleanup()

    def test_pinned_report_fixture(self) -> None:
        fixture = Path(__file__).parent.parent / "testdata" / "capability.h.iwyu.txt"
        results = report.parse_report(fixture, str(fixture), self.tmp.workspace)
        self.assertEqual([item["ruleId"] for item in results], ["iwyu.include.add"])

    def test_parse_add_remove_no_finding_and_error(self) -> None:
        path = self.tmp.workspace / "sample.txt"
        path.write_text(
            "score/os/example.cpp should add these lines:\n"
            "#include <cstdint>  // for uint32_t\n"
            "score/os/example.cpp should remove these lines:\n"
            "- #include <vector>  // for unused\n"
            "score/os/clean.cpp has correct #includes/fwd-decls\n",
            encoding="utf-8",
        )
        results = report.parse_report(path, "report.iwyu.txt", self.tmp.workspace)
        self.assertEqual(
            [item["ruleId"] for item in results],
            ["iwyu.include.add", "iwyu.include.remove"],
        )

    def test_parenthesized_no_finding_marker(self) -> None:
        path = self.tmp.workspace / "clean.txt"
        path.write_text(
            "(score/os/clean.h has correct #includes/fwd-decls)\n", encoding="utf-8"
        )
        self.assertEqual(
            report.parse_report(path, "clean.iwyu.txt", self.tmp.workspace), []
        )

    def test_warning_diagnostic_marker(self) -> None:
        path = self.tmp.workspace / "warning.txt"
        path.write_text(
            "Warning: No public header found to replace private.hpp\n", encoding="utf-8"
        )
        results = report.parse_report(path, "warning.iwyu.txt", self.tmp.workspace)
        self.assertEqual(results[0]["ruleId"], "iwyu.tool.warning")
        self.assertEqual(results[0]["level"], "warning")

    def test_compiler_diagnostic_source_context(self) -> None:
        path = self.tmp.workspace / "compiler-error.txt"
        path.write_text(
            "score/os/example.cpp:15:10: fatal error: 'missing.hpp' file not found\n"
            "   15 | #include <missing.hpp>\n"
            "      |          ^~~~~~~~~~~~~\n",
            encoding="utf-8",
        )
        results = report.parse_report(
            path, "compiler-error.iwyu.txt", self.tmp.workspace
        )
        self.assertEqual(results[0]["ruleId"], "iwyu.compiler.error")
        self.assertEqual(results[0]["level"], "error")
        loc = results[0]["locations"][0]["physicalLocation"]
        self.assertEqual(loc["artifactLocation"]["uri"], "score/os/example.cpp")
        self.assertEqual(loc["region"]["startLine"], 15)
        self.assertEqual(loc["region"]["startColumn"], 10)

    def test_compiler_warning_diagnostic(self) -> None:
        path = self.tmp.workspace / "compiler-warning.txt"
        path.write_text(
            "score/network/example.cpp:139:47: warning: cast from 'char *' to 'struct nlmsghdr *' [-Wcast-align]\n",
            encoding="utf-8",
        )
        results = report.parse_report(
            path, "compiler-warning.iwyu.txt", self.tmp.workspace
        )
        self.assertEqual(results[0]["ruleId"], "iwyu.compiler.warning")
        self.assertEqual(results[0]["level"], "warning")
        self.assertEqual(
            results[0]["locations"][0]["physicalLocation"]["region"]["startColumn"], 47
        )

    def test_absolute_compiler_diagnostic_without_workspace_source(self) -> None:
        path = self.tmp.workspace / "absolute-diagnostic.txt"
        path.write_text(
            "/usr/include/linux/netlink.h:105:7: error: invalid macro\n",
            encoding="utf-8",
        )
        results = report.parse_report(path, "absolute.iwyu.txt", self.tmp.workspace)
        self.assertEqual(results[0]["ruleId"], "iwyu.compiler.error")
        self.assertNotIn("locations", results[0])

    def test_compiler_note_diagnostic_context(self) -> None:
        path = self.tmp.workspace / "compiler-note.txt"
        path.write_text(
            "/usr/include/linux/netlink.h:105:7: note: expanded from macro 'NLMSG_NEXT'\n",
            encoding="utf-8",
        )
        self.assertEqual(
            report.parse_report(path, "compiler-note.iwyu.txt", self.tmp.workspace), []
        )

    def test_forward_declaration_context(self) -> None:
        path = self.tmp.workspace / "forward-declaration.txt"
        path.write_text(
            "score/example.h should remove these lines:\n"
            "- namespace score::example { class Example; }  // lines 31-32\n"
            "The full include-list for score/example.h:\n"
            "namespace score::example { class Example; }  // lines 31-32\n",
            encoding="utf-8",
        )
        self.assertEqual(
            report.parse_report(path, "forward.iwyu.txt", self.tmp.workspace), []
        )

    def test_compiler_error_and_malformed_report(self) -> None:
        path = self.tmp.workspace / "error.txt"
        path.write_text(
            "score/os/example.cpp should add these lines:\n"
            "score/os/example.cpp:10:3: fatal error: missing header\n",
            encoding="utf-8",
        )
        results = report.parse_report(path, "error.iwyu.txt", self.tmp.workspace)
        self.assertEqual(results[0]["ruleId"], "iwyu.compiler.error")
        self.assertIn("locations", results[0])

        path.write_text("unexpected text\n", encoding="utf-8")
        with self.assertRaises(CollectionError):
            report.parse_report(path, "malformed.iwyu.txt", self.tmp.workspace)

    def test_crlf_and_empty_report(self) -> None:
        path = self.tmp.workspace / "crlf.txt"
        path.write_bytes(
            b"score/os/example.cpp should add these lines:\r\n#include <cstdint> // for uint32_t\r\n"
        )
        results = report.parse_report(path, "crlf.iwyu.txt", self.tmp.workspace)
        self.assertEqual(len(results), 1)
        path.write_bytes(b"")
        self.assertEqual(
            report.parse_report(path, "empty.iwyu.txt", self.tmp.workspace), []
        )

    def test_iwyu_report_parser_class(self) -> None:
        path = self.tmp.workspace / "class-parser.txt"
        path.write_text(
            "score/os/example.cpp should add these lines:\n"
            "#include <cstdint>  // for uint32_t\n",
            encoding="utf-8",
        )
        parser = report.IwyuReportParser(
            WorkspacePaths(self.tmp.workspace, self.tmp.workspace)
        )
        results = parser.parse(path, "class-parser.iwyu.txt")
        self.assertEqual([item["ruleId"] for item in results], ["iwyu.include.add"])

        diagnostic = parser.compiler_diagnostic_result(
            "score/os/example.cpp:12:4: error: broken",
            "class-parser.iwyu.txt",
            "score/os/example.cpp",
        )
        assert diagnostic is not None
        region = diagnostic["locations"][0]["physicalLocation"]["region"]
        self.assertEqual(region["startLine"], 12)
        self.assertEqual(region["startColumn"], 4)
        self.assertEqual(
            report.execution_error_result("oops", "class-parser.iwyu.txt", None)[
                "ruleId"
            ],
            "iwyu.execution.error",
        )

    def test_execution_error_result_helper(self) -> None:
        result = report.execution_error_result(
            "collection failed", "collection.iwyu.txt", None
        )
        self.assertEqual(result["ruleId"], "iwyu.execution.error")
        self.assertEqual(result["level"], "error")

    def test_diagnostic_result_helper(self) -> None:
        result = report.diagnostic_result(
            "iwyu.tool.warning",
            "warning",
            "Warning: No public header found",
            "warning.iwyu.txt",
            None,
        )
        self.assertEqual(result["ruleId"], "iwyu.tool.warning")
        self.assertEqual(result["level"], "warning")


if __name__ == "__main__":
    unittest.main()
