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

from tools.iwyu.lib import bep
from tools.iwyu.lib.errors import CollectionError
from tools.iwyu.lib.paths import WorkspacePaths
from tools.iwyu.tests.test_support import WorkspaceTempDir


class BepTest(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = WorkspaceTempDir()

    def tearDown(self) -> None:
        self.tmp.cleanup()

    def test_success_and_failed_terminal_matrix(self) -> None:
        success = self.tmp.write_bep(
            [
                {
                    "id": {"buildFinished": {}},
                    "finished": {"exitCode": {"name": "SUCCESS", "code": 0}},
                }
            ],
            "success.jsonl",
        )
        bep.parse_bep(success)

        failure = self.tmp.write_bep(
            [
                {
                    "id": {"buildFinished": {}},
                    "finished": {
                        "exitCode": {"name": "ANALYSIS_FAILURE", "code": 7},
                        "overallSuccess": False,
                    },
                }
            ],
            "failure.jsonl",
        )
        bep.parse_bep(failure)

        inconsistent = self.tmp.write_bep(
            [
                {
                    "id": {"buildFinished": {}},
                    "finished": {"exitCode": {"name": "SUCCESS", "code": 1}},
                }
            ],
            "inconsistent.jsonl",
        )
        with self.assertRaises(CollectionError):
            bep.parse_bep(inconsistent)

    def test_trailing_events_malformed_bep_and_boolean_exit_code(self) -> None:
        trailing = self.tmp.write_bep(
            [
                {
                    "id": {"buildFinished": {}},
                    "finished": {"exitCode": {"name": "SUCCESS", "code": 0}},
                },
                {"id": {"targetCompleted": {"label": "//late"}}},
            ]
        )
        with self.assertRaises(CollectionError):
            bep.parse_bep(trailing)

        malformed = self.tmp.root / "malformed.jsonl"
        malformed.write_text("{not-json}\n", encoding="utf-8")
        with self.assertRaises(CollectionError):
            bep.parse_bep(malformed)

        bad_bool = self.tmp.write_bep(
            [
                {
                    "id": {"buildFinished": {}},
                    "finished": {"exitCode": {"name": "SUCCESS", "code": False}},
                },
            ],
            "bool.jsonl",
        )
        with self.assertRaises(CollectionError):
            bep.parse_bep(bad_bool)

    def test_action_artifacts_exclude_stale_reports(self) -> None:
        stale = self.tmp.output_base / "bazel-out/k8/stale.iwyu.txt"
        stale.parent.mkdir(parents=True)
        stale.write_text("", encoding="utf-8")
        report = self.tmp.output_base / "bazel-out/k8/current.iwyu.txt"
        report.write_text("", encoding="utf-8")
        events = bep.parse_bep(
            self.tmp.write_bep(
                [
                    {
                        "id": {
                            "actionCompleted": {
                                "primaryOutput": "bazel-out/k8/current.iwyu.txt"
                            }
                        },
                        "action": {"type": "iwyu"},
                    },
                    {
                        "id": {"buildFinished": {}},
                        "finished": {"exitCode": {"name": "SUCCESS", "code": 0}},
                    },
                ]
            )
        )
        artifacts = bep.resolve_named_set_event(
            events, {}, self.tmp.output_base, self.tmp.workspace
        )
        self.assertEqual(
            [original for original, _ in artifacts], ["bazel-out/k8/current.iwyu.txt"]
        )

    def test_named_sets_cycle_and_explicit_report_group(self) -> None:
        report = self.tmp.output_base / "report.iwyu.txt"
        report.write_text("", encoding="utf-8")
        events = [
            {
                "id": {"targetCompleted": {"label": "//example"}},
                "completed": {
                    "outputGroup": [{"name": "report", "fileSets": [{"id": "top"}]}]
                },
            },
            {
                "id": {"namedSetOfFiles": {"id": "top"}},
                "namedSetOfFiles": {"fileSets": [{"id": "nested"}]},
            },
            {
                "id": {"namedSetOfFiles": {"id": "nested"}},
                "namedSetOfFiles": {
                    "files": [{"name": "report.txt", "uri": "file://" + str(report)}]
                },
            },
            {
                "id": {"buildFinished": {}},
                "finished": {"exitCode": {"name": "SUCCESS", "code": 0}},
            },
        ]
        artifacts = bep.resolve_named_set_event(
            events, {}, self.tmp.output_base, self.tmp.workspace
        )
        self.assertEqual(len(artifacts), 1)

        cycle = [
            {
                "id": {"targetCompleted": {"label": "//example"}},
                "completed": {
                    "outputGroup": [{"name": "report", "fileSets": [{"id": "a"}]}]
                },
            },
            {
                "id": {"namedSetOfFiles": {"id": "a"}},
                "namedSetOfFiles": {"fileSets": [{"id": "a"}]},
            },
        ]
        with self.assertRaises(CollectionError):
            bep.resolve_named_set_event(
                cycle, {}, self.tmp.output_base, self.tmp.workspace
            )

    def test_explicit_report_group_never_falls_back(self) -> None:
        empty_group = [
            {
                "id": {"targetCompleted": {"label": "//example"}},
                "completed": {"outputGroup": [{"name": "report", "fileSets": []}]},
            },
            {
                "id": {
                    "actionCompleted": {
                        "primaryOutput": "bazel-out/k8/fallback.iwyu.txt"
                    }
                },
                "action": {"type": "iwyu"},
            },
        ]
        with self.assertRaises(CollectionError):
            bep.resolve_named_set_event(
                empty_group, {}, self.tmp.output_base, self.tmp.workspace
            )

    def test_pinned_focused_bep_fixture(self) -> None:
        fixture_dir = Path(__file__).parent.parent / "testdata"
        events = bep.parse_bep(fixture_dir / "focused_bep.jsonl")
        artifact_path = (
            self.tmp.output_base
            / "bazel-out/k8-fastbuild/bin/score/os/capability.score%2Fos%2Fcapability.h.iwyu.txt"
        )
        artifact_path.parent.mkdir(parents=True)
        artifact_path.write_text(
            (fixture_dir / "capability.h.iwyu.txt").read_text(encoding="utf-8"),
            encoding="utf-8",
        )
        artifacts = bep.resolve_named_set_event(
            events, {}, self.tmp.output_base, self.tmp.workspace
        )
        self.assertEqual(len(artifacts), 1)
        self.assertTrue(artifacts[0][0].endswith(".iwyu.txt"))

    def test_bep_parser_class(self) -> None:
        path = self.tmp.write_bep(
            [
                {
                    "id": {"buildFinished": {}},
                    "finished": {"exitCode": {"name": "SUCCESS", "code": 0}},
                }
            ]
        )
        events = bep.BepParser().parse(path)
        self.assertEqual(len(events), 1)

    def test_named_set_resolver_class(self) -> None:
        report = self.tmp.output_base / "bazel-out/k8/class-report.iwyu.txt"
        report.parent.mkdir(parents=True)
        report.write_text("", encoding="utf-8")
        path = self.tmp.write_bep(
            [
                {
                    "id": {
                        "actionCompleted": {
                            "primaryOutput": "bazel-out/k8/class-report.iwyu.txt"
                        }
                    },
                    "action": {"type": "iwyu"},
                },
                {
                    "id": {"buildFinished": {}},
                    "finished": {"exitCode": {"name": "SUCCESS", "code": 0}},
                },
            ]
        )
        resolver = bep.NamedSetResolver(
            WorkspacePaths(self.tmp.output_base, self.tmp.workspace)
        )
        artifacts = resolver.resolve(bep.BepParser().parse(path))
        self.assertEqual(
            [artifact.original_uri for artifact in artifacts],
            ["bazel-out/k8/class-report.iwyu.txt"],
        )


if __name__ == "__main__":
    unittest.main()
