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

from tools.iwyu.lib import paths
from tools.iwyu.lib.errors import CollectionError
from tools.iwyu.tests.test_support import WorkspaceTempDir


class PathsTest(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = WorkspaceTempDir()

    def tearDown(self) -> None:
        self.tmp.cleanup()

    def test_workspace_paths_methods(self) -> None:
        workspace_paths = paths.WorkspacePaths(
            output_base=self.tmp.output_base, workspace_root=self.tmp.workspace
        )
        report = self.tmp.output_base / "report.iwyu.txt"
        report.write_text("", encoding="utf-8")
        self.assertEqual(
            workspace_paths.normalize_source_path("foo//bar.cpp"), "foo/bar.cpp"
        )
        self.assertEqual(
            workspace_paths.sarif_uri("foo/bar%2Fname.cpp"), "foo/bar%252Fname.cpp"
        )
        self.assertEqual(
            workspace_paths.resolve_artifact_path(str(report)), report.resolve()
        )

    def test_source_normalization_and_percent_encoding(self) -> None:
        self.assertEqual(
            paths.normalized_source_path("foo//bar.cpp/", self.tmp.workspace),
            "foo/bar.cpp",
        )
        self.assertEqual(
            paths.normalized_source_path("foo//bar%2Fname.cpp", self.tmp.workspace),
            "foo/bar%2Fname.cpp",
        )
        self.assertEqual(paths.sarif_uri("foo/bar%2Fname.cpp"), "foo/bar%252Fname.cpp")
        for invalid in ("", ".", "/abs.cpp", "../bar.cpp", "C:\\\\bar.cpp"):
            with self.subTest(invalid=invalid):
                with self.assertRaises(CollectionError):
                    paths.normalized_source_path(invalid, self.tmp.workspace)

    def test_missing_and_non_directory_roots_return_collection_error(self) -> None:
        missing = self.tmp.root / "missing"
        with self.assertRaises(CollectionError):
            paths.canonical_directory(str(missing), "--output-base")
        file_root = self.tmp.root / "file-root"
        file_root.write_text("x", encoding="utf-8")
        with self.assertRaises(CollectionError):
            paths.canonical_directory(str(file_root), "--workspace-root")

    def test_artifact_path_boundaries_and_symlinks(self) -> None:
        outside = self.tmp.root / "outside.iwyu.txt"
        outside.write_text("", encoding="utf-8")
        with self.assertRaises(CollectionError):
            paths.resolve_artifact_path(
                str(outside), self.tmp.output_base, self.tmp.workspace
            )

        link = self.tmp.output_base / "escape.iwyu.txt"
        link.symlink_to(outside)
        with self.assertRaises(CollectionError):
            paths.resolve_artifact_path(
                str(link), self.tmp.output_base, self.tmp.workspace
            )

        loop_a = self.tmp.output_base / "loop-a"
        loop_b = self.tmp.output_base / "loop-b"
        loop_a.symlink_to(loop_b)
        loop_b.symlink_to(loop_a)
        with self.assertRaises(CollectionError):
            paths.canonical_directory(str(loop_a), "--output-base")

    def test_remote_uri_and_directory_rejected(self) -> None:
        with self.assertRaises(CollectionError):
            paths.resolve_artifact_path(
                "file://remote-host/report.iwyu.txt",
                self.tmp.output_base,
                self.tmp.workspace,
            )
        directory = self.tmp.output_base / "directory.iwyu.txt"
        directory.mkdir()
        with self.assertRaises(CollectionError):
            paths.resolve_artifact_path(
                str(directory), self.tmp.output_base, self.tmp.workspace
            )


if __name__ == "__main__":
    unittest.main()
