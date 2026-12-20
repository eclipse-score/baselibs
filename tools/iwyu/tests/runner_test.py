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
import os
import unittest
from pathlib import Path

from tools.iwyu.lib import runner
from tools.iwyu.lib.errors import CollectionError
from tools.iwyu.lib.paths import WorkspacePaths
from tools.iwyu.tests.test_support import WorkspaceTempDir


class FakeBazel:
    def __init__(self, output_base: Path, workspace: Path, status: int = 0) -> None:
        self.output_base = output_base
        self.workspace = workspace
        self.status = status
        self.build_args: list[str] = []

    def run(self, args: list[str]) -> int:
        self.build_args = args
        bep_arg = next(
            arg for arg in args if arg.startswith("--build_event_json_file=")
        )
        bep_path = Path(bep_arg.split("=", 1)[1])
        exit_name = "SUCCESS" if self.status == 0 else "BUILD_FAILURE"
        exit_code = 0 if self.status == 0 else 1
        event = {
            "id": {"buildFinished": {}},
            "finished": {"exitCode": {"name": exit_name, "code": exit_code}},
        }
        bep_path.write_text(json.dumps(event) + "\n", encoding="utf-8")
        return self.status

    def info(self, key: str) -> str:
        return str(self.output_base if key == "output_base" else self.workspace)


class RunnerTest(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = WorkspaceTempDir()

    def tearDown(self) -> None:
        self.tmp.cleanup()

    def test_collect_reports_uses_bep_artifacts_only(self) -> None:
        stale = self.tmp.output_base / "bazel-out/k8/stale.iwyu.txt"
        stale.parent.mkdir(parents=True)
        stale.write_text("unexpected\n", encoding="utf-8")
        current = self.tmp.output_base / "bazel-out/k8/current.iwyu.txt"
        current.write_text(
            "score/os/clean.h has correct #includes/fwd-decls\n", encoding="utf-8"
        )
        bep = self.tmp.write_bep(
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
        output = self.tmp.root / "out.sarif"
        runner.collect_reports(
            bep, output, str(self.tmp.output_base), str(self.tmp.workspace)
        )
        self.assertTrue(output.exists())

    def test_sarif_write_failure_returns_collection_status(self) -> None:
        destination = self.tmp.root / "sarif-output"
        destination.mkdir()
        bep = self.tmp.write_bep(
            [
                {
                    "id": {"buildFinished": {}},
                    "finished": {"exitCode": {"name": "SUCCESS", "code": 0}},
                },
            ]
        )
        with self.assertRaises(CollectionError):
            runner.collect_reports(
                bep, destination, str(self.tmp.output_base), str(self.tmp.workspace)
            )

    def test_report_collector_class(self) -> None:
        current = self.tmp.output_base / "bazel-out/k8/class-current.iwyu.txt"
        current.parent.mkdir(parents=True)
        current.write_text(
            "score/os/clean.h has correct #includes/fwd-decls\n", encoding="utf-8"
        )
        bep = self.tmp.write_bep(
            [
                {
                    "id": {
                        "actionCompleted": {
                            "primaryOutput": "bazel-out/k8/class-current.iwyu.txt"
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
        output = self.tmp.root / "class-collector.sarif"
        collector = runner.ReportCollector(
            WorkspacePaths(self.tmp.output_base, self.tmp.workspace)
        )
        collector.collect(bep, output)
        self.assertTrue(output.exists())

    def test_subprocess_bazel_class(self) -> None:
        fake = self.tmp.root / "bazel"
        fake.write_text(
            "#!/usr/bin/env python3\n"
            "import os\n"
            "import sys\n"
            "from pathlib import Path\n"
            "Path(os.environ['FAKE_CWD_LOG']).write_text(os.getcwd(), encoding='utf-8')\n"
            "if sys.argv[1] == 'info':\n"
            f"    print({str(self.tmp.output_base)!r} if sys.argv[2] == 'output_base' else {str(self.tmp.workspace)!r})\n"
            "    raise SystemExit(0)\n"
            "raise SystemExit(0)\n",
            encoding="utf-8",
        )
        fake.chmod(0o755)
        cwd_log = self.tmp.root / "cwd.txt"
        previous = os.environ.get("FAKE_CWD_LOG")
        os.environ["FAKE_CWD_LOG"] = str(cwd_log)
        try:
            bazel = runner.SubprocessBazel(str(fake), cwd=self.tmp.workspace)
            self.assertEqual(bazel.info("output_base"), str(self.tmp.output_base))
            self.assertEqual(bazel.run(["info", "workspace"]), 0)
        finally:
            if previous is None:
                os.environ.pop("FAKE_CWD_LOG", None)
            else:
                os.environ["FAKE_CWD_LOG"] = previous
        self.assertEqual(cwd_log.read_text(encoding="utf-8"), str(self.tmp.workspace))

    def test_subprocess_bazel_uses_build_workspace_directory(self) -> None:
        previous = os.environ.get("BUILD_WORKSPACE_DIRECTORY")
        os.environ["BUILD_WORKSPACE_DIRECTORY"] = str(self.tmp.workspace)
        try:
            bazel = runner.SubprocessBazel("bazel")
        finally:
            if previous is None:
                os.environ.pop("BUILD_WORKSPACE_DIRECTORY", None)
            else:
                os.environ["BUILD_WORKSPACE_DIRECTORY"] = previous
        self.assertEqual(bazel.cwd, self.tmp.workspace)

    def test_iwyu_pipeline_class(self) -> None:
        fake = FakeBazel(self.tmp.output_base, self.tmp.workspace, status=3)
        output = self.tmp.root / "pipeline.sarif"
        status = runner.IwyuPipeline(fake).run("score-linux-x86_64", output)
        self.assertEqual(status, 3)
        self.assertTrue(output.exists())
        self.assertIn("--config=score-linux-x86_64", fake.build_args)
        self.assertIn("--config=iwyu", fake.build_args)
        self.assertEqual(fake.build_args[-2:], ["--", "//..."])

        output = self.tmp.root / "pipeline-target.sarif"
        status = runner.IwyuPipeline(fake).run(
            "score-linux-x86_64", output, ["//score/os:capability"]
        )
        self.assertEqual(status, 3)
        self.assertEqual(fake.build_args[-2:], ["--", "//score/os:capability"])


if __name__ == "__main__":
    unittest.main()
