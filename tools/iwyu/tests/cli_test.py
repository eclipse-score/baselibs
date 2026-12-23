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
import subprocess
import sys
import unittest
from pathlib import Path

from tools.iwyu.lib import cli
from tools.iwyu.tests.test_support import WorkspaceTempDir


class CliTest(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = WorkspaceTempDir()

    def tearDown(self) -> None:
        self.tmp.cleanup()

    def test_parse_args_and_main_delegation(self) -> None:
        args = cli.parse_args(
            ["--config", "score-linux-x86_64", "--output", "out.sarif"]
        )
        self.assertEqual(args.config, "score-linux-x86_64")
        self.assertEqual(args.output, Path("out.sarif"))
        self.assertEqual(args.targets, ["//..."])

    def test_build_parser(self) -> None:
        args = cli.build_parser().parse_args(
            ["--config", "custom", "--output", "x.sarif", "//score/os:capability"]
        )
        self.assertEqual(args.config, "custom")
        self.assertEqual(args.output, Path("x.sarif"))
        self.assertEqual(args.targets, ["//score/os:capability"])

    def test_runner_status_matrix(self) -> None:
        fake_bin = self.tmp.root / "fake-bin"
        fake_bin.mkdir()
        fake_bazel = fake_bin / "bazelisk"
        fake_bazel.write_text(
            """#!/usr/bin/env python3
import json
import os
import sys
from pathlib import Path

args = sys.argv[1:]
if args[:1] == ["info"]:
    key = args[1]
    print(os.environ["FAKE_OUTPUT_BASE" if key == "output_base" else "FAKE_WORKSPACE"])
    raise SystemExit(0)
if args[:1] == ["build"]:
    expected_targets = os.environ.get("FAKE_EXPECT_TARGETS", "//...").split()
    actual_targets = []
    if "--" in args:
        actual_targets = args[args.index("--") + 1 :]
    if (
        "--config=score-linux-x86_64" not in args
        or "--config=iwyu" not in args
        or actual_targets != expected_targets
    ):
        raise SystemExit(65)
    bep_arg = next(arg for arg in args if arg.startswith("--build_event_json_file="))
    bep = Path(bep_arg.split("=", 1)[1])
    if os.environ.get("FAKE_BEP_INVALID") == "1":
        bep.write_text("{invalid json}\\n", encoding="utf-8")
    else:
        status = int(os.environ.get("FAKE_BAZEL_STATUS", "0"))
        exit_name = "SUCCESS" if status == 0 else "BUILD_FAILURE"
        exit_code = 0 if status == 0 else 1
        event = {"id": {"buildFinished": {}}, "finished": {"exitCode": {"name": exit_name, "code": exit_code}}}
        bep.write_text(json.dumps(event) + "\\n", encoding="utf-8")
    raise SystemExit(int(os.environ.get("FAKE_BAZEL_STATUS", "0")))
raise SystemExit(64)
""",
            encoding="utf-8",
        )
        fake_bazel.chmod(0o755)
        fake_output_base = self.tmp.root / "fake-output"
        fake_workspace = self.tmp.root / "fake-workspace"
        fake_output_base.mkdir()
        fake_workspace.mkdir()
        sarif_output = self.tmp.root / "generated.sarif"

        command = [
            sys.executable,
            "-c",
            (
                "import sys; from pathlib import Path; "
                "sys.path.insert(0, str(Path.cwd())); "
                "from tools.iwyu.lib.cli import main; raise SystemExit(main())"
            ),
            "--config",
            "score-linux-x86_64",
            "--output",
            str(sarif_output),
            "//score/os:capability",
        ]
        for build_status, invalid_bep, expected in (
            (0, "0", 0),
            (1, "0", 1),
            (0, "1", 2),
            (1, "1", 2),
        ):
            with self.subTest(build_status=build_status, invalid_bep=invalid_bep):
                env = os.environ.copy()
                env.update(
                    {
                        "BAZEL": str(fake_bazel),
                        "PATH": f"{fake_bin}{os.pathsep}{env['PATH']}",
                        "FAKE_OUTPUT_BASE": str(fake_output_base),
                        "FAKE_WORKSPACE": str(fake_workspace),
                        "FAKE_BAZEL_STATUS": str(build_status),
                        "FAKE_BEP_INVALID": invalid_bep,
                        "FAKE_EXPECT_TARGETS": "//score/os:capability",
                    }
                )
                completed = subprocess.run(
                    command,
                    check=False,
                    capture_output=True,
                    text=True,
                    env=env,
                )
                self.assertEqual(
                    completed.returncode,
                    expected,
                    f"stdout: {completed.stdout}\nstderr: {completed.stderr}",
                )

        output_is_directory = self.tmp.root / "directory-output"
        output_is_directory.mkdir()
        env = os.environ.copy()
        env.update(
            {
                "BAZEL": str(fake_bazel),
                "PATH": f"{fake_bin}{os.pathsep}{env['PATH']}",
                "FAKE_OUTPUT_BASE": str(fake_output_base),
                "FAKE_WORKSPACE": str(fake_workspace),
                "FAKE_BAZEL_STATUS": "0",
                "FAKE_BEP_INVALID": "0",
                "FAKE_EXPECT_TARGETS": "//...",
            }
        )
        completed = subprocess.run(
            [
                sys.executable,
                "-c",
                (
                    "import sys; from pathlib import Path; "
                    "sys.path.insert(0, str(Path.cwd())); "
                    "from tools.iwyu.lib.cli import main; raise SystemExit(main())"
                ),
                "--config",
                "score-linux-x86_64",
                "--output",
                str(output_is_directory),
            ],
            check=False,
            capture_output=True,
            text=True,
            env=env,
        )
        self.assertEqual(completed.returncode, 2)


if __name__ == "__main__":
    unittest.main()
