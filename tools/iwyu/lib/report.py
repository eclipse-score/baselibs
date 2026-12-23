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

import re
from pathlib import Path

from tools.iwyu.lib.errors import CollectionError
from tools.iwyu.lib.models import ReportParseState, ReportSection
from tools.iwyu.lib.paths import WorkspacePaths, sarif_uri

HEADING_PATTERN = re.compile(r"^(.+?) should (add|remove) these lines:$")
FULL_LIST_PATTERN = re.compile(r"^The full include-list for (.+?):$")
NO_FINDING_PATTERN = re.compile(r"^\(?(.+) has correct #includes/fwd-decls\)?$")
ADD_INCLUDE_PATTERN = re.compile(r'^#include\s+[<"][^>"\n]+[">](?:\s+//.*)?$')
REMOVE_INCLUDE_PATTERN = re.compile(r'^- #include\s+[<"][^>"\n]+[">](?:\s+//.*)?$')
FULL_INCLUDE_PATTERN = re.compile(r'^#include\s+[<"][^>"\n]+[">](?:\s+//.*)?$')
FULL_FORWARD_DECL_PATTERN = re.compile(
    r"^(?:namespace\b|template\b|(?:class|struct|enum|union)\b).*// lines \d+(?:-\d+)?$"
)
REMOVE_FORWARD_DECL_PATTERN = re.compile(
    r"^- (?:namespace\b|template\b|(?:class|struct|enum|union)\b).*// lines \d+(?:-\d+)?$"
)
ERROR_PATTERN = re.compile(
    r"(?:^|:\d+(?::\d+)?:?\s*)(?:fatal\s+)?error:\s*.+", re.IGNORECASE
)
WARNING_PATTERN = re.compile(r"^Warning:\s+.+$", re.IGNORECASE)
COMPILER_DIAGNOSTIC_PATTERN = re.compile(
    r"^(?P<path>.+?):(?P<line>\d+)(?::(?P<column>\d+))?:\s*(?P<severity>fatal error|error|warning):\s*(?P<message>.+)$",
    re.IGNORECASE,
)
COMPILER_NOTE_PATTERN = re.compile(r"^.+:\d+(?::\d+)?: note:\s*.+$")
COMPILER_SOURCE_LINE_PATTERN = re.compile(r"^\s*\d+\s*\|.*$")
COMPILER_CARET_PATTERN = re.compile(r"^\s*\|\s*\^.*$")
COMPILER_UNDERLINE_PATTERN = re.compile(r"^\s*\|.*~.*$")
COMPILER_BAR_CONTEXT_PATTERN = re.compile(r"^\s*\|\s+\S.*$")


class IwyuReportParser:
    def __init__(self, paths: WorkspacePaths) -> None:
        self.paths = paths

    def parse(self, path: Path, original_path: str) -> list[dict[str, object]]:
        text = self._read_report(path, original_path)
        if text == "":
            return []

        state = ReportParseState(original_path=original_path)
        for line in text.splitlines():
            if line == "" or line == "---":
                continue
            if self._handle_heading(line, state):
                continue
            if self._handle_section_end(line, state):
                continue
            if self._handle_compiler_diagnostic(line, state):
                continue
            if self._handle_error_or_warning(line, state):
                continue
            if self._handle_compiler_context(line):
                continue
            if self._handle_add_line(line, state):
                continue
            if self._handle_remove_line(line, state):
                continue
            if self._handle_full_list_context(line):
                continue
            raise CollectionError(
                f"unrecognized text in IWYU report {original_path}: {line}"
            )
        return state.results

    def compiler_diagnostic_result(
        self, line: str, original_path: str, current_source: str | None
    ) -> dict[str, object] | None:
        match = COMPILER_DIAGNOSTIC_PATTERN.match(line)
        if match is None:
            return None
        source = self.diagnostic_source(match.group("path"), current_source)
        severity = match.group("severity").lower()
        rule_id = (
            "iwyu.compiler.warning" if severity == "warning" else "iwyu.compiler.error"
        )
        level = "warning" if severity == "warning" else "error"
        result = self.diagnostic_result(
            rule_id, level, line.strip(), original_path, source
        )
        if source is not None:
            locations = result.get("locations")
            assert isinstance(locations, list)
            physical_location = locations[0]["physicalLocation"]
            region: dict[str, object] = {"startLine": int(match.group("line"))}
            column = match.group("column")
            if column is not None:
                region["startColumn"] = int(column)
            physical_location["region"] = region
        return result

    def diagnostic_source(
        self, raw_path: str, current_source: str | None
    ) -> str | None:
        try:
            return self.paths.normalize_source_path(raw_path.strip())
        except CollectionError:
            return current_source

    @staticmethod
    def diagnostic_result(
        rule_id: str,
        level: str,
        message: str,
        original_path: str,
        source: str | None,
    ) -> dict[str, object]:
        result: dict[str, object] = {
            "ruleId": rule_id,
            "level": level,
            "message": {"text": message},
            "properties": {"originalReportPath": original_path},
        }
        if source is not None:
            result["locations"] = [
                {"physicalLocation": {"artifactLocation": {"uri": sarif_uri(source)}}}
            ]
        return result

    @classmethod
    def execution_error_result(
        cls, message: str, original_path: str, source: str | None
    ) -> dict[str, object]:
        return cls.diagnostic_result(
            "iwyu.execution.error", "error", message, original_path, source
        )

    @staticmethod
    def suggestion_result(
        source: str | None, rule_id: str, message: str, original_path: str
    ) -> dict[str, object]:
        if source is None:
            raise CollectionError(
                f"missing source heading for IWYU suggestion in {original_path}"
            )
        return {
            "ruleId": rule_id,
            "level": "warning",
            "message": {"text": message},
            "locations": [
                {"physicalLocation": {"artifactLocation": {"uri": sarif_uri(source)}}}
            ],
            "properties": {"originalReportPath": original_path},
        }

    def _read_report(self, path: Path, original_path: str) -> str:
        try:
            text = path.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError) as error:
            raise CollectionError(
                f"cannot read IWYU report {original_path}: {error}"
            ) from error
        return text.replace("\r\n", "\n").replace("\r", "\n")

    def _handle_heading(self, line: str, state: ReportParseState) -> bool:
        match = HEADING_PATTERN.match(line)
        if match is None:
            return False
        state.source = self.paths.normalize_source_path(match.group(1).strip())
        state.section = (
            ReportSection.ADD if match.group(2) == "add" else ReportSection.REMOVE
        )
        return True

    def _handle_section_end(self, line: str, state: ReportParseState) -> bool:
        full_list = FULL_LIST_PATTERN.match(line)
        if full_list is not None:
            self.paths.normalize_source_path(full_list.group(1).strip())
            state.clear_section()
            return True
        no_finding = NO_FINDING_PATTERN.match(line)
        if no_finding is not None:
            self.paths.normalize_source_path(no_finding.group(1).strip())
            state.clear_section()
            return True
        return False

    def _handle_compiler_diagnostic(self, line: str, state: ReportParseState) -> bool:
        result = self.compiler_diagnostic_result(
            line, state.original_path, state.source
        )
        if result is None:
            return False
        state.results.append(result)
        self._clear_section_after_error(line, state)
        return True

    def _handle_error_or_warning(self, line: str, state: ReportParseState) -> bool:
        is_warning = WARNING_PATTERN.match(line) is not None
        if not (ERROR_PATTERN.search(line) or is_warning):
            return False
        rule_id = "iwyu.tool.warning" if is_warning else "iwyu.compiler.error"
        level = "warning" if is_warning else "error"
        state.results.append(
            self.diagnostic_result(
                rule_id, level, line.strip(), state.original_path, state.source
            )
        )
        self._clear_section_after_error(line, state)
        return True

    def _clear_section_after_error(self, line: str, state: ReportParseState) -> None:
        if state.section is not ReportSection.NONE and "error" in line.lower():
            state.clear_section()

    def _handle_compiler_context(self, line: str) -> bool:
        return bool(
            COMPILER_NOTE_PATTERN.match(line)
            or COMPILER_SOURCE_LINE_PATTERN.match(line)
            or COMPILER_CARET_PATTERN.match(line)
            or COMPILER_UNDERLINE_PATTERN.match(line)
            or COMPILER_BAR_CONTEXT_PATTERN.match(line)
        )

    def _handle_add_line(self, line: str, state: ReportParseState) -> bool:
        if state.section is not ReportSection.ADD:
            return False
        if not ADD_INCLUDE_PATTERN.match(line):
            raise CollectionError(
                f"malformed IWYU add block in {state.original_path}: {line}"
            )
        state.results.append(
            self.suggestion_result(
                state.source,
                state.section.value,
                line.strip(),
                state.original_path,
            )
        )
        return True

    def _handle_remove_line(self, line: str, state: ReportParseState) -> bool:
        if state.section is not ReportSection.REMOVE:
            return False
        if REMOVE_FORWARD_DECL_PATTERN.match(line):
            return True
        if not REMOVE_INCLUDE_PATTERN.match(line):
            raise CollectionError(
                f"malformed IWYU remove block in {state.original_path}: {line}"
            )
        state.results.append(
            self.suggestion_result(
                state.source,
                state.section.value,
                line.strip(),
                state.original_path,
            )
        )
        return True

    def _handle_full_list_context(self, line: str) -> bool:
        return bool(
            FULL_FORWARD_DECL_PATTERN.match(line)
            or FULL_INCLUDE_PATTERN.match(line)
            or line.startswith(("(-)", "(*)"))
        )


def _parser_for_workspace(workspace_root: Path) -> IwyuReportParser:
    return IwyuReportParser(
        WorkspacePaths(output_base=workspace_root, workspace_root=workspace_root)
    )


def parse_report(
    path: Path, original_path: str, workspace_root: Path
) -> list[dict[str, object]]:
    return _parser_for_workspace(workspace_root).parse(path, original_path)


def compiler_diagnostic_result(
    line: str,
    original_path: str,
    workspace_root: Path,
    current_source: str | None,
) -> dict[str, object] | None:
    parser = _parser_for_workspace(workspace_root)
    return parser.compiler_diagnostic_result(line, original_path, current_source)


def diagnostic_result(
    rule_id: str,
    level: str,
    message: str,
    original_path: str,
    source: str | None,
) -> dict[str, object]:
    return IwyuReportParser.diagnostic_result(
        rule_id, level, message, original_path, source
    )


def diagnostic_source(
    raw_path: str, workspace_root: Path, current_source: str | None
) -> str | None:
    parser = _parser_for_workspace(workspace_root)
    return parser.diagnostic_source(raw_path, current_source)


def execution_error_result(
    message: str, original_path: str, source: str | None
) -> dict[str, object]:
    return IwyuReportParser.execution_error_result(message, original_path, source)


def suggestion_result(
    source: str | None, rule_id: str, message: str, original_path: str
) -> dict[str, object]:
    return IwyuReportParser.suggestion_result(source, rule_id, message, original_path)
