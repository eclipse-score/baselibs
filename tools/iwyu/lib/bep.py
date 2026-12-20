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
from collections.abc import Iterable
from pathlib import Path

from tools.iwyu.lib.errors import CollectionError
from tools.iwyu.lib.models import ReportArtifact
from tools.iwyu.lib.paths import WorkspacePaths, deduplicate_artifacts

EXIT_NAMES = {
    "BUILD_FAILURE": 1,
    "PARSING_FAILURE": 1,
    "COMMAND_LINE_ERROR": 2,
    "TESTS_FAILED": 3,
    "PARTIAL_ANALYSIS_FAILURE": 3,
    "NO_TESTS_FOUND": 4,
    "RUN_FAILURE": 6,
    "ANALYSIS_FAILURE": 7,
    "INTERRUPTED": 8,
    "LOCK_HELD_NOBLOCK_FOR_LOCK": 9,
    "REMOTE_ENVIRONMENTAL_ERROR": 32,
    "OOM_ERROR": 33,
    "REMOTE_ERROR": 34,
    "LOCAL_ENVIRONMENTAL_ERROR": 36,
    "BLAZE_INTERNAL_ERROR": 37,
    "PUBLISH_ERROR": 38,
    "REMOTE_CACHE_EVICTED": 39,
    "PERSISTENT_BUILD_EVENT_SERVICE_UPLOAD_ERROR": 45,
    "EXTERNAL_DEPS_ERROR": 48,
}


class BepParser:
    EPILOGUE_IDS = {
        "progress",
        "convenienceSymlinksIdentified",
        "buildToolLogs",
        "buildMetrics",
    }

    def parse(self, path: Path) -> list[dict[str, object]]:
        events, final_event = self._read_events(path)
        self._validate_terminal_event(final_event)
        return events

    def _read_events(
        self, path: Path
    ) -> tuple[list[dict[str, object]], dict[str, object]]:
        try:
            text = path.read_text(encoding="utf-8")
        except (OSError, UnicodeDecodeError) as error:
            raise CollectionError(f"cannot read BEP stream {path}: {error}") from error

        events: list[dict[str, object]] = []
        build_finished_events: list[dict[str, object]] = []
        for line_number, line in enumerate(text.splitlines(), start=1):
            if not line.strip():
                continue
            try:
                event = json.loads(line)
            except json.JSONDecodeError as error:
                raise CollectionError(
                    f"malformed BEP JSON on line {line_number}: {error}"
                ) from error
            if not isinstance(event, dict):
                raise CollectionError(f"invalid BEP event on line {line_number}")
            event_id = event.get("id")
            if not isinstance(event_id, dict):
                raise CollectionError(f"invalid BEP event id on line {line_number}")
            if "buildFinished" in event_id:
                build_finished_events.append(event)
                if len(build_finished_events) > 1:
                    raise CollectionError(
                        "BEP contains more than one buildFinished event"
                    )
            elif build_finished_events and not set(event_id).issubset(
                self.EPILOGUE_IDS
            ):
                raise CollectionError(
                    "BEP contains lifecycle events after buildFinished"
                )
            events.append(event)

        if len(build_finished_events) != 1:
            raise CollectionError("BEP stream has no final buildFinished event")
        return events, build_finished_events[0]

    def _validate_terminal_event(self, final_event: dict[str, object]) -> None:
        finished = final_event.get("finished")
        if not isinstance(finished, dict):
            raise CollectionError("buildFinished event has no finished payload")
        exit_code = finished.get("exitCode")
        if not isinstance(exit_code, dict):
            raise CollectionError("buildFinished event has no exitCode")
        name = exit_code.get("name")
        code = exit_code.get("code")
        if not isinstance(name, str) or type(code) is not int:
            raise CollectionError(
                "buildFinished exitCode.name and exitCode.code are required"
            )
        if name == "SUCCESS":
            if code != 0:
                raise CollectionError("inconsistent SUCCESS buildFinished exitCode")
            if "overallSuccess" in finished and finished["overallSuccess"] is not True:
                raise CollectionError(
                    "inconsistent overallSuccess in successful buildFinished"
                )
        else:
            expected_code = EXIT_NAMES.get(name)
            if expected_code is None or code != expected_code:
                raise CollectionError(
                    f"unknown or inconsistent failure exitCode: {name}:{code}"
                )
            if "overallSuccess" in finished and finished["overallSuccess"] is not False:
                raise CollectionError(
                    "inconsistent overallSuccess in failed buildFinished"
                )


class NamedSetResolver:
    def __init__(
        self,
        paths: WorkspacePaths,
        named_sets: dict[str, dict[str, object]] | None = None,
    ) -> None:
        self.paths = paths
        self.named_sets = {} if named_sets is None else named_sets
        self.resolving: set[str] = set()
        self.report_named_sets: set[str] = set()
        self.report_group_seen = False
        self.artifacts: list[ReportArtifact] = []

    def resolve(self, events: Iterable[dict[str, object]]) -> list[ReportArtifact]:
        event_list = list(events)
        self.resolving.clear()
        self.report_named_sets.clear()
        self.report_group_seen = False
        self.artifacts.clear()

        self._index_events(event_list)
        self._resolve_report_groups()
        if self._should_collect_action_artifacts():
            self._collect_action_artifacts(event_list)
        return deduplicate_artifacts(self.artifacts)

    def _index_events(self, events: list[dict[str, object]]) -> None:
        for event in events:
            event_id = event.get("id")
            if not isinstance(event_id, dict):
                continue
            named_set_id = event_id.get("namedSetOfFiles")
            if isinstance(named_set_id, dict):
                set_id = named_set_id.get("id")
                if isinstance(set_id, str):
                    payload = event.get("namedSetOfFiles")
                    if isinstance(payload, dict):
                        self.named_sets[set_id] = payload

            target_completed = event_id.get("targetCompleted")
            if isinstance(target_completed, dict):
                completed = event.get("completed")
                if isinstance(completed, dict):
                    output_groups = completed.get("outputGroup", [])
                    if not isinstance(output_groups, list):
                        raise CollectionError("completed.outputGroup must be a list")
                    for group in output_groups:
                        if isinstance(group, dict) and group.get("name") == "report":
                            self.report_group_seen = True
                            file_sets = group.get("fileSets", [])
                            if not isinstance(file_sets, list):
                                raise CollectionError(
                                    "report outputGroup.fileSets must be a list"
                                )
                            if not file_sets:
                                raise CollectionError(
                                    "explicit report outputGroup has no fileSets"
                                )
                            for reference in file_sets:
                                if not isinstance(reference, dict):
                                    raise CollectionError(
                                        "report outputGroup fileSet reference must be an object"
                                    )
                                set_id = reference.get("id")
                                if not isinstance(set_id, str) or not set_id:
                                    raise CollectionError(
                                        "report outputGroup fileSet reference has no string id"
                                    )
                                self.report_named_sets.add(set_id)

    def _resolve_report_groups(self) -> None:
        for set_id in sorted(self.report_named_sets):
            if set_id not in self.named_sets:
                if self.named_sets:
                    raise CollectionError(
                        f"unresolved named file-set reference: {set_id}"
                    )
            else:
                self._collect_named_set(set_id)

    def _collect_named_set(self, set_id: str) -> None:
        if set_id in self.resolving:
            raise CollectionError(f"cycle in named file-set references at {set_id}")
        self.resolving.add(set_id)
        payload = self.named_sets.get(set_id)
        if payload is None:
            raise CollectionError(f"unresolved named file-set reference: {set_id}")
        nested_sets = payload.get("fileSets", [])
        if not isinstance(nested_sets, list):
            raise CollectionError(f"named file-set fileSets must be a list: {set_id}")
        for nested in nested_sets:
            if not isinstance(nested, dict):
                raise CollectionError(
                    f"named file-set nested reference must be an object: {set_id}"
                )
            nested_id = nested.get("id")
            if not isinstance(nested_id, str) or not nested_id:
                raise CollectionError(
                    f"named file-set nested reference has no string id: {set_id}"
                )
            self._collect_named_set(nested_id)
        files = payload.get("files", [])
        if not isinstance(files, list):
            raise CollectionError(f"named file-set files must be a list: {set_id}")
        for file_entry in files:
            if not isinstance(file_entry, dict):
                raise CollectionError("malformed named file-set file entry")
            uri = file_entry.get("uri")
            name = file_entry.get("name")
            if not isinstance(uri, str) or not isinstance(name, str):
                raise CollectionError("named file-set file entry requires name and uri")
            self.artifacts.append(
                ReportArtifact(uri, self.paths.resolve_artifact_path(uri))
            )
        self.resolving.remove(set_id)

    def _should_collect_action_artifacts(self) -> bool:
        return (not self.report_group_seen and not self.report_named_sets) or (
            self.report_group_seen and not self.named_sets
        )

    def _collect_action_artifacts(self, events: list[dict[str, object]]) -> None:
        for event in events:
            event_id = event.get("id")
            if not isinstance(event_id, dict):
                continue
            action_completed = event_id.get("actionCompleted")
            if not isinstance(action_completed, dict):
                continue
            action = event.get("action")
            if not isinstance(action, dict) or action.get("type") != "iwyu":
                continue
            primary_output = action_completed.get("primaryOutput")
            if not isinstance(primary_output, str) or not primary_output.endswith(
                ".iwyu.txt"
            ):
                continue
            self.artifacts.append(
                ReportArtifact(
                    primary_output, self.paths.resolve_artifact_path(primary_output)
                )
            )


def parse_bep(path: Path) -> list[dict[str, object]]:
    return BepParser().parse(path)


def resolve_named_set_event(
    events: Iterable[dict[str, object]],
    named_sets: dict[str, dict[str, object]],
    output_base: Path,
    workspace_root: Path,
) -> list[ReportArtifact]:
    paths = WorkspacePaths(output_base=output_base, workspace_root=workspace_root)
    return NamedSetResolver(paths, named_sets).resolve(events)
